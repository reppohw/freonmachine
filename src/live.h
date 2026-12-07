// live.h — fase 3: sampler de 16 pads, breaks cortados a tempo, granular y procesador de voz.
// También lectura y escritura de WAV y los sonidos de serie.
#pragma once
#include <dirent.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "dsp.h"
#include "fx.h"
#include "params.h"

namespace gb {

// ------------------------------------------------------------------ muestras y archivos WAV
struct Sample { std::vector<float> L, R; float sr = 48000; std::string name; float norm = -1.0f;   // norm: ganancia para igualar (breaks); <0 = sin calcular
                size_t size() const { return L.size(); } };
// Sonoridad percibida (BS.1770, sin puertas: los breaks son loops sin silencios largos), en LUFS. Filtro K: estante de
// agudos (+4 dB desde ~1,5 kHz) y paso alto (RLB, ~38 Hz); coeficientes por transformada bilineal para cualquier frecuencia
inline float loudnessLufs(const Sample& s) {
    if (s.size() < 1000) return -70.0f;
    auto shelf = [](double fs, double* b, double* a) {   // estante de la norma, recalculado para fs (Pyloudnorm / libebur128)
        const double f0 = 1681.974450955533, G = 3.999843853973347, Q = 0.7071752369554196, K = std::tan(3.141592653589793 * f0 / fs);
        const double Vh = std::pow(10.0, G / 20.0), Vb = std::pow(Vh, 0.4996667741545416), a0 = 1.0 + K / Q + K * K;
        b[0] = (Vh + Vb * K / Q + K * K) / a0; b[1] = 2.0 * (K * K - Vh) / a0; b[2] = (Vh - Vb * K / Q + K * K) / a0; a[0] = 2.0 * (K * K - 1.0) / a0; a[1] = (1.0 - K / Q + K * K) / a0;
    };
    auto hipass = [](double fs, double* b, double* a) {
        const double f0 = 38.13547087602444, Q = 0.5003270373238773, K = std::tan(3.141592653589793 * f0 / fs), a0 = 1.0 + K / Q + K * K;
        b[0] = 1.0; b[1] = -2.0; b[2] = 1.0; a[0] = 2.0 * (K * K - 1.0) / a0; a[1] = (1.0 - K / Q + K * K) / a0;
    };
    double b1[3], a1[2], b2[3], a2[2]; shelf(s.sr, b1, a1); hipass(s.sr, b2, a2);
    double sum = 0;
    for (const auto* ch : {&s.L, &s.R}) {
        if (ch->empty()) continue;
        double x1 = 0, x2 = 0, y1 = 0, y2 = 0, u1 = 0, u2 = 0, z1 = 0, z2 = 0;
        for (float xf : *ch) {
            const double x = xf, y = b1[0] * x + b1[1] * x1 + b1[2] * x2 - a1[0] * y1 - a1[1] * y2; x2 = x1; x1 = x; y2 = y1; y1 = y;
            const double z = b2[0] * y + b2[1] * u1 + b2[2] * u2 - a2[0] * z1 - a2[1] * z2; u2 = u1; u1 = y; z2 = z1; z1 = z;
            sum += z * z;
        }
    }
    const double ms = sum / static_cast<double>(s.size());   // suma de los dos canales, como la norma
    return ms > 1e-12 ? static_cast<float>(-0.691 + 10.0 * std::log10(ms)) : -70.0f;
}

inline Sample* loadWav(const std::string& path, float maxSec = 90) {
    FILE* f = std::fopen(path.c_str(), "rb"); if (!f) return nullptr;
    // archivos enormes fuera (más de 300 MB no caben en la memoria de la Pi junto a todo lo demás)
    if (std::fseek(f, 0, SEEK_END) == 0) { const long sz = std::ftell(f); if (sz < 0 || sz > 300L * 1024 * 1024) { std::fclose(f); return nullptr; } std::rewind(f); }
    std::vector<unsigned char> d; unsigned char buf[65536]; size_t r;
    while ((r = std::fread(buf, 1, sizeof buf, f)) > 0) d.insert(d.end(), buf, buf + r);
    std::fclose(f);
    if (d.size() < 44 || std::memcmp(d.data(), "RIFF", 4) || std::memcmp(d.data() + 8, "WAVE", 4)) return nullptr;
    auto u16 = [&](size_t p) { return static_cast<unsigned>(d[p] | d[p + 1] << 8); };
    auto u32 = [&](size_t p) { return static_cast<uint32_t>(d[p] | d[p + 1] << 8 | d[p + 2] << 16 | static_cast<uint32_t>(d[p + 3]) << 24); };
    unsigned fmt = 0, ch = 0, bits = 0; uint32_t rate = 0; size_t dpos = 0, dlen = 0;
    for (size_t p = 12; p + 8 <= d.size();) {
        const uint32_t len = u32(p + 4);
        if (!std::memcmp(&d[p], "fmt ", 4) && p + 24 <= d.size()) { fmt = u16(p + 8); ch = u16(p + 10); rate = u32(p + 12); bits = u16(p + 22); if (fmt == 0xFFFE && p + 34 <= d.size()) fmt = u16(p + 32); }
        else if (!std::memcmp(&d[p], "data", 4)) { dpos = p + 8; dlen = std::min<size_t>(len, d.size() - dpos); }
        p += 8 + len + (len & 1);
    }
    if (!dpos || !ch || !rate || (fmt != 1 && fmt != 3)) return nullptr;
    const unsigned bps = bits / 8; if (!bps) return nullptr;
    size_t n = dlen / (bps * ch); n = std::min(n, static_cast<size_t>(maxSec * rate));
    auto* s = new Sample; s->sr = static_cast<float>(rate); s->L.resize(n); s->R.resize(n);
    for (size_t i = 0; i < n; ++i) for (unsigned c = 0; c < std::min(ch, 2u); ++c) {
        const unsigned char* q = &d[dpos + (i * ch + c) * bps]; float v = 0;
        if (fmt == 3 && bits == 32) std::memcpy(&v, q, 4);
        else if (bits == 16) v = static_cast<int16_t>(q[0] | q[1] << 8) / 32768.0f;
        else if (bits == 24) v = static_cast<int32_t>(static_cast<uint32_t>(q[0] << 8 | q[1] << 16 | q[2] << 24)) / 2147483648.0f;
        else if (bits == 32) v = static_cast<int32_t>(q[0] | q[1] << 8 | q[2] << 16 | static_cast<uint32_t>(q[3]) << 24) / 2147483648.0f;
        else if (bits == 8) v = (q[0] - 128) / 128.0f;
        (c == 0 ? s->L : s->R)[i] = v;
    }
    if (ch == 1) s->R = s->L;
    const size_t sl = path.find_last_of('/'); std::string nm = path.substr(sl == std::string::npos ? 0 : sl + 1);
    s->name = nm.substr(0, nm.find_last_of('.'));
    return s;
}
inline bool saveWav(const std::string& path, const Sample& s) {
    FILE* f = std::fopen(path.c_str(), "wb"); if (!f) return false;
    const uint32_t n = static_cast<uint32_t>(s.size()), data = n * 6, sr = static_cast<uint32_t>(s.sr);
    auto w32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, f); }; auto w16 = [&](uint16_t v) { std::fwrite(&v, 2, 1, f); };
    std::fwrite("RIFF", 1, 4, f); w32(36 + data); std::fwrite("WAVEfmt ", 1, 8, f); w32(16); w16(1); w16(2); w32(sr); w32(sr * 6); w16(6); w16(24);
    std::fwrite("data", 1, 4, f); w32(data);
    for (uint32_t i = 0; i < n; ++i) for (float x : {s.L[i], s.R[i]}) {
        const int32_t v = static_cast<int32_t>(std::lrint(std::clamp(x, -1.0f, 1.0f) * 8388607.0f));
        const unsigned char b[3] = {static_cast<unsigned char>(v), static_cast<unsigned char>(v >> 8), static_cast<unsigned char>(v >> 16)}; std::fwrite(b, 1, 3, f);
    }
    std::fclose(f); return true;
}
inline std::vector<std::string> listWavs(const std::string& dir) {
    std::vector<std::string> v; DIR* d = opendir(dir.c_str()); if (!d) return v;
    while (dirent* e = readdir(d)) {
        const std::string n = e->d_name; if (n.empty() || n[0] == '.' || n.size() < 5) continue;
        std::string ext = n.substr(n.size() - 4); for (char& c : ext) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        if (ext == ".wav") v.push_back(n);
    }
    closedir(d); std::sort(v.begin(), v.end()); return v;
}

