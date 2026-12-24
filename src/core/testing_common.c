#include "testing_common.h"

static volatile int asan_violated = 0;
static void on_asan_reporting(const char *report) {
    (void)report;
    asan_violated = 1;
}

void register_asan_reporting(void) {
    __asan_set_error_report_callback(on_asan_reporting);
}

int just_violated_asan(void) {
    if (asan_violated) {
        asan_violated = 0;
        return 1;
    }
    return 0;
}
