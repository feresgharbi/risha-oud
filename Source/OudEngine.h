// Risha Oud - physically modelled oud engine
// Framework-free C++17 so it can be tested offline and wrapped by JUCE.
//
// Model per note:
//   * a double course (two strings, slightly detuned, plucked a few ms apart)
//   * each string is a digital waveguide (Karplus-Strong family) with
//     cubic-Lagrange fractional delay and a one-pole loss filter whose phase
//     delay is compensated so pitch stays accurate (needed for quarter tones)
//   * a risha (plectrum) excitation: contact pulse + noise, pluck-position comb,
//     velocity-dependent brightness, alternating down/up strokes
// Shared: bowl-body resonator bank, stereo spread, soft limiter.
// Tuning: maqam tables (cents per scale degree relative to a tonic) + 12 fine offsets.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <vector>

namespace risha
{
constexpr float kTwoPi = 6.28318530717958647f;

//==============================================================================
struct Maqam
{
    const char* name;
    const char* suggestedTonic; // traditional tonic, shown in the UI / README
    float cents[12];            // offset for each semitone above the tonic
};

// Offsets are in cents relative to 12-TET, indexed by semitone distance from the tonic.
// -50 = "half-flat" (the neutral notes of Arabic music).
inline const std::array<Maqam, 8>& maqamTable()
{
    static const std::array<Maqam, 8> table {{
        { "12-TET (no quarter tones)", "any", { 0,0,0,0,0,0,0,0,0,0,0,0 } },
        { "Rast",    "C",  { 0,0,0,0,-50,0,0,0,0,0,0,-50 } },   // C D E½ F G A B½
        { "Bayati",  "D",  { 0,0,-50,0,0,0,0,0,0,0,0,0 } },     // D E½ F G A Bb C
        { "Saba",    "D",  { 0,0,-50,0,0,0,0,0,0,0,0,0 } },     // D E½ F Gb A Bb C
        { "Sikah",   "E½ (play E)",  { -50,0,0,0,0,0,0,-50,0,0,0,0 } }, // E½ F G A B½ C D
        { "Huzam",   "E½ (play E)",  { -50,0,0,0,0,0,0,0,0,0,0,0 } },   // E½ F G Ab B C D
        { "Iraq",    "B½ (play B)",  { -50,0,0,0,0,-50,0,0,0,0,0,0 } }, // B½ C D E½ F G A
        { "Hijaz (expressive)", "D", { 0,15,0,0,-15,0,0,0,0,0,0,0 } },  // narrowed augmented 2nd
    }};
    return table;
}

//==============================================================================
struct Scale
{
    const char* name;
    uint16_t mask; // bit n set = the note n semitones above the root is in the scale
};

constexpr uint16_t scaleMask (std::initializer_list<int> degrees)
{
    unsigned m = 0;
    for (int d : degrees) m |= 1u << d;
    return (uint16_t) m;
}

// Same names, order and notes as FL Studio's "Typing keyboard to piano" scales.
inline const std::array<Scale, 23>& scaleTable()
{
    static const std::array<Scale, 23> table {{
        { "Off (all notes)",         0xfff },
        { "Major",                   scaleMask ({ 0, 2, 4, 5, 7, 9, 11 }) },
        { "Major Bebop",             scaleMask ({ 0, 2, 4, 5, 7, 8, 9, 11 }) },
        { "Major Pentatonic",        scaleMask ({ 0, 2, 4, 7, 9 }) },
        { "Minor Harmonic",          scaleMask ({ 0, 2, 3, 5, 7, 8, 11 }) },
        { "Minor Hungarian",         scaleMask ({ 0, 2, 3, 6, 7, 8, 11 }) },
        { "Minor Melodic",           scaleMask ({ 0, 2, 3, 5, 7, 9, 11 }) },
        { "Minor Natural (Aeolian)", scaleMask ({ 0, 2, 3, 5, 7, 8, 10 }) },
        { "Minor Neopolitan",        scaleMask ({ 0, 1, 3, 5, 7, 8, 11 }) },
        { "Minor Pentatonic",        scaleMask ({ 0, 3, 5, 7, 10 }) },
        { "Other Arabic",            scaleMask ({ 0, 1, 4, 5, 7, 8, 11 }) },
        { "Other Blues",             scaleMask ({ 0, 3, 5, 6, 7, 10 }) },
        { "Other Diminished",        scaleMask ({ 0, 2, 3, 5, 6, 8, 9, 11 }) },
        { "Other Dominant Bebop",    scaleMask ({ 0, 2, 4, 5, 7, 9, 10, 11 }) },
        { "Other Dorian",            scaleMask ({ 0, 2, 3, 5, 7, 9, 10 }) },
        { "Other Enigmatic",         scaleMask ({ 0, 1, 4, 6, 8, 10, 11 }) },
        { "Other Japanese Insen",    scaleMask ({ 0, 1, 5, 7, 10 }) },
        { "Other Locrian",           scaleMask ({ 0, 1, 3, 5, 6, 8, 10 }) },
        { "Other Lydian",            scaleMask ({ 0, 2, 4, 6, 7, 9, 11 }) },
        { "Other Mixolydian",        scaleMask ({ 0, 2, 4, 5, 7, 9, 10 }) },
        { "Other Neopolitan",        scaleMask ({ 0, 1, 3, 5, 7, 9, 11 }) },
        { "Other Phrygian",          scaleMask ({ 0, 1, 3, 5, 7, 8, 10 }) },
        { "Other Whole Tone",        scaleMask ({ 0, 2, 4, 6, 8, 10 }) },
    }};
    return table;
}

//==============================================================================
struct Params
{
    int   scale        = 0;     // index into scaleTable(), built on the tonic
    bool  snap         = true;  // move keys outside the scale to the nearest scale note
    int   maqam        = 1;     // index into maqamTable()
    int   tonic        = 0;     // 0 = C ... 11 = B
    float fineCents[12] {};     // extra per pitch class (C..B), -100..+100
    float brightness   = 0.55f; // 0..1
    float pluckPos     = 0.16f; // 0.05..0.5 (fraction of string length from bridge)
    float sustainSec   = 3.0f;  // T60 for an A2 string
    float releaseSec   = 0.35f; // T60 after key release (string muted by hand)
    float body         = 0.6f;  // 0..1 bowl resonance amount
    float detuneCents  = 4.0f;  // course detune
    float strumMs      = 6.0f;  // delay between the two strings of a course
    float tremoloHz    = 0.0f;  // 0 = off, otherwise repeated risha strokes while held
    float glideMs      = 0.0f;  // fretless slide time between legato notes
    float vibratoCents = 25.0f; // max vibrato depth (mod wheel)
    float bendRange    = 2.0f;  // semitones
    float velSens      = 0.7f;  // 0..1
    float width        = 0.6f;  // 0..1 stereo spread
    float gainDb       = 0.0f;
};

//==============================================================================
struct Rng
{
    uint32_t s = 0x12345678u;
    float next() { s = s * 1664525u + 1013904223u; return (float) (s >> 8) * (1.0f / 16777216.0f); } // 0..1
    float bip() { return next() * 2.0f - 1.0f; }
};

struct Biquad
{
    float b0 = 0, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void bandpass (float sr, float f, float q)
    {
        const float w = kTwoPi * f / sr, al = std::sin (w) / (2.0f * q), a0 = 1.0f + al;
        b0 = al / a0; b1 = 0; b2 = -al / a0; a1 = -2.0f * std::cos (w) / a0; a2 = (1.0f - al) / a0;
    }
    float process (float x)
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
    void reset() { z1 = z2 = 0; }
};

//==============================================================================
class WaveguideString
{
public:
    static constexpr int kSize = 16384, kMask = kSize - 1;