// Utilidades de color: filtro DJ por voz (SVF), drive y reducción de bits
struct Svf {
    float ic1 = 0, ic2 = 0;
    // f: -1..0 paso bajo, 0..1 paso alto. res 0..1
    static void coefs(float f, float res, float sr, float& g, float& k) {
        const float fc = f < 0 ? 20000.0f * std::exp2(f * 9.5f) : 12.0f * std::exp2(f * 10.5f);
        g = std::tan(kPi * std::clamp(fc, 10.0f, 0.45f * sr) / sr); k = 2.0f - 1.9f * std::clamp(res, 0.0f, 1.0f);
    }
    float process(float x, float g, float k, bool hp) {
        const float v3 = x - ic2, a1 = 1.0f / (1.0f + g * (g + k)), v1 = a1 * (ic1 + g * v3), v2 = ic2 + g * v1;
        ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2;
        return hp ? x - k * v1 - v2 : v2;
    }
};
inline float crush(float x, float bits) { if (bits >= 15.5f) return x; const float q = std::exp2(bits - 1.0f); return std::round(x * q) / q; }

// ------------------------------------------------------------------ especificaciones (las lee la pantalla)
enum SampP { SA_TUNE, SA_FINE, SA_START, SA_END, SA_MODE, SA_REV, SA_ATT, SA_REL, SA_FILT, SA_RES, SA_DRIVE, SA_BITS, SA_LVL, SA_PAN, SA_CHOKE, SA_VEL, SA_COUNT };
inline const PSpec kSampSpec[SA_COUNT] = {
    {"Tune", -24, 24, 1, 0, 't', false, nullptr, "Tone"}, {"Fine", -100, 100, 1, 0, 'c', false, nullptr, "Tone"},
    {"Start", 0, 1, 0.001f, 0, 'p', false, nullptr, "Sample"}, {"End", 0, 1, 0.001f, 1, 'p', false, nullptr, "Sample"},
    {"Mode", 0, 2, 1, 0, 'n', false, "One shot|Gate|Loop", "Sample"}, {"Reverse", 0, 1, 1, 0, 'n', false, "Off|On", "Sample"},
    {"Attack", 0.001f, 2, 0, 0.001f, 's', true, nullptr, "Envelope"}, {"Release", 0.005f, 4, 0, 0.03f, 's', true, nullptr, "Envelope"},
    {"Filter", -1, 1, 0.01f, 0, 'd', false, nullptr, "Color"}, {"Resonance", 0, 1, 0.01f, 0.2f, 'p', false, nullptr, "Color"},
    {"Drive", 0, 1, 0.01f, 0, 'p', false, nullptr, "Color"}, {"Bits", 2, 16, 0, 16, 'f', false, "bits", "Color"},
    {"Level", 0, 1.5f, 0.01f, 0.8f, 'p', false, nullptr, "Output"}, {"Pan", -1, 1, 0.02f, 0, 'o', false, nullptr, "Output"},
    {"Choke", 0, 4, 1, 0, 'n', false, "Off|A|B|C|D", "Output"}, {"Velocity", 0, 1, 0.01f, 0.6f, 'p', false, nullptr, "Output"}};

