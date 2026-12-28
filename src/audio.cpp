// All sound is generated in code: waves, birds, soft music and effects.
#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"
#include <atomic>
#include <cmath>

static std::atomic<int> pending[3];
static ma_device device;
static bool running = false;

static void callback(ma_device*, void* out, const void*, ma_uint32 frames) {
    static unsigned seed = 1, n = 0;
    static float sea = 0, note = 220, noteAge = 9, bird = 9, birdF = 2500, birdPhase = 0;
    static float fx[3] = {9,9,9};
    float* o = (float*)out;
    const float dt = 1.0f/44100, TAU = 6.28318f;
    for (int i=0; i<3; ++i) if (pending[i].exchange(0)) fx[i] = 0;

    for (ma_uint32 i=0; i<frames; ++i, ++n) {
        float t = n*dt;
        seed = seed*1664525u + 1013904223u;
        float noise = (seed >> 16)/32768.0f - 1;

        sea += (noise - sea)*0.03f;                       // rolling surf
        float s = sea * (0.10f + 0.08f*std::sin(t*0.8f));

        if (n % 33075 == 0) {                             // a new soft note
            static const float scale[] = {220,261.6f,293.7f,329.6f,392,440,523.3f};
            note = scale[(seed >> 8) % 7];
            noteAge = 0;
        }
        noteAge += dt;
        float env = std::fmin(noteAge*20, 1.0f) * std::exp(-noteAge*2.5f);
        s += 0.10f*env*std::sin(TAU*note*noteAge);
        s += 0.025f*(std::sin(TAU*110*t) + std::sin(TAU*164.8f*t));

        bird += dt;
        if (bird > 0.7f && seed % 60000 == 0) { bird = 0; birdF = 2000 + seed % 1500; }
        if (bird < 0.5f) {                                // three chirps
            float c = std::fmod(bird, 0.17f);
            birdPhase += TAU*(birdF + 5000*c)*dt;
            if (c < 0.09f) s += 0.05f*std::sin(birdPhase)*std::sin(c/0.09f*3.14159f);
        }

        if (fx[0] < 0.1f) s += noise*0.12f*std::exp(-fx[0]*50);                      // step
        if (fx[1] < 0.4f) s += 0.3f*std::sin(TAU*170*fx[1])*std::exp(-fx[1]*14);     // bow
        if (fx[2] < 0.3f) s += (0.4f*std::sin(TAU*80*fx[2]) + 0.15f*noise)*std::exp(-fx[2]*20); // hit
        for (float& f : fx) f += dt;
        o[i] = s;
    }
}

void startAudio() {
    ma_device_config c = ma_device_config_init(ma_device_type_playback);
    c.playback.format = ma_format_f32;
    c.playback.channels = 1;
    c.sampleRate = 44100;
    c.dataCallback = callback;
    running = ma_device_init(nullptr, &c, &device) == MA_SUCCESS;
    if (running) ma_device_start(&device);
}
void stopAudio() { if (running) ma_device_uninit(&device); }
void playSound(int id) { pending[id] = 1; }