    void reset()
    {
        std::fill (buf.begin(), buf.end(), 0.0f);
        lp = 0; w = 0;
    }

    // Recompute loop parameters for frequency f (Hz).
    void tune (float sr, float f, float damping, float t60, bool released = false)
    {
        f = std::clamp (f, 20.0f, sr * 0.2f);
        const float om = kTwoPi * f / sr;
        a = damping;
        // phase delay & magnitude of the one-pole loss filter at the fundamental
        const float re = 1.0f - a * std::cos (om), im = a * std::sin (om);
        const float filterDelay = std::atan2 (im, re) / om;
        const float mag = (1.0f - a) / std::sqrt (re * re + im * im);
        delay = std::clamp (sr / f - filterDelay, 3.0f, (float) kSize - 4.0f);
        const float periodGain = std::pow (10.0f, -3.0f / (f * std::max (t60, 0.01f)));
        // The compensation by 1/mag leaves DC almost undamped, so a released string would keep an
        // inaudible offset circulating and never free its voice: skip it once the key is up.
        g = released ? periodGain : std::min (periodGain / mag, 0.99995f);
    }

    float tick (float in)
    {
        const float rp = (float) w - delay;
        const float fl = std::floor (rp);
        const int   i  = (int) fl;
        const float fr = rp - fl;
        const float x0 = buf[(i - 1) & kMask], x1 = buf[i & kMask], x2 = buf[(i + 1) & kMask], x3 = buf[(i + 2) & kMask];
        // cubic Lagrange interpolation
        const float c0 = -fr * (fr - 1.0f) * (fr - 2.0f) / 6.0f;
        const float c1 = (fr + 1.0f) * (fr - 1.0f) * (fr - 2.0f) * 0.5f;
        const float c2 = -(fr + 1.0f) * fr * (fr - 2.0f) * 0.5f;
        const float c3 = (fr + 1.0f) * fr * (fr - 1.0f) / 6.0f;
        const float s = c0 * x0 + c1 * x1 + c2 * x2 + c3 * x3;
        lp = (1.0f - a) * s + a * lp;
        const float out = g * lp;
        buf[(size_t) w] = out + in;
        w = (w + 1) & kMask;
        return out;
    }

private:
    std::vector<float> buf = std::vector<float> (kSize, 0.0f);
    int w = 0;
    float lp = 0, a = 0.3f, g = 0.99f, delay = 100.0f;
};

//==============================================================================
class Voice
{
public:
    static constexpr int kExcSize = 8192;