enum BrkP { BK_BARS, BK_TUNE, BK_GATE, BK_RAND, BK_REV, BK_STUT, BK_FILT, BK_RES, BK_DRIVE, BK_BITS, BK_LVL, BK_RSIZE, BK_LOOP, BK_COUNT };
inline const PSpec kBrkSpec[BK_COUNT] = {
    {"Bars", 0, 3, 1, 1, 'n', false, "1|2|4|8", "Break"}, {"Tune", -12, 12, 0, 0, 't', false, nullptr, "Break"}, {"Length", 0.1f, 1, 0.01f, 1, 'p', false, nullptr, "Break"},
    {"Random", 0, 1, 0.01f, 0, 'p', false, nullptr, "Chaos"}, {"Reverse", 0, 1, 0.01f, 0, 'p', false, nullptr, "Chaos"}, {"Stutter", 0, 1, 0.01f, 0, 'p', false, nullptr, "Chaos"},
    {"Filter", -1, 1, 0.01f, 0, 'd', false, nullptr, "Color"}, {"Resonance", 0, 1, 0.01f, 0.2f, 'p', false, nullptr, "Color"}, {"Drive", 0, 1, 0.01f, 0, 'p', false, nullptr, "Color"},
    {"Bits", 2, 16, 0, 16, 'f', false, "bits", "Color"}, {"Level", 0, 1.5f, 0.01f, 0.9f, 'p', false, nullptr, "Color"},
    {"Repeat size", 0, 5, 1, 1, 'n', false, "1/32|1/16|1/8|1/4|1/2|1 bar", "Repeat"},
    // qué parte del archivo se repite: el archivo entero (con warp) o solo el primer compás o los dos primeros
    {"Loop", 0, 2, 1, 0, 'n', false, "Whole|First bar|First 2 bars", "Break"}};
// efectos mientras se mantienen (pads 1-8 del LPD8, programa Breaks). Ideas de CHOPPAH (firmware de troceo de breaks):
// todo entra en la siguiente semicorchea. Dub throw lo hace el control (manda el break al envío B, el delay, y los ecos siguen)
inline const char* kBrkHolds[8] = {"Repeat", "Reverse", "Half speed", "Tape stop", "Gate", "Random", "Freeze", "Dub throw"};
constexpr int kBrkHold0 = 20, kOnIdx = 30, kFrzIdx = 31, kBrkSub = 32;   // kBrkSub: cambia solo el próximo corte (Kaks automático)

enum GrP { GR_SRC, GR_MODE, GR_POS, GR_SIZE, GR_DENS, GR_PITCH, GR_SPRAY, GR_SPREAD, GR_REV, GR_FB, GR_LVL, GR_TIME, GR_SPOS, GR_SSIZE, GR_SRATE, GR_COUNT };
inline const char* kGrSrcNames = "Mix|In 1|In 2|In 3|In 4|Drums|Track 2|Track 3|Track 4|Sampler|Breaks|Voice";
inline const PSpec kGrSpec[GR_COUNT] = {
    {"Source", 0, 11, 1, 0, 'n', false, kGrSrcNames, "Source"}, {"Mode", 0, 1, 1, 0, 'n', false, "Free|MIDI notes", "Source"},
    {"Position", 0, 1, 0.01f, 0.3f, 'p', false, nullptr, "Grains"}, {"Size", 0.01f, 0.6f, 0, 0.12f, 's', true, nullptr, "Grains"}, {"Density", 1, 80, 0, 18, 'f', true, "/s", "Grains"},
    {"Tune", -24, 24, 0, 0, 't', false, nullptr, "Grains"}, {"Spray", 0, 1, 0.01f, 0.3f, 'p', false, nullptr, "Grains"}, {"Stereo", 0, 1, 0.01f, 0.6f, 'p', false, nullptr, "Grains"},
    {"Reverse", 0, 1, 0.01f, 0, 'p', false, nullptr, "Grains"}, {"Feedback", 0, 0.9f, 0.01f, 0, 'p', false, nullptr, "Output"}, {"Level", 0, 1.5f, 0.01f, 0.9f, 'p', false, nullptr, "Output"},
    // modo Sync (Time): los granos van a tempo del Oxi. Back = cuánto atrás leen, Size = su largo, Rate = cada cuánto nace uno (justo en la rejilla)
    {"Time", 0, 1, 1, 0, 'n', false, "ms|Sync", "Source"}, {"Back", 0, 6, 1, 2, 'n', false, "1/16|1/8|1/4|1/2|1 bar|2 bars|4 bars", "Grains"},
    {"Size", 0, 7, 1, 3, 'n', false, "1/64|1/32|1/16T|1/16|1/8T|1/8|1/4|1/2", "Grains"}, {"Rate", 0, 4, 1, 1, 'n', false, "1/32|1/16|1/8T|1/8|1/4", "Grains"}};




