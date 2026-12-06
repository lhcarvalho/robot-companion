#pragma once
#include <stdbool.h>
#include <stdint.h>

enum listen_event {
    LISTEN_NONE,
    LISTEN_WAKE,
    LISTEN_SPEECH,
    LISTEN_END_PAUSE,
    LISTEN_END_NO_SPEECH,
    LISTEN_END_LIMIT
};

struct listen_state {
    bool active;
    bool speech;
    uint32_t opened_ms;
    uint32_t last_voice_ms;
};

static inline enum listen_event listen_step(struct listen_state *s, uint32_t ms,
                                             bool wake, bool speech_active) {
    if (!s->active) {
        if (!wake) return LISTEN_NONE;
        *s = (struct listen_state){.active=true,.opened_ms=ms};
        return LISTEN_WAKE;
    }
    const uint32_t elapsed=ms-s->opened_ms;
    if (elapsed>=15000) {s->active=false;return LISTEN_END_LIMIT;}
    // Ignore the tail of the wake phrase. Continuous follow-up speech may still start.
    if (elapsed<220) return LISTEN_NONE;
    if (speech_active) {
        s->last_voice_ms=ms;
        if (!s->speech) {s->speech=true;return LISTEN_SPEECH;}
    }
    if (s->speech && (ms-s->last_voice_ms)>=640) {
        s->active=false;return LISTEN_END_PAUSE;
    }
    if (!s->speech && elapsed>=5000) {
        s->active=false;return LISTEN_END_NO_SPEECH;
    }
    return LISTEN_NONE;
}
