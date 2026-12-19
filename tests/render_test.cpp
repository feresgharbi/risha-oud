// Offline test harness for the Risha Oud engine.
//   pitch  <note> <maqam> <tonic> <out.raw>  : render a single note (course detune off) for pitch analysis
//   demo   <out.wav>                          : render a short musical demo
//   bench                                     : CPU benchmark
//   scale                                     : check scale snapping and that no note hangs
#include "../Source/OudEngine.h"
#include <chrono>
#include <cstdio>
#include <cstring>
#include <string>

using namespace risha;

static void writeWav (const char* path, const std::vector<float>& L, const std::vector<float>& R, int sr)
{
    FILE* f = std::fopen (path, "wb");
    const uint32_t n = (uint32_t) L.size(), dataBytes = n * 4;
    auto u32 = [&] (uint32_t v) { std::fwrite (&v, 4, 1, f); };
    auto u16 = [&] (uint16_t v) { std::fwrite (&v, 2, 1, f); };
    std::fwrite ("RIFF", 1, 4, f); u32 (36 + dataBytes); std::fwrite ("WAVEfmt ", 1, 8, f);
    u32 (16); u16 (1); u16 (2); u32 ((uint32_t) sr); u32 ((uint32_t) sr * 4); u16 (4); u16 (16);
    std::fwrite ("data", 1, 4, f); u32 (dataBytes);
    for (uint32_t i = 0; i < n; ++i)
    {
        int16_t a = (int16_t) std::lround (std::clamp (L[i], -1.0f, 1.0f) * 32767.0f);
        int16_t b = (int16_t) std::lround (std::clamp (R[i], -1.0f, 1.0f) * 32767.0f);
        std::fwrite (&a, 2, 1, f); std::fwrite (&b, 2, 1, f);
    }
    std::fclose (f);
}

struct Ev { double t; int type; int a; float b; }; // type 0 on,1 off,2 bend(a=value14),3 cc(a=cc,b=val), 4 params