// ------------------------------------------------------------------ sampler: 16 pads, 16 voces
constexpr int kPads = 16;
class Sampler {
public:
    float p[kPads][SA_COUNT];
    std::atomic<const Sample*> smp[kPads];
    int sel = 0;
    Sampler() { for (int i = 0; i < kPads; ++i) { smp[i] = nullptr; for (int j = 0; j < SA_COUNT; ++j) p[i][j] = kSampSpec[j].def; } }
    void prepare(float sr) { sr_ = sr; }
    // semis: desplazamiento cromático (teclado)
    void trigger(int pad, int vel, int note, float semis = 0) {
        const Sample* s = smp[pad].load(); if (!s || s->size() < 64) return;
        const float* q = p[pad];
        const int grp = static_cast<int>(q[SA_CHOKE]);
        for (auto& v : v_) if (v.on && grp > 0 && v.pad != pad && static_cast<int>(p[v.pad][SA_CHOKE]) == grp) v.choke();
        Voice* v = nullptr; for (auto& x : v_) if (!x.on) { v = &x; break; }
        if (!v) { unsigned b = ~0u; for (auto& x : v_) if (x.age < b) { b = x.age; v = &x; } }
        const double len = static_cast<double>(s->size());
        double a = std::clamp(static_cast<double>(q[SA_START]), 0.0, 1.0) * len, b = std::clamp(static_cast<double>(q[SA_END]), 0.0, 1.0) * len;
        if (b < a) std::swap(a, b);
        if (b - a < 64) b = std::min(len, a + 64);
        if (v->on) { tailL_ += v->lastL; tailR_ += v->lastR; }   // voz robada: su última muestra se apaga en ~2 ms (sin clic)
        *v = Voice{}; v->on = true; v->s = s; v->pad = pad; v->note = note; v->age = ++clock_; v->a = a; v->b = b;
        v->rev = q[SA_REV] >= 0.5f; v->mode = static_cast<int>(q[SA_MODE]);
        v->inc = (s->sr / sr_) * std::exp2((q[SA_TUNE] + q[SA_FINE] / 100.0f + semis) / 12.0f) * (v->rev ? -1.0 : 1.0);
        v->pos = v->rev ? b - 1 : a;
        const float vs = q[SA_VEL]; v->vel = 1.0f - vs + vs * std::pow(vel / 127.0f, 1.3f);
    }
    void release(int note) { for (auto& v : v_) if (v.on && v.note == note && v.stage < 2 && v.mode != 0) v.stage = 2; }
    void allOff() { for (auto& v : v_) if (v.on) v.stage = 2; }
    bool active() const { for (auto& v : v_) if (v.on) return true; return false; }
    void render(float* L, float* R, int n) {
        for (int i = 0; i < n; ++i) L[i] = R[i] = 0.0f;
        for (auto& v : v_) {
            if (!v.on) continue;
            const float* q = p[v.pad]; float g, k; Svf::coefs(q[SA_FILT], q[SA_RES], sr_, g, k);
            const bool filt = std::fabs(q[SA_FILT]) > 0.02f, hp = q[SA_FILT] > 0;
            const float dg = 1.0f + q[SA_DRIVE] * 8.0f, dn = 1.0f / std::tanh(dg), bits = q[SA_BITS];
            const float pa = (q[SA_PAN] + 1.0f) * 0.25f * kPi, gl = std::cos(pa) * 1.4142f, gr = std::sin(pa) * 1.4142f;
            const float attInc = 1.0f / std::max(1.0f, q[SA_ATT] * sr_), relMul = v.choked ? std::exp(-1.0f / (0.004f * sr_)) : std::exp(-1.0f / (std::max(q[SA_REL], 0.003f) * 0.3f * sr_));
            const float lvl = q[SA_LVL] * v.vel;
            const Sample& s = *v.s; const size_t N = s.size();
            for (int i = 0; i < n && v.on; ++i) {
                // envolvente
                if (v.stage == 0) { v.env += attInc; if (v.env >= 1.0f) { v.env = 1.0f; v.stage = 1; } }
                else if (v.stage == 2) { v.env *= relMul; if (v.env < 1e-4f) { v.on = false; break; } }
                // lectura con interpolación lineal
                const size_t ix = std::min(static_cast<size_t>(std::max(0.0, v.pos)), N - 1); const float fr = static_cast<float>(std::clamp(v.pos - static_cast<double>(ix), 0.0, 1.0));
                const size_t ix2 = std::min(ix + 1, N - 1);
                float xl = s.L[ix] + (s.L[ix2] - s.L[ix]) * fr, xr = s.R[ix] + (s.R[ix2] - s.R[ix]) * fr;
                // fundido al final para no hacer clic
                const double rem = v.inc > 0 ? (v.b - v.pos) / v.inc : (v.pos - v.a) / -v.inc;
                float fe = v.mode == 2 ? 1.0f : static_cast<float>(std::min(1.0, rem / 96.0));
                v.pos += v.inc;
                if (v.inc > 0 ? v.pos >= v.b : v.pos < v.a) {
                    if (v.mode == 2) { const double span = v.b - v.a; v.pos = v.a + std::fmod(v.pos - v.a, span); if (v.pos < v.a) v.pos += span; }
                    else v.on = false;
                }
                if (filt) { xl = v.fl.process(xl, g, k, hp); xr = v.fr.process(xr, g, k, hp); }
                if (q[SA_DRIVE] > 0.005f) { xl = std::tanh(xl * dg) * dn; xr = std::tanh(xr * dg) * dn; }
                const float e = v.env * fe * lvl;
                v.lastL = crush(xl, bits) * e * gl; v.lastR = crush(xr, bits) * e * gr;
                L[i] += v.lastL; R[i] += v.lastR;
            }
            if (!v.on) { v.lastL = v.lastR = 0; }
        }
        if (tailL_ != 0.0f || tailR_ != 0.0f) {
            for (int i = 0; i < n; ++i) { L[i] += tailL_; R[i] += tailR_; tailL_ *= 0.9896f; tailR_ *= 0.9896f; }
            if (std::fabs(tailL_) < 1e-6f && std::fabs(tailR_) < 1e-6f) tailL_ = tailR_ = 0.0f;
        }
    }
private:
    struct Voice {
        bool on = false, rev = false, choked = false; int pad = 0, note = -1, mode = 0, stage = 0; unsigned age = 0;
        const Sample* s = nullptr; double pos = 0, inc = 1, a = 0, b = 0; float env = 0, vel = 1, lastL = 0, lastR = 0; Svf fl, fr;
        void choke() { choked = true; stage = 2; }
    };
    Voice v_[16]; float sr_ = 48000, tailL_ = 0, tailR_ = 0; unsigned clock_ = 0;
};

