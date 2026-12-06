#ifndef PATO_VOICE_EQ_H
#define PATO_VOICE_EQ_H

#include <stddef.h>
#include <stdint.h>

/* Local conversation voice: 48 kHz PCM, 1.6 kHz peaking EQ,
 * -2.5 dB, Q 2.1. State resets per utterance. */
static inline void pato_voice_eq(int16_t *pcm, size_t count)
{
    const float b0 = 0.9864758300f, b1 = -1.8505108897f, b2 = 0.9053765738f;
    const float a1 = -1.8505108897f, a2 = 0.8918524037f;
    float d1 = 0.0f, d2 = 0.0f;
    for (size_t i = 0; i < count; ++i) {
        const float x = (float)pcm[i];
        const float y = b0 * x + d1;
        d1 = b1 * x - a1 * y + d2;
        d2 = b2 * x - a2 * y;
        if (y >= 32767.0f) pcm[i] = INT16_MAX;
        else if (y <= -32768.0f) pcm[i] = INT16_MIN;
        else pcm[i] = (int16_t)(y + (y < 0.0f ? -0.5f : 0.5f));
    }
}
#endif
