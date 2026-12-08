// phatty.h — sinte mono al estilo del Moog Slim Phatty / Little Phatty para Freon Machine.
//
// Lo que tiene el Slim Phatty (manual de Moog y reseñas): 2 osciladores con forma de onda continua (triángulo → sierra →
// cuadrada → pulso estrecho), octava 16'/8'/4'/2' en cada uno, osc 2 desplazable ±7 semitonos y con sync al osc 1; filtro
// Moog en escalera con 1 a 4 polos (6/12/18/24 dB), Overload (la entrada del filtro se satura), seguimiento de teclado y
// cantidad de envolvente bipolar (a las 12 = 0); dos ADSR (filtro y volumen) y glide; modulación: una fuente (las 4 formas
// del LFO, envolvente del filtro o S&H, osc 2 o ruido) hacia un destino (afinación, filtro, forma de onda u osc 2), con
// Mod Amount como profundidad máxima que la rueda de modulación recorre de 0 a ese máximo (sin rueda, no hay modulación).
//
// Rangos del original que se conocen: corte 20 Hz–16 kHz, LFO 0,2–50 Hz. Las curvas exactas de cada knob no están
// publicadas: aquí son estimaciones (exponenciales) para ajustar a oído con un Slim Phatty al lado.
// El camino osciladores → filtro corre a 2× y se diezma, como el motor Moog.
#pragma once
#include "dsp.h"

namespace gb {

struct PhattyParams {
    int   oct1 = 1, oct2 = 1;                  // 0 = 16', 1 = 8', 2 = 4', 3 = 2'
    float wave1 = 0.38f, wave2 = 0.38f;        // 0 triángulo · 0,38 sierra · 0,69 cuadrada · 1 pulso estrecho
    float lvl1 = 1.0f, lvl2 = 0.8f;
    float freq2 = 0.0f;                        // osc 2: −7…+7 semitonos
    float cutoff = 800.0f, reso = 0.2f, egAmt = 0.3f, kbd = 0.5f, overload = 0.2f;   // egAmt: −1…1
    int   poles = 3;                           // 0..3 = 1..4 polos
    float fA = 0.002f, fD = 0.3f, fS = 0.3f, fR = 0.3f, A = 0.002f, D = 0.5f, S = 0.8f, R = 0.2f;
    float glide = 0.05f, lfoRate = 3.0f, modAmt = 0.0f, modWheel = 0.0f, vel = 0.3f, volume = 0.75f;
    int   modSrc = 0, modDst = 0;              // fuente: 0 tri, 1 cuadrada, 2 sierra, 3 rampa, 4 env. filtro, 5 osc 2, 6 S&H, 7 ruido
                                               // destino: 0 afinación, 1 filtro, 2 forma de onda, 3 osc 2
    int   ladder = 0;                          // 0 clásico (Huovilainen), 1 mejorado (D'Angelo-Välimäki)
    bool  sync = false, glideOn = false;
};

// escalera de Huovilainen (como en moog.h) con salida en la etapa que toque: 1 a 4 polos. La realimentación sale siempre de
// la cuarta etapa, como en el Phatty (por eso la resonancia suena igual con cualquier número de polos)
// Medido en el Slim Phatty de Jorge (8-12-2026): su filtro no satura con el nivel normal (el espectro no cambia con el nivel de los
// osciladores), la resonancia se come el grave como un ladder sin compensar (−3,4 dB con poca, −15,8 dB a tope) y la autooscilación
// suena unos 3 dB por debajo de la sierra. Por eso la señal entra baja a la escalera (kIn), la realimentación tiene su propio techo
// (kFb, que fija el nivel de la autooscilación) y no se compensa la pérdida de grave. kRes0: un poco de resonancia aun con el mando a 0
// (el codo del real es algo más marcado que el de un ladder ideal)
struct PhattyLadder {
    static constexpr float kIn = 0.1f, kFb = 0.308f, kRes0 = 0.25f;
    float sr = 96000.0f, st[4] = {}, stT[3] = {}, d[6] = {}, tune = 0.0f, resQ = 0.0f, fbC = 1.0f;
    static constexpr float kTh = 1.22070313f;
    static float th(float x) { x = std::clamp(x, -3.0f, 3.0f); return x * (27.0f + x * x) / (27.0f + 9.0f * x * x); }
    void reset() { for (float& v : st) v = 0; for (float& v : stT) v = 0; for (float& v : d) v = 0; }
    void set(float fc, float res) {
        const float f = std::clamp(fc, 10.0f, 0.45f * sr) / sr, f2 = f * f, f3 = f2 * f;
        tune = (1.0f - std::exp(-2.0f * kPi * f * (1.8730f * f3 + 0.4955f * f2 - 0.6490f * f + 0.9988f))) / kTh;
        resQ = (4.0f * res + kRes0) * (-3.9364f * f2 + 1.8409f * f + 0.9968f);
    }
    float process(float x, int poles) {
        float in = x - resQ * fbC * th(d[5] / fbC);
        d[0] = st[0] = d[0] + tune * (th(in * kTh) - stT[0]);
        for (int k = 1; k < 4; ++k) { in = st[k - 1]; stT[k - 1] = th(in * kTh); st[k] = d[k] + tune * (stT[k - 1] - (k != 3 ? stT[k] : th(d[k] * kTh))); d[k] = st[k]; }
        d[5] = (st[3] + d[4]) * 0.5f; d[4] = st[3];
        return poles >= 3 ? d[5] : st[std::clamp(poles, 0, 2)];
    }
};

class PhattyVoice {
public:
    PhattyParams p;
    void prepare(float s) {
        sr_ = s; srOs_ = 2.0f * s; lad_.sr = dvl_.sr = srOs_; lad_.reset(); dvl_.reset(); dec_.setup(sr_); fenv_.sr = aenv_.sr = sr_;
        for (Smoother* m : {&sCut_, &sRes_, &sVol_, &sOl_}) m->setup(sr_, 6.0f);
        sCut_.y = p.cutoff; sRes_.y = p.reso; sVol_.y = p.volume; sOl_.y = p.overload; held_ = 0; envK_ = 1.0f - std::exp(-1.0f / (0.0008f * sr_)); feS_ = aeS_ = 0;
    }
    void noteOn(int note, int vel) {
        const bool legato = held_ > 0 && aenv_.active();
        push(note); target_ = static_cast<float>(note); vel_ = vel / 127.0f;
        if (!p.glideOn || !played_) semi_ = target_;
        played_ = true;
        if (!legato) { fenv_.gateOn(); aenv_.gateOn(); }
    }
    void noteOff(int note) { remove(note); if (held_ > 0) { target_ = static_cast<float>(stack_[held_ - 1]); return; } fenv_.gateOff(); aenv_.gateOff(); }
    void allNotesOff() { held_ = 0; fenv_.gateOff(); aenv_.gateOff(); }
    bool active() const { return aenv_.active(); }