// ------------------------------------------------------------------ breaks: un loop cortado en semicorcheas que sigue el tempo
// Warp de un break: un batería de verdad no toca a tempo fijo (en el Amen las negras van de +17 ms a −49 ms de la rejilla
// recta a lo largo de los 4 compases: se va adelantando). Se sigue el pulso negra a negra por programación dinámica (Ellis,
// 2007): el camino de negras que mejor cae en bombo y caja sin saltos bruscos de tempo. Las semicorcheas se reparten dentro
// de cada negra y cada una suena a la velocidad justa para llenar su paso (repitch de ±1-3 %): el desfase no se acumula
struct BreakCuts { const Sample* s = nullptr; int n = 0; std::vector<double> pos; };
inline BreakCuts* makeCuts(const Sample& s, int n) {
    auto* c = new BreakCuts; c->s = &s; c->n = n; const size_t N = s.size(); c->pos.resize(static_cast<size_t>(n) + 1);
    for (int k = 0; k <= n; ++k) c->pos[static_cast<size_t>(k)] = k * static_cast<double>(N) / n;   // por si no se puede seguir: rejilla recta
    const int Q = n / 4, H = 256; if (Q < 2 || N < static_cast<size_t>(H) * 64) return c;
    // envolventes de golpe por tramas: graves (bombo), medios (caja) y agudos
    std::vector<float> lo, mi, hf; float l1 = 0, l2 = 0, prev = 0; double el = 0, em = 0, eh = 0; int cnt = 0;
    const float a1 = 1.0f - std::exp(-2.0f * kPi * 150.0f / s.sr), a2 = 1.0f - std::exp(-2.0f * kPi * 2500.0f / s.sr);
    for (size_t i = 0; i < N; ++i) {
        const float x = 0.5f * (s.L[i] + s.R[i]); l1 += (x - l1) * a1; l2 += (x - l2) * a2; const float m = l2 - l1, h = x - prev; prev = x;
        el += l1 * l1; em += m * m; eh += h * h;
        if (++cnt == H) { lo.push_back(std::log10(static_cast<float>(el) + 1e-9f)); mi.push_back(std::log10(static_cast<float>(em) + 1e-9f)); hf.push_back(std::log10(static_cast<float>(eh) + 1e-9f)); el = em = eh = 0; cnt = 0; }
    }
    auto fluxNorm = [](std::vector<float>& e) { for (size_t i = e.size(); i-- > 1;) e[i] = std::max(0.0f, e[i] - e[i - 1]); if (!e.empty()) e[0] = 0;
        double m = 0, q = 0; for (float x : e) { m += x; q += static_cast<double>(x) * x; } m /= e.size(); const double sd = std::sqrt(std::max(1e-12, q / e.size() - m * m)); for (float& x : e) x = static_cast<float>(x / sd); };
    fluxNorm(lo); fluxNorm(mi); fluxNorm(hf);
    const int F = static_cast<int>(lo.size()); std::vector<float> B(static_cast<size_t>(F));
    for (int i = 0; i < F; ++i) { const auto at = [&](int j) { return j < 0 || j >= F ? 0.0f : lo[static_cast<size_t>(j)] + mi[static_cast<size_t>(j)] + 0.3f * hf[static_cast<size_t>(j)]; }; B[static_cast<size_t>(i)] = std::max({at(i - 1), at(i), at(i + 1)}); }
    const double tau = static_cast<double>(F) / Q; const int W = static_cast<int>(0.3 * tau); const double alpha = 400;
    std::vector<std::vector<int>> pos(static_cast<size_t>(Q) + 1), from(static_cast<size_t>(Q) + 1); std::vector<std::vector<double>> sc(static_cast<size_t>(Q) + 1);
    for (int q = 0; q <= Q; ++q) {
        const int ctr = static_cast<int>(q * tau), a = q == 0 ? 0 : std::max(1, ctr - W);
        const int z = q == 0 ? static_cast<int>(0.1 * tau) : q == Q ? F - 1 : std::min(F - 1, ctr + W);
        for (int t = a; t <= z; ++t) {
            double best = q ? -1e18 : 0; int bi = -1;
            if (q) for (size_t j = 0; j < pos[static_cast<size_t>(q) - 1].size(); ++j) {
                const int tp = pos[static_cast<size_t>(q) - 1][j]; if (tp >= t) continue;
                const double r = std::log((t - tp) / tau), v = sc[static_cast<size_t>(q) - 1][j] - alpha * r * r; if (v > best) { best = v; bi = static_cast<int>(j); }
            }
            if (q && bi < 0) continue;
            pos[static_cast<size_t>(q)].push_back(t); sc[static_cast<size_t>(q)].push_back(best + (q == Q ? 0.0 : B[static_cast<size_t>(t)])); from[static_cast<size_t>(q)].push_back(bi);
        }
        if (pos[static_cast<size_t>(q)].empty()) return c;
    }
    std::vector<double> beat(static_cast<size_t>(Q) + 1); size_t j = 0; double bs = -1e18;
    for (size_t k = 0; k < sc[static_cast<size_t>(Q)].size(); ++k) if (sc[static_cast<size_t>(Q)][k] > bs) { bs = sc[static_cast<size_t>(Q)][k]; j = k; }
    for (int q = Q; q >= 0; --q) { beat[static_cast<size_t>(q)] = pos[static_cast<size_t>(q)][j] * static_cast<double>(H); j = static_cast<size_t>(std::max(0, from[static_cast<size_t>(q)][j])); }
    // el seguidor marca cada pulso un poco tarde (la trama donde sube la energía): se lleva el primero al principio del archivo
    // (los breaks empiezan en el golpe) y todos se mueven igual. El último (donde vuelve a empezar) sigue el tempo que llevaba el
    // batería: si el archivo trae un resto de más al final (cortado por su duración), ese resto no se usa y nada se estira
    const double bias = beat[0];
    for (int q = 0; q <= Q; ++q) beat[static_cast<size_t>(q)] = std::clamp(beat[static_cast<size_t>(q)] - bias, 0.0, static_cast<double>(N));
    for (int q = 1; q <= Q; ++q) if (beat[static_cast<size_t>(q)] <= beat[static_cast<size_t>(q) - 1] + 64) return c;   // algo raro: rejilla recta
    std::vector<double> cp(static_cast<size_t>(n) + 1);
    for (int k = 0; k <= n; ++k) { const int q = std::min(Q - 1, k / 4); cp[static_cast<size_t>(k)] = beat[static_cast<size_t>(q)] + (k - 4 * q) / 4.0 * (beat[static_cast<size_t>(q) + 1] - beat[static_cast<size_t>(q)]); }
    // ataque: los golpes claros deben sonar ~3 ms después del inicio de su semicorchea (lo justo para no comerse el ataque).
    // Se mide dónde cae de verdad (envolvente de 0,5 ms: primer cruce del 50 % tras el valle) y se mueven todos los cortes lo mismo.
    // Medido antes de esto: de 12 a 25 ms tarde según el break (el Amen, el que más: sonaba por detrás de la batería)
    {
        std::vector<float> e(N); float acc = 0, gpk = 0; const float co = 1.0f - std::exp(-1.0f / (0.0005f * s.sr));
        for (size_t i = 0; i < N; ++i) { acc += (std::fabs(s.L[i]) + std::fabs(s.R[i]) - acc) * co; e[i] = acc; gpk = std::max(gpk, acc); }
        const double sl = static_cast<double>(N) / n; std::vector<double> d;
        for (int k = 0; k < n; ++k) {
            const long lo = std::max(0L, static_cast<long>(cp[static_cast<size_t>(k)] - 0.003 * s.sr)), hi = std::min(static_cast<long>(N) - 1, static_cast<long>(cp[static_cast<size_t>(k)] + 0.4 * sl));
            float mx = 0; long at = lo; for (long j = lo; j <= hi; ++j) if (e[static_cast<size_t>(j)] > mx) { mx = e[static_cast<size_t>(j)]; at = j; }
            if (mx < 0.35f * gpk) continue;
            long vj = at; float vm = mx; for (long j = at; j >= lo; --j) if (e[static_cast<size_t>(j)] < vm) { vm = e[static_cast<size_t>(j)]; vj = j; }
            long t = vj; for (long j = vj; j <= at; ++j) if (e[static_cast<size_t>(j)] >= vm + 0.5f * (mx - vm)) { t = j; break; }
            d.push_back(static_cast<double>(t) - cp[static_cast<size_t>(k)]);
        }
        if (d.size() >= 4) {
            std::sort(d.begin(), d.end()); const double shift = d[d.size() / 2] - 0.003 * s.sr;
            for (double& x : cp) x = std::clamp(x + shift, 0.0, static_cast<double>(N - 1));
        }
    }
    for (int k = 1; k <= n; ++k) if (cp[static_cast<size_t>(k)] <= cp[static_cast<size_t>(k) - 1]) return c;   // algo raro: rejilla recta
    c->pos = cp;
    return c;
}