    int note = -1;
    bool held = false, sustained = false, active = false;
    uint64_t age = 0;
    float pitch = 60.0f, targetPitch = 60.0f; // in semitones, tuning included

    void reset()
    {
        for (auto& s : str) s.reset();
        for (auto& e : excLen) e = 0;
        level = 0; active = false; note = -1; held = sustained = false;
    }

    void pluck (float vel, const Params& p, float sr, Rng& rng, bool upStroke)
    {
        const float f = 440.0f * std::pow (2.0f, (pitch - 69.0f) / 12.0f);
        const float period = sr / f;
        const float amp = ((1.0f - p.velSens) + p.velSens * vel) * (upStroke ? -0.8f : 1.0f);
        const int spread = (int) (p.strumMs * 0.001f * sr * (0.6f + 0.8f * rng.next()));
        // down strokes reach string 0 first, up strokes string 1 first
        makeExcitation (0, vel, amp, p, period, sr, rng, upStroke, upStroke ? spread : 0);
        makeExcitation (1, vel, amp * 0.85f, p, period, sr, rng, upStroke, upStroke ? 0 : spread);
        level = std::max (level, 0.01f);
    }

    void start (int n, float startPitch, float tgt, float vel, const Params& p, float sr, Rng& rng, uint64_t a)
    {
        note = n; held = true; sustained = false; active = true; age = a;
        pitch = startPitch; targetPitch = tgt;
        tremStroke = false;
        lastVel = vel;
        tremCounter = p.tremoloHz > 0.01f ? sr / p.tremoloHz : 0.0f;
        pluck (vel, p, sr, rng, false);
    }

    // control-rate update; bend & vibrato in semitones
    void control (const Params& p, float sr, int ctrlN, float bendSemis, float vibSemis, float glideCoef, Rng& rng)
    {
        pitch += (targetPitch - pitch) * glideCoef;
        const float pp = pitch + bendSemis + vibSemis;
        const float f0 = 440.0f * std::pow (2.0f, (pp - 69.0f) / 12.0f);

        // loss filter: brighter for higher notes, darker with low "brightness"
        const float dk = 1.0f - p.brightness;
        float damp = (0.006f + 0.36f * dk * dk) * std::pow (std::min (1.0f, 196.0f / f0), 0.6f);
        damp = std::clamp (damp, 0.001f, 0.6f);
        float t60 = std::clamp (p.sustainSec * std::pow (110.0f / f0, 0.45f), 0.15f, p.sustainSec * 1.6f);
        const bool released = ! held && ! sustained;
        if (released)
            t60 = std::min (t60, std::max (0.03f, p.releaseSec));

        const float det = std::pow (2.0f, p.detuneCents / 1200.0f);
        str[0].tune (sr, f0, damp, t60, released);
        str[1].tune (sr, f0 * det, damp * 1.05f, t60 * 0.92f, released);

        // tremolo (rish) : repeated alternating strokes while held
        if (held && p.tremoloHz > 0.01f)
        {
            tremCounter -= (float) ctrlN;
            if (tremCounter <= 0.0f)
            {
                tremStroke = ! tremStroke;
                const float v = std::clamp (lastVel * (0.72f + 0.1f * rng.bip()), 0.05f, 1.0f);
                pluck (v, p, sr, rng, tremStroke);
                tremCounter += sr / p.tremoloHz * (1.0f + 0.04f * rng.bip());
            }
        }

        // free the voice when silent and released
        if (! held && ! sustained && level < 2.0e-5f)
            active = false;
        level *= 0.97f;
    }

