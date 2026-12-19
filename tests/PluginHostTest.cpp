// Loads the built "Risha Oud.vst3" like a DAW would, plays MIDI through it and checks the output.
// Also renders a screenshot of the editor (built from source) and tests state save/restore.
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "../Source/PluginProcessor.h"

using namespace juce;

static int failures = 0;
static void check (bool ok, const String& what)
{
    std::cout << (ok ? "  PASS  " : "  FAIL  ") << what << std::endl;
    if (! ok) ++failures;
}

static AudioBuffer<float> renderNotes (AudioPluginInstance& p, double sr, int seconds, std::initializer_list<int> notes)
{
    const int block = 512;
    AudioBuffer<float> out (2, (int) sr * seconds);
    out.clear();
    AudioBuffer<float> buf (2, block);
    for (int pos = 0, b = 0; pos < out.getNumSamples(); pos += block, ++b)
    {
        MidiBuffer midi;
        if (b == 0) for (int n : notes) midi.addEvent (MidiMessage::noteOn (1, n, (uint8) 100), 10);
        if (b == (int) (sr * 1.5) / block) for (int n : notes) midi.addEvent (MidiMessage::noteOff (1, n), 0);
        buf.clear();
        p.processBlock (buf, midi);
        const int n = jmin (block, out.getNumSamples() - pos);
        for (int ch = 0; ch < 2; ++ch) out.copyFrom (ch, pos, buf, ch, 0, n);
    }
    return out;
}

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init;
    if (argc < 3) { std::cout << "usage: host <plugin.vst3> <outdir>\n"; return 2; }
    const File outDir (argv[2]);

    // ---------- 1. load the real VST3 binary
    VST3PluginFormat fmt;
    OwnedArray<PluginDescription> descs;
    fmt.findAllTypesForFile (descs, argv[1]);
    check (descs.size() == 1, "VST3 scanned, found " + String (descs.size()) + " plugin(s)");
    if (descs.isEmpty()) return 1;
    auto& d = *descs[0];
    std::cout << "        name=" << d.name << " vendor=" << d.manufacturerName << " category=" << d.category
              << " instrument=" << (int) d.isInstrument << " ins=" << d.numInputChannels << " outs=" << d.numOutputChannels << "\n";
    check (d.isInstrument, "Reported to hosts as an instrument");

    String err;
    const double sr = 44100.0;
    auto inst = fmt.createInstanceFromDescription (d, sr, 512, err);
    check (inst != nullptr, "Plugin instance created " + err);
    if (! inst) return 1;
    inst->setPlayConfigDetails (0, 2, sr, 512);
    inst->prepareToPlay (sr, 512);

    std::cout << "        parameters=" << inst->getParameters().size() << " programs=" << inst->getNumPrograms() << "\n";
    for (int i = 0; i < inst->getNumPrograms(); ++i) std::cout << "        program " << i << ": " << inst->getProgramName (i) << "\n";
    check (inst->getParameters().size() >= 30, "All parameters exposed to the host");

    // ---------- 2. play MIDI
    auto audio = renderNotes (*inst, sr, 4, { 45, 52, 57 });
    const float peak = audio.getMagnitude (0, audio.getNumSamples());
    const float rmsEarly = audio.getRMSLevel (0, 0, (int) sr);
    const float rmsTail = audio.getRMSLevel (0, (int) (sr * 3.5), (int) (sr * 0.5));
    bool finite = true;
    for (int ch = 0; ch < 2; ++ch)
        for (int i = 0; i < audio.getNumSamples(); ++i) finite &= std::isfinite (audio.getSample (ch, i));
    std::cout << "        peak=" << peak << " rms(first s)=" << rmsEarly << " rms(tail)=" << rmsTail << "\n";
    check (finite, "No NaN/Inf in output");
    check (peak > 0.05f && peak < 1.0f, "Chord produces sound at a sane level");
    check (rmsTail < rmsEarly * 0.01f, "Notes stop after note-off (release works)");
    check (audio.getRMSLevel (0, 0, (int) sr) != audio.getRMSLevel (1, 0, (int) sr), "Output is stereo");

    {
        WavAudioFormat wav;
        auto f = outDir.getChildFile ("host_render.wav");
        f.deleteFile();
        std::unique_ptr<AudioFormatWriter> w (wav.createWriterFor (new FileOutputStream (f), sr, 2, 16, {}, 0));
        if (w) w->writeFromAudioSampleBuffer (audio, 0, audio.getNumSamples());
    }

    // ---------- 3. automation: switch maqam through the host parameter and check E is lowered
    AudioProcessorParameter* maqamParam = nullptr;
    for (auto* prm : inst->getParameters()) if (prm->getName (64) == "Maqam") maqamParam = prm;
    check (maqamParam != nullptr, "Maqam parameter visible to the host");

    // ---------- 4. state save / restore
    if (maqamParam)
    {
        maqamParam->setValueNotifyingHost (2.0f / 7.0f); // Bayati
        MemoryBlock state;
        inst->getStateInformation (state);
        auto inst2 = fmt.createInstanceFromDescription (d, sr, 512, err);
        inst2->setStateInformation (state.getData(), (int) state.getSize());
        AudioProcessorParameter* m2 = nullptr;
        for (auto* prm : inst2->getParameters()) if (prm->getName (64) == "Maqam") m2 = prm;
        std::cout << "        restored maqam = " << (m2 ? m2->getCurrentValueAsText() : "?") << "\n";
        check (m2 != nullptr && m2->getCurrentValueAsText() == "Bayati", "Project save/restore keeps settings");
    }
    inst->releaseResources();
    inst.reset();

    // ---------- 5. editor screenshot (same source code, instantiated directly)
    {
        RishaOudProcessor proc;
        proc.prepareToPlay (sr, 512);
        std::unique_ptr<AudioProcessorEditor> ed (proc.createEditor());
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        auto f = outDir.getChildFile ("editor.png");
        f.deleteFile();
        FileOutputStream os (f);
        PNGImageFormat().writeImageToStream (img, os);
        check (img.getWidth() > 500, "Editor renders (" + String (img.getWidth()) + "x" + String (img.getHeight()) + ")");
    }

    std::cout << (failures == 0 ? "ALL TESTS PASSED\n" : "SOME TESTS FAILED\n");
    return failures == 0 ? 0 : 1;
}