class Breaks {
public:
    std::atomic<const BreakCuts*> cuts{nullptr};
    float p[BK_COUNT]; bool hold[8] = {}; bool on = false;
    std::atomic<const Sample*> smp{nullptr};
    std::atomic<int> lastSlice{-1};
    Breaks() { for (int j = 0; j < BK_COUNT; ++j) p[j] = kBrkSpec[j].def; }
    void prepare(float sr) { sr_ = sr; }
    int bars() const { static const int b[4] = {1, 2, 4, 8}; return b[std::clamp(static_cast<int>(p[BK_BARS]), 0, 3)]; }   // compases del archivo
    int loopBars() const { const int l = static_cast<int>(p[BK_LOOP] + 0.5f), fb = bars(); return l == 1 ? 1 : l == 2 ? std::min(2, fb) : fb; }   // compases que se repiten
    void setHold(int k, bool v) { hold[k] = v; if (v && (k == 0 || k == 6)) repIdx_ = -1; if (v && k == 2) halfStart_ = -1; }
    // nota MIDI: salta a ese corte (y lo toca si el break no está en marcha)
    bool startPending_ = false;
    // la próxima semicorchea suena otro corte (0-15) y luego sigue donde iba, sin moverse de sitio (Kaks automático)
    void sub(int k16) { sub_ = std::clamp(k16, 0, 15); }
    void jump(int k16, float bpm, bool playing) {
        const Sample* s = smp.load(); if (!s) return;
        const int n = loopBars() * 16, target = (k16 * n / 16) % n;
        jumpTo_ = target;
        if (!playing) { const double spb = sr_ * 60.0 / bpm / 4.0; startSlice(*s, target, spb, bpm, 1, false); }
    }
    // pos0: posición en semicorcheas al empezar el bloque, dp: avance por muestra
    void render(float* L, float* R, int n, double pos0, double dp, float bpm, bool playing) {
        for (int i = 0; i < n; ++i) L[i] = R[i] = 0.0f;
        const Sample* s = smp.load();
        const double spb = sr_ * 60.0 / bpm / 4.0;
        if (s && playing && on) {
            // al encenderlo o al arrancar el Oxi, el break espera al 1 del compás y empieza desde su principio
            if (lastStep_ == -1000000) startPending_ = true;
            for (int i = 0; i < n; ++i) {
                const long st = static_cast<long>(std::floor(pos0 + dp * i));
                if (st == lastStep_) continue;
                lastStep_ = st;
                if (startPending_) {
                    if (((st % 16) + 16) % 16 != 0) continue;   // aún no es el 1 del compás (4/4: 16 semicorcheas)
                    const int nb = loopBars() * 16; offset_ = static_cast<int>(((-st) % nb + nb) % nb); jumpTo_ = -1; startPending_ = false;
                }
                step(*s, st, spb, bpm, i);
            }
        } else lastStep_ = -1000000;
        if (!s) { for (auto& v : v_) v.on = false; return; }
        float g, k; Svf::coefs(p[BK_FILT], p[BK_RES], sr_, g, k);
        const bool filt = std::fabs(p[BK_FILT]) > 0.02f, hp = p[BK_FILT] > 0;
        const float dg = 1.0f + p[BK_DRIVE] * 8.0f, dn = 1.0f / std::tanh(dg), lvl = p[BK_LVL] * (s->norm > 0.0f ? s->norm : 1.0f);   // norm: break igualado (−14 LUFS)
        // Tape stop: la velocidad cae a 0 en medio compás mientras se mantiene y vuelve en una corchea al soltar
        const float tapeTo = hold[3] ? 0.0f : 1.0f, tapeK = 1.0f / static_cast<float>(spb * (hold[3] ? 8.0 : 2.0));
        const float tape0 = tape_; tape_ = tape_ < tapeTo ? std::min(tapeTo, tape_ + tapeK * n) : std::max(tapeTo, tape_ - tapeK * n);
        for (auto& v : v_) {
            if (!v.on) continue;
            if (v.delay >= n) { v.delay -= n; continue; }
            const size_t N = s->size();
            for (int i = std::max(0, v.delay); i < n; ++i) {
                const float tp = tape0 + (tape_ - tape0) * (static_cast<float>(i) / n);
                if (v.left <= 0) { v.on = false; break; }
                const float fe = std::min({1.0f, v.age / 96.0f, v.left / 96.0f});
                const long ix = static_cast<long>(std::floor(v.pos));
                if (ix >= 0 && ix + 1 < static_cast<long>(N)) {
                    const float fr = static_cast<float>(v.pos - ix);
                    L[i] += (s->L[ix] + (s->L[ix + 1] - s->L[ix]) * fr) * fe;
                    R[i] += (s->R[ix] + (s->R[ix + 1] - s->R[ix]) * fr) * fe;
                }
                v.pos += v.inc * tp; ++v.age; --v.left;
            }
            v.delay = 0;
        }
        for (int i = 0; i < n; ++i) {
            float xl = L[i], xr = R[i];
            if (filt) { xl = fl_.process(xl, g, k, hp); xr = fr_.process(xr, g, k, hp); }
            if (p[BK_DRIVE] > 0.005f) { xl = std::tanh(xl * dg) * dn; xr = std::tanh(xr * dg) * dn; }
            L[i] = crush(xl, p[BK_BITS]) * lvl; R[i] = crush(xr, p[BK_BITS]) * lvl;
        }
    }
private:
    struct V { bool on = false; double pos = 0, inc = 1; long left = 0, age = 0; int delay = 0; };
    void step(const Sample& s, long st, double spb, float bpm, int at) {
        const int n = loopBars() * 16;
        if (jumpTo_ >= 0) { offset_ = static_cast<int>(((jumpTo_ - st) % n + n) % n); jumpTo_ = -1; }
        int idx = static_cast<int>(((st + offset_) % n + n) % n);
        double rate = 1, len = 1; int reps = 1; bool rev = false;
        if (sub_ >= 0) { idx = (sub_ * n / 16) % n; sub_ = -1; }
        if (hold[5] || rnd() < p[BK_RAND]) idx = static_cast<int>(rnd() * n) % n;
        if (hold[2]) {
            if (halfStart_ < 0) { halfStart_ = st; halfIdx_ = idx; }
            const long k = st - halfStart_; if (k % 2) return;
            idx = static_cast<int>((halfIdx_ + k / 2) % n); rate *= 0.5; len = 2;
        }
        if (hold[6]) {   // Freeze: el corte en el que estaba, repetido a 1/64: se queda congelado zumbando
            if (repIdx_ < 0) { repIdx_ = idx; repStart_ = st; }
            idx = repIdx_; reps = 4;
        } else if (hold[0]) {
            // Repeat: vuelve una y otra vez sobre un trozo del tamaño del knob (1/32 = cada corte dos veces)
            static const int SZ[6] = {0, 1, 2, 4, 8, 16};
            const int sz = SZ[std::clamp(static_cast<int>(p[BK_RSIZE]), 0, 5)];
            if (repIdx_ < 0) { repIdx_ = idx; repStart_ = st; }
            if (sz == 0) { idx = repIdx_; reps = 2; }
            else idx = static_cast<int>((repIdx_ + ((st - repStart_) % sz)) % n);
        }
        else if (rnd() < p[BK_STUT]) { idx = lastIdx_ >= 0 ? lastIdx_ : idx; reps = rnd() < 0.5f ? 2 : 1; }
        if (hold[4]) len *= 0.35;   // Gate: cada corte suena solo un tercio
        rev = hold[1] || rnd() < p[BK_REV];
        lastIdx_ = idx; lastSlice = idx % 16;
        for (int r = 0; r < reps; ++r) startSlice(s, idx, spb, bpm, len / reps * p[BK_GATE], rev, at + static_cast<int>(r * spb / reps), rate);
    }
    void startSlice(const Sample& s, int idx, double spb, float bpm, double lenSteps, bool rev, int delay = 0, double rate = 1) {
        const int n = bars() * 16; const double N = static_cast<double>(s.size()), sl = N / n;   // los cortes son del archivo entero
        const double srcBpm = bars() * 4 * 60.0 / (N / s.sr);
        const BreakCuts* c = cuts.load(std::memory_order_acquire); const bool cut = c && c->s == &s && c->n == n;   // cortes en los golpes reales
        const double a = cut ? c->pos[static_cast<size_t>(idx)] : idx * sl, b = cut ? c->pos[static_cast<size_t>(idx) + 1] : (idx + 1) * sl;
        // con warp, cada corte suena a la velocidad justa para llenar su semicorchea (su largo real entre dos pulsos)
        const double inc = (cut ? (b - a) / spb : (bpm / srcBpm) * (s.sr / sr_)) * rate * std::exp2(p[BK_TUNE] / 12.0);
        V* v = nullptr; for (auto& x : v_) if (!x.on) { v = &x; break; } if (!v) v = &v_[0];
        v->on = true; v->delay = delay; v->age = 0; v->left = static_cast<long>(lenSteps * spb);
        v->inc = rev ? -inc : inc; v->pos = rev ? b - 1 : a;
    }
    float rnd() { seed_ = seed_ * 1664525u + 1013904223u; return (seed_ >> 8) * (1.0f / 16777216.0f); }
    V v_[6]; float sr_ = 48000, tape_ = 1; long lastStep_ = -1000000, halfStart_ = -1, repStart_ = 0; int offset_ = 0, jumpTo_ = -1, sub_ = -1, repIdx_ = -1, halfIdx_ = 0, lastIdx_ = -1; uint32_t seed_ = 12345;
    Svf fl_, fr_;
};

