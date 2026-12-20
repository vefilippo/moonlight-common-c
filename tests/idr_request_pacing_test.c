// Standalone test for IdrRequestPacing.h (no test framework in this repo).
// Build and run, e.g. on an Android device with the NDK:
//   clang --target=armv7a-linux-androideabi24 -I../src idr_request_pacing_test.c -o t
//   adb push t /data/local/tmp/ && adb shell /data/local/tmp/t
// Or on any host with a C compiler: cc -I../src idr_request_pacing_test.c -o t && ./t

#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>

#include "IdrRequestPacing.h"

static int failures;

#define CHECK_EQ(actual, expected, what) do { \
    long long a_ = (long long)(actual), e_ = (long long)(expected); \
    if (a_ != e_) { printf("FAIL %s: got %lld, expected %lld\n", what, a_, e_); failures++; } \
    else { printf("ok   %s\n", what); } \
} while (0)

int main(void) {
    // The first request after connecting goes out at once.
    CHECK_EQ(idrRequestWaitMs(false, 0, 12345), 0, "first request is immediate");

    // A request long after the previous one also goes out at once.
    CHECK_EQ(idrRequestWaitMs(true, 1000, 1000 + IDR_REQUEST_MIN_INTERVAL_MS), 0,
             "request at exactly the interval is immediate");
    CHECK_EQ(idrRequestWaitMs(true, 1000, 5000), 0, "request after a long pause is immediate");

    // During a loss storm (a request every ~50 ms) the next one waits out the interval,
    // so all requests within it are merged into a single one.
    CHECK_EQ(idrRequestWaitMs(true, 1000, 1050), IDR_REQUEST_MIN_INTERVAL_MS - 50,
             "request 50 ms after the last waits for the rest of the interval");
    CHECK_EQ(idrRequestWaitMs(true, 1000, 1000), IDR_REQUEST_MIN_INTERVAL_MS,
             "request at the same millisecond waits the full interval");

    // A clock that went backwards must not produce a huge wait.
    CHECK_EQ(idrRequestWaitMs(true, 5000, 4000), 0, "clock going backwards does not block");

    printf(failures ? "%d FAILED\n" : "all passed\n", failures);
    return failures ? 1 : 0;
}
