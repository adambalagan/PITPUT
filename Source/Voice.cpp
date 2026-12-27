#define NOMINMAX
#include "Voice.h"
#include "voice/config.h"
#include <cstring>
#include <algorithm>
extern "C" {
#include "voice/pit.h"
#include "voice/wasm-rt-impl.h"

// The voice never prints or opens files, but its C library mentions these
struct w2c_wasi__snapshot__preview1 { int unused; };
u32 w2c_wasi__snapshot__preview1_fd_close (struct w2c_wasi__snapshot__preview1*, u32) { return 0; }
u32 w2c_wasi__snapshot__preview1_fd_seek  (struct w2c_wasi__snapshot__preview1*, u32, u64, u32, u32) { return 0; }
u32 w2c_wasi__snapshot__preview1_fd_write (struct w2c_wasi__snapshot__preview1*, u32, u32, u32, u32) { return 0; }
}

struct Voice::Impl
{
    w2c_pit w {}; w2c_wasi__snapshot__preview1 env {}; bool made = false, good = false; u32 textAt = 0;
    static constexpr size_t textMax = 16384;

    // An error inside the voice silences it instead of taking the host down
    template <class F> bool guard (F&& f)
    {
        if (WASM_RT_SETJMP (g_wasm_rt_jmp_buf) != 0) { good = false; return false; }
        f(); return true;
    }
    u8* mem (u32 at, size_t size) { return (u64) at + size <= w.w2c_memory.size ? w.w2c_memory.data + at : nullptr; }
    u32 give (const void* data, size_t size)
    {
        const u32 at = w2c_pit_mem (&w, (u32) size);
        if (auto* p = mem (at, size)) { if (size > 0) std::memcpy (p, data, size); }
        return at;
    }
    u32 text (const std::string& s)
    {
        const size_t n = std::min (s.size(), textMax - 1);
        if (auto* p = mem (textAt, textMax)) { std::memcpy (p, s.data(), n); p[n] = 0; }
        return textAt;
    }
    std::string take (u32 at)
    {
        const size_t size = (size_t) w.w2c_memory.size; size_t e = at; while (e < size && w.w2c_memory.data[e] != 0) ++e;
        return e > at ? std::string ((const char*) w.w2c_memory.data + at, e - at) : std::string();
    }
};

Voice::Voice() : d (std::make_unique<Impl>()) { wasm_rt_init(); }
Voice::~Voice() { if (d->made) wasm2c_pit_free (&d->w); }
bool Voice::ok() const { return d->good; }

bool Voice::start (double sr, const void* heb, size_t hebN, const void* eng, size_t engN)
{
    if (d->made) { wasm2c_pit_free (&d->w); d->made = false; d->w = {}; }
    d->good = false;
    return d->guard ([&]
    {
        wasm2c_pit_instantiate (&d->w, &d->env); d->made = true;
        w2c_pit_0x5Finitialize (&d->w);
        const u32 h = d->give (heb, hebN), e = d->give (eng, engN);
        w2c_pit_init (&d->w, h, (u32) hebN, e, (u32) engN, sr);
        d->textAt = w2c_pit_mem (&d->w, (u32) Impl::textMax);
        d->good = true;
    }) && d->good;
}

#define VOICE(code) if (d->good) d->guard ([&] { code; })
std::string Voice::read (const std::string& s) { u32 at = 0; bool done = false; VOICE (at = w2c_pit_reads (&d->w, d->text (s)); done = true); return done ? d->take (at) : std::string(); }
void Voice::say (const std::string& s)         { VOICE (w2c_pit_says (&d->w, d->text (s))); }
std::string Voice::syllable (int i)            { u32 at = 0; bool done = false; if (i < 0) return {}; VOICE (at = w2c_pit_sylText (&d->w, (u32) i); done = true); return done ? d->take (at) : std::string(); }
void Voice::noteOn (int n, int v)              { VOICE (w2c_pit_on (&d->w, (u32) n, (u32) v)); }
void Voice::noteOff (int n)                    { VOICE (w2c_pit_off (&d->w, (u32) n)); }
void Voice::press()                            { VOICE (w2c_pit_press (&d->w)); }
void Voice::stop()                             { VOICE (w2c_pit_stop (&d->w)); }
float Voice::place()                           { float r = 0; VOICE (r = w2c_pit_place (&d->w)); return r; }
int Voice::now()                               { int r = -1; VOICE (r = (int) w2c_pit_now (&d->w)); return r; }
double Voice::filterDb (int t, int s, double c, double q, double hz) { double r = 0; VOICE (r = w2c_pit_fdb (&d->w, (u32) t, (u32) s, c, q, hz)); return r; }
void Voice::set (const Settings& s)
{
    VOICE (w2c_pit_v1 (&d->w, s.pitch, s.speed, s.mouth, s.throat, s.melody, s.bits, s.rate, s.glide, s.velo, s.crank, s.fitSec);
           w2c_pit_v2 (&d->w, (u32) s.mode, s.whisper, s.tune, s.hold, s.gate, s.loop);
           w2c_pit_e1 (&d->w, s.echoSec, s.fb, s.mix, s.cut, s.res, s.drive, s.vol, (u32) s.ftype, (u32) s.slope));
}
void Voice::run (float* out, float* wet, int n)
{
    while (n > 0)
    {
        const int k = std::min (n, maxBlock); const u8 *a = nullptr, *b = nullptr;
        VOICE (const u32 at = w2c_pit_run (&d->w, (u32) k); a = d->mem (at, (size_t) k * 4); b = d->mem (w2c_pit_wetBuf (&d->w), (size_t) k * 4));
        if (a != nullptr && b != nullptr) { std::memcpy (out, a, (size_t) k * 4); std::memcpy (wet, b, (size_t) k * 4); }
        else { std::fill (out, out + k, 0.0f); std::fill (wet, wet + k, 0.0f); }
        out += k; wet += k; n -= k;
    }
}