    void render(float* out, int n) {
        const float gl = p.glideOn ? 1.0f - std::exp(-1.0f / (std::max(p.glide, 0.001f) * 0.33f * sr_)) : 1.0f;
        static const float kOct[4] = {-12, 0, 12, 24};
        const float o1 = kOct[std::clamp(p.oct1, 0, 3)], o2 = kOct[std::clamp(p.oct2, 0, 3)] + p.freq2;
        const float vs = velGain(vel_, p.vel), lfoInc = p.lfoRate / sr_;
        const float depth = std::clamp(p.modAmt * p.modWheel, 0.0f, 1.0f);   // la rueda recorre de 0 al Mod Amount
        const float kt = p.kbd, ktS = 0.817f * kt + 0.162f * kt * kt;
        const float egOct = (p.egAmt < 0.0f ? -6.99f : 6.99f) * std::max(0.0f, std::fabs(p.egAmt) - 0.063f);
        for (int i = 0; i < n; ++i) {
            semi_ += (target_ - semi_) * gl;
            // LFO y fuente de modulación (−1…1)
            lfo_ += lfoInc; if (lfo_ >= 1.0f) { lfo_ -= 1.0f; shVal_ = noise_.next(); }
            // las envolventes pasan por un suavizado de ~1 ms, como la curva de un circuito real: al empezar cada nota la subida no hace
            // esquina (esa esquina sonaba a click en los graves, comparado con el Slim Phatty de Jorge, 6-12-2026)
            feS_ += (fenv_.process(p.fA, p.fD, p.fS, p.fR) - feS_) * envK_; aeS_ += (aenv_.process(p.A, p.D, p.S, p.R) - aeS_) * envK_;
            const float fe = feS_, ae = aeS_;
            float src = 0;
            switch (p.modSrc) {
                case 0: src = 4.0f * std::fabs(lfo_ - 0.5f) - 1.0f; break;   // triángulo
                case 1: src = lfo_ < 0.5f ? 1.0f : -1.0f; break;              // cuadrada
                case 2: src = 1.0f - 2.0f * lfo_; break;                      // sierra (baja)
                case 3: src = 2.0f * lfo_ - 1.0f; break;                      // rampa (sube)
                case 4: src = fe; break;                                      // envolvente del filtro
                case 5: src = o2last_; break;                                 // osc 2 (a frecuencia de audio)
                case 6: src = shVal_; break;                                  // S&H
                default: src = noise_.next(); break;                          // ruido
            }
            const float m = src * depth;
            const float pm = p.modDst == 0 ? m * 12.0f : 0.0f, om = p.modDst == 3 ? m * 12.0f : 0.0f, wm = p.modDst == 2 ? m : 0.0f;
            const float note1 = semi_ + o1 + pm, note2 = semi_ + o2 + pm + om;
            if (note1 != n1K_) { n1K_ = note1; f1K_ = mtof(note1); } if (note2 != n2K_) { n2K_ = note2; f2K_ = mtof(note2); }
            const float dt1 = f1K_ / srOs_, dt2 = f2K_ / srOs_;
            // filtro: corte × seguimiento de teclado × envolvente × modulación (±4 octavas). Medido en el Slim Phatty de Jorge (8-12-2026):
            // el teclado gira alrededor de la nota 50 (Re 3) y a tope sigue 0,98 octavas por octava (a la mitad, 0,45); el EG Amount
            // tiene un hueco de ±4 pasos en el centro y luego mueve 0,11 octavas por paso del mando: a tope, ±6,5 octavas
            const float cut = sCut_.process(p.cutoff), res = sRes_.process(p.reso), ol = sOl_.process(p.overload), vol = sVol_.process(p.volume);
            const float oct = (note1 - 50.0f) / 12.0f * ktS + egOct * fe * (0.6f + 0.4f * vs) + (p.modDst == 1 ? m * 4.0f : 0.0f);
            const bool dv = p.ladder == 1; if (dv != dvK_) { dvK_ = dv; lad_.reset(); dvl_.reset(); cutK_ = -1; }   // al cambiar de modelo, sin restos del otro
            if (oct != octK_ || cut != cutK_ || res != resK_) { octK_ = oct; cutK_ = cut; resK_ = res; if (dv) dvl_.set(cut * std::exp2(oct), res * 1.08f); else lad_.set(cut * std::exp2(oct), res * 1.08f); }
            // Overload medido en el Slim Phatty de Jorge (8-12-2026): actúa después del filtro (con el corte a la mitad, la sierra
            // filtrada se sigue volviendo cuadrada) y es una curva fija según la señal que entra (igual con el osc a la mitad o entero):
            // ganancia en el centro de ×1 a ×32 y techo suave; la sierra se va volviendo casi cuadrada y sube hasta 8 dB
            const float olS = 1.0f + 30.926247f * std::pow(ol, 2.238989f), olC = 0.969923f + 0.282562f * ol + 2.690599f * std::exp(-ol / 0.12f), olW = std::min(1.0f, ol / 0.05f);
            const float w1 = std::clamp(p.wave1 + wm, 0.0f, 1.0f), w2 = std::clamp(p.wave2 + wm, 0.0f, 1.0f);
            float os[2];
            for (float& o : os) {
                ph1_ += dt1; bool wrap = false; if (ph1_ >= 1.0f) { ph1_ -= 1.0f; wrap = true; }
                ph2_ += dt2; if (ph2_ >= 1.0f) ph2_ -= 1.0f;
                if (p.sync && wrap) ph2_ = ph1_ * (dt2 / dt1);   // sync duro: el osc 2 vuelve a empezar con el 1
                const float a = wave(w1, ph1_, dt1), b = wave(w2, ph2_, dt2); o2last_ = b;
                const float mix = (p.lvl1 * a + p.lvl2 * b) * 0.5f;
                if (dv) o = dvl_.process(softClip(mix) * 1.4f, p.poles) * (1.0f + 0.7f * dvl_.resQ) * 0.8f;
                else {   // un ruido mínimo (−190 dB) para que la autooscilación arranque con los osciladores a 0, como en el real
                    rng_ = rng_ * 1664525u + 1013904223u; lad_.fbC = PhattyLadder::kFb * PhattyLadder::kIn;
                    o = lad_.process((mix + static_cast<float>(static_cast<int32_t>(rng_)) * 2.3e-15f) * PhattyLadder::kIn, p.poles) * (1.12f * (1.0f + PhattyLadder::kRes0) / PhattyLadder::kIn);
                }
                if (ol > 0.0f) { const float w = kOlU * o * olS / olC, y = olC * w / std::pow(1.0f + std::pow(std::fabs(w), kOlN), 1.0f / kOlN) / kOlU; o += (y - o) * olW; }
            }
            float y = dec_.process(os[0], os[1]) * ae * vol * vol * vs;
            const float hp = y - hpX_ + 0.9995f * hpY_; hpX_ = y; hpY_ = hp;
            out[i] = hp;
        }
    }

private:
    // Formas medidas en el Slim Phatty de Jorge (8-12-2026, mando de 0 a 127):
    //  · 0-44: el triángulo (redondeado: triángulo + 0,9 de seno) se funde con la sierra (tabla kTri)
    //  · 44-89,5: la rampa de la sierra se encoge y al final de cada ciclo crece un pulso cada vez más ancho, hasta la cuadrada
    //    (tablas kRamp y kPulse; ancho del pulso del 0 al 50 %). La cuadrada queda 3,6 dB por encima de la sierra, como el real
    //  · 89,5-127: pulso que se estrecha del 50 % al 9 %, y baja de nivel como el real (−3,7 dB respecto a la sierra al final)
    static constexpr float kOlU = 1.33f, kOlN = 1.424627f;   // escala: una sierra entera = la del Phatty medido; dureza del codo
    static float tab(const float* t, float c) { const float k = std::clamp(c / 4.0f, 0.0f, 11.999f); const int i = static_cast<int>(k); return t[i] + (t[i + 1] - t[i]) * (k - static_cast<float>(i)); }
    static float fsin(float ph) {   // seno de 2π·ph, plegado a ±π/2 y serie de 7.º grado (error < 2e-4)
        float y = 6.28318531f * (ph - std::floor(ph + 0.5f));
        if (y > 1.57079633f) y = 3.14159265f - y; else if (y < -1.57079633f) y = -3.14159265f - y;
        const float y2 = y * y; return y * (1.0f - y2 * (0.16666667f - y2 * (0.00833333f - y2 * 0.00019841f)));
    }
    static float wave(float w, float ph, float dt) {
        static const float kTri[13] = {0.99f, 0.94f, 0.80f, 0.67f, 0.53f, 0.41f, 0.29f, 0.22f, 0.17f, 0.14f, 0.13f, 0.14f, 0.0f};   // CC 0, 4 … 48
        static const float kRamp[13] = {1.0f, 0.99f, 0.958f, 0.787f, 0.672f, 0.559f, 0.449f, 0.317f, 0.267f, 0.222f, 0.141f, 0.096f, 0.09f};   // CC 44, 48 … 92
        static const float kPulse[13] = {0.0f, 0.436f, 0.574f, 0.945f, 1.103f, 1.274f, 1.419f, 1.580f, 1.645f, 1.686f, 1.750f, 1.760f, 1.76f};
        const float c = w * 127.0f;
        const float saw = blepSaw(ph, dt);
        if (c <= 44.0f) {
            const float q = ph - 0.25f + (ph < 0.25f ? 1.0f : 0.0f);   // el pico del triángulo cae a 3/4 de la rampa, como en el real
            const float tri = 1.0f - 4.0f * std::fabs(q - 0.5f) , tr = 0.463f * (tri + 0.9f * fsin(q - 0.25f));
            const float t = tab(kTri, c); return tr * t + saw * (1.0f - t);
        }
        if (c < 89.5f) {
            const float k = c - 44.0f, pw = 0.5f * k / 45.5f, r = tab(kRamp, k), u = tab(kPulse, k);
            const float tt = c < 48.0f ? tab(kTri, c) : 0.0f;
            const float pul = 0.5f * (1.0f - blepPulse(ph, dt, 1.0f - pw)) - pw;   // 1 en el último tramo del ciclo, sin continua
            float o = r * saw + u * pul;
            if (tt > 0.0f) { const float q = ph - 0.25f + (ph < 0.25f ? 1.0f : 0.0f); o = o * (1.0f - tt) + tt * 0.463f * ((1.0f - 4.0f * std::fabs(q - 0.5f)) + 0.9f * fsin(q - 0.25f)); }
            return o;
        }
        const float pw = std::max(0.09f, 0.5f - (c - 89.5f) * 0.01093f), g = 0.88f * (0.72f + 0.56f * pw);
        const float rr = c < 96.0f ? 0.09f * (96.0f - c) / 6.5f : 0.0f;
        return g * (-blepPulse(ph, dt, 1.0f - pw) - (2.0f * pw - 1.0f)) + rr * saw;
    }
    void push(int note) { remove(note); if (held_ < 16) stack_[held_++] = note; }
    void remove(int note) { int j = 0; for (int i = 0; i < held_; ++i) if (stack_[i] != note) stack_[j++] = stack_[i]; held_ = j; }
    float sr_ = 48000.0f, srOs_ = 96000.0f, ph1_ = 0, ph2_ = 0.37f, lfo_ = 0, shVal_ = 0, o2last_ = 0;
    uint32_t rng_ = 1; float semi_ = 36.0f, target_ = 36.0f, vel_ = 0.8f, n1K_ = -1e9f, n2K_ = -1e9f, f1K_ = 0, f2K_ = 0, octK_ = -1e9f, cutK_ = -1, resK_ = -1;
    float hpX_ = 0, hpY_ = 0, feS_ = 0, aeS_ = 0, envK_ = 0.03f; bool played_ = false; int stack_[16] = {}, held_ = 0;
    PhattyLadder lad_; DVLadder dvl_; bool dvK_ = false; Decim2 dec_; Env fenv_, aenv_; Noise noise_; Smoother sCut_, sRes_, sVol_, sOl_;
};

}  // namespace gb