    inline void tick (float& a, float& b)
    {
        float in0 = 0, in1 = 0;
        if (excPos[0] < excLen[0]) in0 = exc[0][(size_t) excPos[0]++];
        if (excPos[1] < excLen[1]) in1 = exc[1][(size_t) excPos[1]++];
        a = str[0].tick (in0);
        b = str[1].tick (in1);
        const float m = std::abs (a) + std::abs (b);
        if (m > level) level = m;
    }

private:
    void makeExcitation (int si, float vel, float amp, const Params& p, float period, float sr, Rng& rng, bool up, int startDelay)
    {
        auto& e = exc[(size_t) si];
        float bright = std::clamp (p.brightness * (0.55f + 0.45f * vel) * (up ? 0.85f : 1.0f) + 0.1f, 0.0f, 1.0f);
        const float contactMs = 0.08f + 0.75f * (1.0f - bright);
        const int pulseLen = std::max (2, (int) (contactMs * 0.001f * sr));
        const int M = std::max (1, (int) std::lround (p.pluckPos * period));
        const int len = std::min (kExcSize - 1, startDelay + pulseLen + M + 1);

        // contact pulse with a little plectrum noise
        std::fill (raw.begin(), raw.end(), 0.0f);
        for (int n = 0; n < pulseLen && startDelay + n < kExcSize; ++n)
        {
            const float win = 0.5f - 0.5f * std::cos (kTwoPi * (float) n / (float) pulseLen);
            raw[(size_t) (startDelay + n)] = win * (1.0f + 0.35f * rng.bip());
        }
        // pluck-position comb + brightness lowpass
        const float lpA = std::clamp (0.62f - 0.6f * bright, 0.0f, 0.9f);
        float lp = 0;
        const float norm = amp * 0.6f / std::sqrt ((float) pulseLen * 0.02f + 1.0f);
        for (int n = 0; n < len; ++n)
        {
            const float x = raw[(size_t) n] - (n >= M ? raw[(size_t) (n - M)] : 0.0f);
            lp = (1.0f - lpA) * x + lpA * lp;
            e[(size_t) n] = lp * norm;
        }
        excLen[si] = len;
        excPos[si] = 0;
    }

    WaveguideString str[2];
    std::array<std::vector<float>, 2> exc { std::vector<float> (kExcSize, 0.0f), std::vector<float> (kExcSize, 0.0f) };
    std::vector<float> raw = std::vector<float> (kExcSize, 0.0f);
    int excPos[2] {}, excLen[2] {};
    float level = 0, tremCounter = 0, lastVel = 0.8f;
    bool tremStroke = false;
};

//==============================================================================
class OudEngine
{
public:
    static constexpr int kVoices = 16, kCtrl = 16;

    void prepare (double sampleRate)
    {
        sr = (float) sampleRate;
        for (auto& v : voices) v.reset();
        static const float bf[7] = { 98, 205, 290, 420, 640, 1080, 2500 };
        static const float bq[7] = { 7, 10, 11, 10, 8, 5, 2.5f };
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < 7; ++i)
            {
                // tiny L/R difference so the bowl sounds wide
                body[(size_t) ch][(size_t) i].bandpass (sr, bf[i] * (ch == 0 ? 1.0f : 1.012f), bq[i]);
                body[(size_t) ch][(size_t) i].reset();
            }
        dcX[0] = dcX[1] = dcY[0] = dcY[1] = 0;
        bend = bendTarget = 0; vibPhase = 0; ctrlCountdown = 0;
        roomBuf.assign (8192, 0.0f); roomW = 0;
        keyMap.fill (-1);
    }