// ------------------------------------------------------------------ granular: graba 8 s de la fuente y los reparte en granos
class Granular {
public:
    float p[GR_COUNT]; bool on = false, freeze = false;
    static constexpr int kSeg = 96, kMaxG = 64;
    std::atomic<float> segPk[kSeg]; std::atomic<float> gpos[16]; std::atomic<int> ngr{0};
    std::atomic<float> headFrac{0};
    Granular() { for (int j = 0; j < GR_COUNT; ++j) p[j] = kGrSpec[j].def; for (auto& s : segPk) s = 0; for (auto& g : gpos) g = -1; }
    void prepare(float sr) { sr_ = sr; N_ = static_cast<int>(sr * 8); ring_.assign(static_cast<size_t>(N_), 0.0f); g_.reserve(kMaxG + 8); notes_.reserve(128); }
    void noteOn(int n) { notes_.erase(std::remove(notes_.begin(), notes_.end(), n), notes_.end()); if (notes_.size() < 64) notes_.push_back(n); }
    void noteOff(int n) { notes_.erase(std::remove(notes_.begin(), notes_.end(), n), notes_.end()); }
    void allOff() { notes_.clear(); }
    // escribe la fuente (mono) en el anillo
    void record(const float* L, const float* R, int n) {
        if (!on || freeze) return;
        const int segLen = N_ / kSeg;
        for (int i = 0; i < n; ++i) {
            const float x = 0.5f * (L[i] + R[i]) + p[GR_FB] * fbBuf_[i];
            ring_[static_cast<size_t>(w_)] = x;
            const int sg = w_ / segLen; if (w_ % segLen == 0) segAcc_ = 0; segAcc_ = std::max(segAcc_, std::fabs(x)); if (sg < kSeg) segPk[sg] = segAcc_;
            if (++w_ >= N_) w_ = 0;
        }
        headFrac = static_cast<float>(w_) / N_;
    }
    // p0: posición del reloj al empezar el bloque (en semicorcheas), dp: cuánto avanza por muestra, bpm: tempo (modo Sync)
    void render(float* L, float* R, int n, double p0 = 0, double dp = 0, float bpm = 120) {
        for (int i = 0; i < n; ++i) { L[i] = R[i] = 0.0f; fbBuf_[i] = 0.0f; }
        if (!on) { g_.clear(); ngr = 0; return; }
        bool gate = true; float semi = 0;
        if (p[GR_MODE] >= 0.5f) { gate = !notes_.empty(); if (gate) semi = static_cast<float>(notes_.back() - 60); }
        const bool sync = p[GR_TIME] >= 0.5f;
        const double s16 = sr_ * 60.0 / std::clamp(bpm, 40.0f, 300.0f) / 4.0;   // muestras por semicorchea
        static const float kSz[8] = {0.25f, 0.5f, 2.0f / 3.0f, 1, 4.0f / 3.0f, 2, 4, 8}, kRt[5] = {0.5f, 1, 4.0f / 3.0f, 2, 4}, kBk[7] = {1, 2, 4, 8, 16, 32, 64};
        const auto pick = [&](const float* t, int nt, int j) { return t[std::clamp(static_cast<int>(p[j] + 0.5f), 0, nt - 1)]; };
        const int size = std::max(64, sync ? std::min(N_ / 2, static_cast<int>(pick(kSz, 8, GR_SSIZE) * s16)) : static_cast<int>(p[GR_SIZE] * sr_));
        const float rate = std::min(8.0f, std::exp2((p[GR_PITCH] + semi) / 12.0f));
        const float div = pick(kRt, 5, GR_SRATE), dens = sync ? static_cast<float>(sr_ / (div * s16)) : p[GR_DENS];
        const float norm = 1.5f / std::sqrt(std::max(1.0f, dens * size / sr_));
        const auto spawn = [&](int delay) {
            const float spray = rnd() * p[GR_SPRAY] * sr_ * 1.5f;
            // Sync: leen justo lo que sonó hace «Back» (como mucho lo que cabe en los 8 s del anillo)
            const float back = sync ? std::min(static_cast<float>(N_ - 2 * size) - spray, static_cast<float>(pick(kBk, 7, GR_SPOS) * s16) + size * std::max(rate, 1.0f)) + spray
                                    : (0.05f + p[GR_POS] * 7.0f) * sr_ + size * std::max(rate, 1.0f) + spray;
            G g; g.pos = std::fmod(w_ - static_cast<double>(back), static_cast<double>(N_)); if (g.pos < 0) g.pos += N_; g.len = size; g.age = 0;
            g.inc = rnd() < p[GR_REV] ? -rate : rate;
            const float pan = 0.5f + (rnd() - 0.5f) * p[GR_SPREAD]; g.gl = std::cos(pan * kPi * 0.5f); g.gr = std::sin(pan * kPi * 0.5f);
            g.delay = delay; g_.push_back(g);
        };
        if (gate && sync && dp > 0) {
            // un grano en cada paso de la rejilla que cae dentro de este bloque, en su muestra exacta
            const double a = std::floor(p0 / div), b = std::floor((p0 + dp * n) / div);
            for (double m = a + 1; m <= b && static_cast<int>(g_.size()) < kMaxG; m += 1) spawn(std::clamp(static_cast<int>((m * div - p0) / dp), 0, n - 1));
            acc_ = 0;
        } else if (gate && !sync) {
            acc_ += dens * n / sr_;
            while (acc_ >= 1 && static_cast<int>(g_.size()) < kMaxG) { acc_ -= 1; spawn(static_cast<int>(rnd() * n)); }
        } else acc_ = 0;
        const float lvl = p[GR_LVL];
        for (size_t k = g_.size(); k-- > 0;) {
            G& g = g_[k];
            for (int i = g.delay; i < n && g.age < g.len; ++i) {
                const int ix = static_cast<int>(g.pos); const float fr = static_cast<float>(g.pos - ix);
                const float a = ring_[static_cast<size_t>(ix)], b = ring_[static_cast<size_t>(ix + 1 >= N_ ? 0 : ix + 1)];
                const float ph = static_cast<float>(g.age) / g.len, win = 0.5f - 0.5f * fsin(ph + 0.25f);   // Hann
                const float v = (a + (b - a) * fr) * win * norm;
                L[i] += v * g.gl * lvl; R[i] += v * g.gr * lvl; fbBuf_[i] += v;
                g.pos += g.inc; if (g.pos >= N_) g.pos -= N_; if (g.pos < 0) g.pos += N_; ++g.age;
            }
            g.delay = 0;
            if (g.age >= g.len) { g_[k] = g_.back(); g_.pop_back(); }
        }
        ngr = static_cast<int>(g_.size());
        for (int j = 0; j < 16; ++j) gpos[j] = j < static_cast<int>(g_.size()) ? static_cast<float>(g_[static_cast<size_t>(j)].pos / N_) : -1.0f;
    }
private:
    struct G { double pos, inc; int len, age, delay; float gl, gr; };
    float rnd() { seed_ = seed_ * 1664525u + 1013904223u; return (seed_ >> 8) * (1.0f / 16777216.0f); }
    std::vector<float> ring_; std::vector<G> g_; std::vector<int> notes_;
    float sr_ = 48000, acc_ = 0, segAcc_ = 0, fbBuf_[1024] = {}; int N_ = 1, w_ = 0; uint32_t seed_ = 777;
};



}  // namespace gb