int main (int argc, char** argv)
{
    const int sr = 48000;
    std::string mode = argc > 1 ? argv[1] : "demo";

    if (mode == "pitch")
    {
        const int note = std::atoi (argv[2]);
        OudEngine e; e.prepare (sr);
        Params p; p.maqam = std::atoi (argv[3]); p.tonic = std::atoi (argv[4]);
        p.detuneCents = 0; p.body = 0; p.width = 0; p.sustainSec = 4;
        e.setParams (p);
        std::vector<float> L (sr * 2), R (sr * 2);
        e.noteOn (note, 0.8f);
        e.render (L.data(), R.data(), (int) L.size());
        FILE* f = std::fopen (argv[5], "wb");
        std::fwrite (L.data(), 4, L.size(), f);
        std::fclose (f);
        std::printf ("%.4f\n", e.tunedPitch (note));
        return 0;
    }

    if (mode == "bench")
    {
        OudEngine e; e.prepare (sr);
        Params p; p.tremoloHz = 12; e.setParams (p);
        for (int n = 0; n < 16; ++n) e.noteOn (40 + n * 2, 0.8f);
        std::vector<float> L (512), R (512);
        auto t0 = std::chrono::steady_clock::now();
        const int blocks = sr * 10 / 512;
        for (int b = 0; b < blocks; ++b) e.render (L.data(), R.data(), 512);
        const double secs = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
        std::printf ("16 voices + tremolo: %.2f%% of one core (10 s audio in %.3f s)\n", secs / 10.0 * 100.0, secs);
        return 0;
    }

    if (mode == "scale")
    {
        int fails = 0;
        auto check = [&] (bool ok, const char* what) { std::printf ("  %s  %s\n", ok ? "PASS" : "FAIL", what); if (! ok) ++fails; };
        Params p; p.maqam = 0; p.tonic = 1; p.scale = 7; // C# Minor Natural
        const int want[12] = { -1, 1, 1, 3, 4, 4, 6, 6, 8, 9, 9, 11 };
        bool ok = true;
        for (int n = 1; n < 121; ++n) ok &= OudEngine::snapNote (p, n) == (n / 12) * 12 + want[n % 12];
        check (ok, "C# Minor Natural snaps to C# D# E F# G# A B");
        ok = true;
        for (int s = 0; s < (int) scaleTable().size(); ++s)
            for (int t = 0; t < 12; ++t)
                for (int n = 0; n < 128; ++n)
                {
                    p.scale = s; p.tonic = t;
                    const int o = OudEngine::snapNote (p, n);
                    ok &= OudEngine::inScale (p, o) && o >= 0 && o < 128 && (! OudEngine::inScale (p, n) || o == n);
                }
        check (ok, "every scale and root: result is in the scale, scale notes unchanged");
        p.scale = 7; p.snap = false; check (OudEngine::snapNote (p, 60) == 60, "snap off leaves keys alone"); p.snap = true;

        OudEngine e; e.prepare (sr); p.tonic = 0; p.scale = 1; e.setParams (p);
        std::vector<float> L (sr / 2), R (sr / 2);
        auto run = [&] (int halves) { for (int i = 0; i < halves; ++i) e.render (L.data(), R.data(), (int) L.size()); };
        e.noteOn (60, 0.8f); e.noteOn (61, 0.8f); // both play C
        check (e.activeVoices() == 1, "two keys on the same scale note share one voice");
        e.noteOff (61); run (4); check (e.activeVoices() == 1, "note rings while the other key is held");
        e.noteOff (60); run (4); check (e.activeVoices() == 0, "note stops when both keys are up");
        e.noteOn (61, 0.8f); p.scale = 0; e.setParams (p); e.noteOff (61); run (4);
        check (e.activeVoices() == 0, "changing scale while holding a key leaves no hanging note");
        return fails;
    }

    // ---- demo: a short taqsim-like phrase in Rast, then Bayati with tremolo and slides
    std::vector<Ev> ev;
    double t = 0.3;
    auto note = [&] (int n, double dur, float vel, double gap = 0.0) {
        ev.push_back ({ t, 0, n, vel });
        ev.push_back ({ t + dur * 0.95, 1, n, 0 });
        t += dur + gap;
    };
    // Rast on C (C D E½ F G A B½ C)
    int rast[] = { 48, 50, 52, 53, 55, 57, 59, 60 };
    for (int i = 0; i < 8; ++i) note (rast[i], 0.28, 0.75f + 0.05f * (i % 2));
    note (60, 0.6, 0.9f);
    int desc[] = { 59, 57, 55, 53, 52, 50, 48 };
    for (int i = 0; i < 7; ++i) note (desc[i], i == 6 ? 1.4 : 0.22, 0.7f);
    // bass + melody ornament
    ev.push_back ({ t, 0, 36, 0.9f }); ev.push_back ({ t + 2.4, 1, 36, 0 });
    int orn[] = { 55, 57, 55, 53, 52, 53, 55 };
    for (int i = 0; i < 7; ++i) note (orn[i], 0.14, 0.65f);
    note (48, 1.6, 0.85f);

    double bayatiStart = t + 0.3; t = bayatiStart;
    ev.push_back ({ t - 0.05, 4, 2, 2 }); // switch to Bayati on D
    // Bayati on D: D E½ F G A Bb C D
    int bay[] = { 50, 52, 53, 55, 57 };
    for (int i = 0; i < 5; ++i) note (bay[i], 0.3, 0.75f);
    // tremolo held note on A, with mod-wheel vibrato
    ev.push_back ({ t - 0.01, 4, 3, 13 }); // tremolo on
    ev.push_back ({ t, 0, 57, 0.8f });
    ev.push_back ({ t + 0.6, 3, 1, 80 });
    ev.push_back ({ t + 1.6, 1, 57, 0 });
    ev.push_back ({ t + 1.6, 3, 1, 0 });
    t += 1.7;
    ev.push_back ({ t - 0.01, 4, 3, 0 }); // tremolo off
    // fretless slide: pitch bend from G up to A and back
    ev.push_back ({ t, 0, 55, 0.85f });
    for (int k = 0; k <= 20; ++k) ev.push_back ({ t + 0.25 + k * 0.01, 2, 8192 + (int) (8191 * k / 20.0), 0 });
    for (int k = 0; k <= 20; ++k) ev.push_back ({ t + 0.7 + k * 0.012, 2, 16383 - (int) (8191 * k / 20.0), 0 });
    ev.push_back ({ t + 1.2, 1, 55, 0 });
    t += 1.25;
    int fin[] = { 53, 52, 53, 52, 50 };
    for (int i = 0; i < 5; ++i) note (fin[i], i == 4 ? 2.5 : 0.25, 0.75f);
    ev.push_back ({ t - 2.75, 0, 38, 0.8f }); ev.push_back ({ t, 1, 38, 0 });

    std::sort (ev.begin(), ev.end(), [] (const Ev& a, const Ev& b) { return a.t < b.t; });
    const size_t total = (size_t) ((t + 3.0) * sr);
    std::vector<float> L (total), R (total);
    OudEngine e; e.prepare (sr);
    Params p; p.maqam = 1; p.tonic = 0; e.setParams (p);
    size_t pos = 0; size_t ei = 0; int maxVoices = 0;
    while (pos < total)
    {
        size_t next = total;
        if (ei < ev.size()) next = std::min (total, (size_t) (ev[ei].t * sr));
        if (next > pos) { e.render (L.data() + pos, R.data() + pos, (int) (next - pos)); pos = next; }
        while (ei < ev.size() && (size_t) (ev[ei].t * sr) <= pos)
        {
            auto& x = ev[ei++];
            if (x.type == 0) e.noteOn (x.a, x.b);
            else if (x.type == 1) e.noteOff (x.a);
            else if (x.type == 2) e.pitchWheel (x.a);
            else if (x.type == 3) e.controller (x.a, (int) x.b);
            else if (x.type == 4)
            {
                if (x.a == 2) { p.maqam = 2; p.tonic = 2; }
                if (x.a == 3) p.tremoloHz = x.b;
                e.setParams (p);
            }
            maxVoices = std::max (maxVoices, e.activeVoices());
        }
    }
    float peak = 0; double rms = 0; bool bad = false;
    for (size_t i = 0; i < total; ++i)
    {
        if (! std::isfinite (L[i]) || ! std::isfinite (R[i])) bad = true;
        peak = std::max (peak, std::max (std::abs (L[i]), std::abs (R[i])));
        rms += L[i] * L[i];
    }
    std::printf ("len %.1fs peak %.3f rms %.4f nan %d maxVoices %d tailVoices %d\n", total / (double) sr, peak,
                 std::sqrt (rms / total), (int) bad, maxVoices, e.activeVoices());
    writeWav (argc > 2 ? argv[2] : "demo.wav", L, R, sr);
    return 0;
}