    void setParams (const Params& np) { p = np; }
    const Params& params() const { return p; }

    // Tuned pitch (in fractional MIDI semitones) for a key
    float tunedPitch (int midiNote) const { return (float) midiNote + centsOffset (p, midiNote) / 100.0f; }

    // Deviation from 12-TET in cents for a key under the given tuning settings
    static float centsOffset (const Params& prm, int midiNote)
    {
        const auto& m = maqamTable()[(size_t) std::clamp (prm.maqam, 0, (int) maqamTable().size() - 1)];
        const int deg = ((midiNote - prm.tonic) % 12 + 12) % 12;
        return m.cents[deg] + prm.fineCents[((midiNote % 12) + 12) % 12];
    }

    static bool inScale (const Params& prm, int midiNote)
    {
        const auto& s = scaleTable()[(size_t) std::clamp (prm.scale, 0, (int) scaleTable().size() - 1)];
        return ((s.mask >> (((midiNote - prm.tonic) % 12 + 12) % 12)) & 1) != 0;
    }

    // The note a key plays: the nearest scale note when snap is on (the lower one on a tie)
    static int snapNote (const Params& prm, int midiNote)
    {
        if (! prm.snap) return midiNote;
        for (int d = 0; d < 12; ++d)
        {
            if (midiNote - d >= 0   && inScale (prm, midiNote - d)) return midiNote - d;
            if (midiNote + d <= 127 && inScale (prm, midiNote + d)) return midiNote + d;
        }
        return midiNote;
    }

    // Keys remember the note they started, so changing the scale while holding a key
    // cannot leave a note hanging.
    void noteOn (int key, float vel)
    {
        if (key < 0 || key > 127) return;
        if (vel <= 0.0f) { noteOff (key); return; }
        const int n = snapNote (p, key);
        if (keyMap[(size_t) key] != n) noteOff (key);
        keyMap[(size_t) key] = n;
        startNote (n, vel);
    }

    void noteOff (int key)
    {
        if (key < 0 || key > 127) return;
        const int n = keyMap[(size_t) key];
        keyMap[(size_t) key] = -1;
        if (n < 0) return;
        for (int other : keyMap) if (other == n) return; // another key still holds this note
        stopNote (n);
    }

    void pitchWheel (int value14) { bendTarget = ((float) value14 - 8192.0f) / 8192.0f; }

    void controller (int cc, int val)
    {
        if (cc == 1) modWheel = (float) val / 127.0f;
        else if (cc == 64)
        {
            sustainPedal = val >= 64;
            if (! sustainPedal) for (auto& v : voices) v.sustained = false;
        }
        else if (cc == 123 || cc == 120) allNotesOff (cc == 120);
    }

    void allNotesOff (bool hard)
    {
        for (auto& v : voices)
        {
            v.held = v.sustained = false;
            if (hard) v.reset();
        }
        lastHeldNote = -1;
        keyMap.fill (-1);
    }

