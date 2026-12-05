# FOREWORD: Written by Claude with my personal Makefile as its reference.
# ---------------------------------------------------------------------------
# wansi-cli: core library + CLI + tests, built natively or with Emscripten
#
#   make                   build the CLI                      (MODE=debug)
#   make test              build and run the tests
#   make MODE=asan test    tests under AddressSanitizer + UBSan
#   make MODE=release      optimized build
#   make MODE=wasm test    tests built with emcc, run under Node
#   make MODE=wasm module  build bin/core.mjs (+ .wasm) for the app
#   make check             debug + asan (+ wasm when emcc is on PATH)
#   make compdb            write compile_commands.json (needs clang)
#   make run ARGS="..."    run the CLI
#   make help | clean
#
# Layout:
#   src/core/   pure library (no I/O, no clock, no globals)
#   src/cli/    CLI main
#   src/abi/    exported C API for the wasm module
#   src/game/   game-specific code
#   tests/      test harness and tests (its own main)
#   include/    headers
#
# Overridable on the command line:
#   MODE  OPTS  CC  C_STD  WERROR  LANG_FLAGS  LDLIBS  ARGS
#   e.g.  make WERROR= test        (warnings stay warnings)
#         make OPTS="-g -O2" test  (replaces the mode's default OPTS)
# ---------------------------------------------------------------------------

MAKEFLAGS   += -Otarget -j4
EXE_NAME    = wansi-cli
C_STD       = c17
MODE        = debug

SRC_DIR         = src
CORE_DIR        = $(SRC_DIR)/core
CLI_DIR         = $(SRC_DIR)/cli
ABI_DIR         = $(SRC_DIR)/abi
GAME_DIR        = $(SRC_DIR)/game
THIRDPARTY_DIR  = third_party
TEST_DIR        = tests
INCLUDE_DIR     = include
BUILD_DIR       = build/$(MODE)
BIN_DIR         = bin

ifeq ($(filter $(MODE),debug asan release wasm),)
$(error MODE must be one of: debug asan release wasm (got '$(MODE)'))
endif

# make predefines CC, so `CC ?=` would never apply; test its origin instead.
ifneq ($(filter default undefined,$(origin CC)),)
  ifeq ($(MODE),wasm)
    CC := emcc
  else
    CC := clang
  endif
endif

# ---- per-mode presets ------------------------------------------------------
EXT     :=
RUN     :=
MODE_LD :=

ifeq ($(MODE),debug)
  OPTS ?= -g -O0 -ftrivial-auto-var-init=pattern
else ifeq ($(MODE),asan)
  OPTS ?= -g -O1 -fno-omit-frame-pointer -fsanitize=address,undefined,float-divide-by-zero,local-bounds -fno-sanitize-recover=all
else ifeq ($(MODE),release)
  OPTS ?= -O2 -DNDEBUG -fstack-protector-strong -D_FORTIFY_SOURCE=3 -fvisibility=hidden -fstack-clash-protection -fPIE -ftrivial-auto-var-init=zero
  MODE_LD := -pie -Wl,-z,relro,-z,now -Wl,-z,noexecstack -Wl,--as-needed
else ifeq ($(MODE),wasm)
  OPTS    ?= -O2 
  EXT     := .js
  RUN     := node
  MODE_LD := -sSTACK_SIZE=4MB -sSTRICT=1
endif

# ---- flags -----------------------------------------------------------------
WARN = -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion \
        -Wstrict-prototypes -Wmissing-prototypes \
        -Wnull-dereference -Wdouble-promotion -Wformat=2 \
        -Wimplicit-fallthrough -Wundef -Wvla -Wpointer-arith -Wcast-qual -Wcast-align \
        -Werror=implicit-function-declaration -Werror=format-security -Wfloat-equal
WERROR     ?= -Werror
LANG_FLAGS ?= -ffp-contract=off

CFLAGS    = -std=$(C_STD) $(WARN) $(WERROR) $(LANG_FLAGS) $(OPTS) -I$(INCLUDE_DIR) -isystem $(THIRDPARTY_DIR) -MMD -MP
# flags that must reach the link step too (sanitizers)
LINKFLAGS = $(filter -fsanitize=%,$(OPTS)) $(MODE_LD) $(EXTRA_LD)
EXTRA_LD  =
LDLIBS   ?= -lm

# `make compdb` sets COMPDB=1: clang then drops a JSON fragment next to each object
ifeq ($(COMPDB),1)
  COMPDB_FLAGS = -MJ $@.json
endif

# ---- sources and objects (sorted, so link order is deterministic) ----------
find_src = $(shell find $(1) -name '*.c' 2>/dev/null | sort)
to_obj   = $(patsubst %.c,$(BUILD_DIR)/%.o,$(1))

