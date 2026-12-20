#pragma once

#include <stdbool.h>
#include <stdint.h>

// Minimum time between two IDR frame requests sent to the host.
//
// While frames are being lost, the depacketizer asks for an IDR frame on every lost or
// incomplete frame (every ~16 ms at 60 FPS). The host answers each request with a new full
// keyframe, which at high bitrates is much larger than a normal frame. On clients with a small
// receive buffer (Chromecast with Google TV: 256 KB) those keyframes are lost in turn, which
// triggers more requests: a storm that never recovers and can starve the client's CPU.
// Merging the requests made within this interval into one breaks that loop. The first request
// after a quiet period still goes out at once.
#define IDR_REQUEST_MIN_INTERVAL_MS 500

// Returns how many milliseconds to wait before sending the next IDR frame request.
static inline int idrRequestWaitMs(bool sentBefore, uint64_t lastSentMs, uint64_t nowMs) {
    if (!sentBefore || nowMs < lastSentMs) {
        return 0;
    }
    uint64_t elapsed = nowMs - lastSentMs;
    if (elapsed >= IDR_REQUEST_MIN_INTERVAL_MS) {
        return 0;
    }
    return (int)(IDR_REQUEST_MIN_INTERVAL_MS - elapsed);
}