    // Renders n samples, overwriting L and R
    void render (float* L, float* R, int n)
    {
        const float outGain = std::pow (10.0f, p.gainDb / 20.0f) * 1.2f;
        const float wdt = std::clamp (p.width, 0.0f, 1.0f) * 0.45f;
        const float bodyAmt = std::clamp (p.body, 0.0f, 1.0f);
        const float dryAmt = 1.0f - 0.45f * bodyAmt;
        const float bodyGain = 2.2f * bodyAmt;
        const int roomTapL = (int) (0.011f * sr), roomTapR = (int) (0.017f * sr);

        for (int i = 0; i < n; ++i)
        {
            if (ctrlCountdown <= 0)
            {
                ctrlCountdown = kCtrl;
                bend += (bendTarget - bend) * 0.25f;
                vibPhase += kTwoPi * 5.4f * (float) kCtrl / sr;
                if (vibPhase > kTwoPi) vibPhase -= kTwoPi;
                const float vib = std::sin (vibPhase) * modWheel * p.vibratoCents / 100.0f;
                const float glideCoef = p.glideMs > 0.5f
                    ? 1.0f - std::exp (-(float) kCtrl / (p.glideMs * 0.001f * sr * 0.35f))
                    : 1.0f;
                for (auto& v : voices)
                    if (v.active) v.control (p, sr, kCtrl, bend * p.bendRange, vib, glideCoef, rng);
            }
            --ctrlCountdown;

            float l = 0, r = 0;
            for (auto& v : voices)
            {
                if (! v.active) continue;
                float a, b;
                v.tick (a, b);
                l += a * (0.5f + wdt) + b * (0.5f - wdt);
                r += a * (0.5f - wdt) + b * (0.5f + wdt);
            }

            // bowl body resonances
            float bl = 0, br = 0;
            for (int k = 0; k < 7; ++k)
            {
                bl += body[0][(size_t) k].process (l);
                br += body[1][(size_t) k].process (r);
            }
            l = l * dryAmt + bl * bodyGain;
            r = r * dryAmt + br * bodyGain;

            // very small "room" (two short reflections, crossed) for air
            roomBuf[(size_t) roomW] = 0.5f * (l + r);
            const float refL = roomBuf[(size_t) ((roomW - roomTapL) & 8191)];
            const float refR = roomBuf[(size_t) ((roomW - roomTapR) & 8191)];
            roomW = (roomW + 1) & 8191;
            l += 0.12f * refR * (0.4f + wdt);
            r += 0.12f * refL * (0.4f + wdt);

            // DC block + soft limiter
            float out[2] = { l * outGain, r * outGain };
            for (int ch = 0; ch < 2; ++ch)
            {
                const float y = out[ch] - dcX[ch] + 0.9995f * dcY[ch];
                dcX[ch] = out[ch]; dcY[ch] = y;
                out[ch] = std::tanh (y);
            }
            L[i] = out[0];
            R[i] = out[1];
        }
    }

    int activeVoices() const
    {
        int c = 0;
        for (auto& v : voices) c += v.active ? 1 : 0;
        return c;
    }

private:
    void startNote (int n, float vel)
    {
        const float tgt = tunedPitch (n);
        float startPitch = tgt;
        if (p.glideMs > 0.5f && lastHeldNote >= 0)
            startPitch = lastPitch;

        Voice* v = nullptr;
        for (auto& vv : voices) if (vv.active && vv.note == n) { v = &vv; break; } // re-pluck same course
        if (v != nullptr)
        {
            v->held = true; v->sustained = false; v->targetPitch = tgt;
            v->start (n, v->pitch, tgt, vel, p, sr, rng, ++ageCounter);
        }
        else
        {
            v = findFreeVoice();
            v->reset();
            v->start (n, startPitch, tgt, vel, p, sr, rng, ++ageCounter);
        }
        v->control (p, sr, 0, bend * p.bendRange, 0.0f, 0.0f, rng); // tune strings immediately
        lastHeldNote = n; lastPitch = tgt;
    }

    void stopNote (int n)
    {
        for (auto& v : voices)
            if (v.active && v.note == n && v.held)
            {
                v.held = false;
                v.sustained = sustainPedal;
            }
        if (n == lastHeldNote)
        {
            lastHeldNote = -1;
            for (auto& v : voices) if (v.active && v.held) { lastHeldNote = v.note; break; }
        }
    }

    Voice* findFreeVoice()
    {
        for (auto& v : voices) if (! v.active) return &v;
        Voice* best = nullptr;
        for (auto& v : voices) // oldest released voice first
            if (! v.held && (best == nullptr || v.age < best->age)) best = &v;
        if (best) return best;
        best = &voices[0];
        for (auto& v : voices) if (v.age < best->age) best = &v;
        return best;
    }

    Params p;
    float sr = 44100.0f;
    std::array<Voice, kVoices> voices;
    std::array<std::array<Biquad, 7>, 2> body;
    std::vector<float> roomBuf = std::vector<float> (8192, 0.0f);
    int roomW = 0;
    Rng rng;
    float dcX[2] {}, dcY[2] {};
    float bend = 0, bendTarget = 0, modWheel = 0, vibPhase = 0;
    bool sustainPedal = false;
    int ctrlCountdown = 0, lastHeldNote = -1;
    std::array<int, 128> keyMap = [] { std::array<int, 128> m {}; m.fill (-1); return m; }(); // key -> sounding note
    float lastPitch = 60.0f;
    uint64_t ageCounter = 0;
};

} // namespace risha