CORE_OBJ        := $(call to_obj,$(call find_src,$(CORE_DIR)))
CLI_OBJ         := $(call to_obj,$(call find_src,$(CLI_DIR)))
ABI_OBJ         := $(call to_obj,$(call find_src,$(ABI_DIR)))
GAME_OBJ        := $(call to_obj,$(call find_src,$(GAME_DIR)))
THIRDPARTY_OBJ  := $(call to_obj,$(call find_src,$(THIRDPARTY_DIR)))
TEST_OBJ        := $(call to_obj,$(call find_src,$(TEST_DIR)))
ALL_OBJ         := $(sort $(CORE_OBJ) $(CLI_OBJ) $(ABI_OBJ) $(GAME_OBJ) $(THIRDPARTY_OBJ) $(TEST_OBJ))
DEPS            := $(ALL_OBJ:.o=.d)

CLI    := $(BIN_DIR)/$(EXE_NAME)_$(MODE)$(EXT)
TESTS  := $(BIN_DIR)/tests_$(MODE)$(EXT)
MODULE := $(BIN_DIR)/core.mjs
STAMP  := $(BUILD_DIR)/.flags

.PHONY: all cli tests test run module check tidy compdb clean help FORCE
.SUFFIXES:
.DELETE_ON_ERROR:

all: cli
cli: $(CLI)
tests: $(TESTS)

# ---- rebuild when the compile flags change (not only when sources do) ------
# The recipe runs every time but only rewrites the file when its content differs.
$(STAMP): FORCE
	@mkdir -p $(@D)
	@printf '%s\n' '$(CC) $(CFLAGS)' | cmp -s - $@ || printf '%s\n' '$(CC) $(CFLAGS)' > $@
FORCE:

# ---- compile ---------------------------------------------------------------
$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(COMPDB_FLAGS) -c $< -o $@
$(ALL_OBJ): $(STAMP)

# ---- link ------------------------------------------------------------------
define LINK
@mkdir -p $(@D)
$(CC) $(filter %.o,$^) $(LINKFLAGS) -o $@ $(LDLIBS)
@echo "Built target: $@"
endef

$(CLI):   $(CORE_OBJ) $(CLI_OBJ) $(THIRDPARTY_OBJ) $(STAMP)
	$(LINK)
$(TESTS): $(CORE_OBJ) $(TEST_OBJ) $(THIRDPARTY_OBJ) $(STAMP)
	$(LINK)

# wasm: run under Node with real file access and a clean exit code
ifeq ($(MODE),wasm)
$(CLI):   EXTRA_LD = -sEXIT_RUNTIME=1 -sNODERAWFS=1
$(TESTS): EXTRA_LD = -sEXIT_RUNTIME=1 -sNODERAWFS=1 -sASSERTIONS=1 -sSTACK_OVERFLOW_CHECK=2

# The module the app loads: core + the C API in src/abi
MODULE_LD = --no-entry -sMODULARIZE -sEXPORT_ES6 -sENVIRONMENT=web,worker,node \
            -sFILESYSTEM=0 -sEXPORTED_FUNCTIONS=_cc_call,_malloc,_free \
            -sEXPORTED_RUNTIME_METHODS=ccall,UTF8ToString

module: $(MODULE)
$(MODULE): $(CORE_OBJ) $(ABI_OBJ) $(THIRDPARTY_OBJ) $(STAMP)
	@mkdir -p $(@D)
	$(CC) $(filter %.o,$^) $(LINKFLAGS) $(MODULE_LD) -o $@ $(LDLIBS)
	@echo "Built module: $@ (+ .wasm)"
else
module:
	@echo "module needs MODE=wasm (and Emscripten on PATH)"; exit 1
endif

# ---- run -------------------------------------------------------------------
test: $(TESTS)
	$(RUN) ./$< $(ARGS)

run: $(CLI)
	$(RUN) ./$< $(ARGS)

# ---- checks ----------------------------------------------------------------
# Later: add a content-lint step and a determinism check (run the vector files
# twice, compare hashes) here.
check:
	@$(MAKE) --no-print-directory MODE=debug test
	@$(MAKE) --no-print-directory MODE=asan test
	@if command -v emcc >/dev/null 2>&1; then \
	    $(MAKE) --no-print-directory MODE=wasm test; \
	else echo "check: emcc not found, skipping wasm"; fi

tidy: compile_commands.json
	clang-tidy -p . --quiet $$(find $(SRC_DIR) $(TEST_DIR) -name '*.c' | sort)

compile_commands.json:
	@$(MAKE) --no-print-directory compdb

# compile_commands.json for clangd, via clang's -MJ (no bear needed).
# Always rebuilds (-B), because an up-to-date build emits no commands.
compdb:
	@find build -name '*.o.json' -delete 2>/dev/null || true
	@$(MAKE) --no-print-directory -B MODE=debug COMPDB=1 cli tests
	@{ echo '['; cat $$(find build/debug -name '*.o.json' | sort) | sed '$$ s/,$$//'; echo ']'; } > compile_commands.json
	@echo "Wrote compile_commands.json"

clean:
	@rm -rf build $(BIN_DIR) compile_commands.json
	@echo "Cleaned"

help:
	@grep '^#   make' $(firstword $(MAKEFILE_LIST)) | sed 's/^#   //'

-include $(DEPS)

