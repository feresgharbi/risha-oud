#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
struct Preset
{
    const char* name;
    float brightness, pluckPos, sustain, release, body, detune, strum, tremolo, glide;
};

const Preset presets[] = {
    { "Classic Oud",         0.55f, 0.16f, 3.0f, 0.35f, 0.60f, 4.0f, 6.0f,  0.0f,  0.0f },
    { "Taqsim (warm, slow)", 0.45f, 0.18f, 4.5f, 0.60f, 0.75f, 4.0f, 8.0f,  0.0f, 60.0f },
    { "Tremolo Rish",        0.55f, 0.15f, 3.0f, 0.30f, 0.60f, 4.0f, 5.0f, 12.0f,  0.0f },
    { "Bright Turkish Ud",   0.72f, 0.10f, 2.6f, 0.30f, 0.50f, 3.0f, 4.0f,  0.0f,  0.0f },
    { "Old Baghdad (dark)",  0.30f, 0.20f, 2.5f, 0.40f, 0.85f, 5.0f, 9.0f,  0.0f, 30.0f },
};
} // namespace

juce::StringArray RishaOudProcessor::noteNames()
{
    return { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" };
}

juce::StringArray RishaOudProcessor::rootNames()
{
    return { "C", "C#", "D", "D# / Eb", "E", "F", "F#", "G", "G# / Ab", "A", "A# / Bb", "B" };
}

juce::StringArray RishaOudProcessor::scaleNames()
{
    juce::StringArray names;
    for (auto& s : risha::scaleTable()) names.add (s.name);
    return names;
}

juce::AudioProcessorValueTreeState::ParameterLayout RishaOudProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    StringArray maqams;
    for (auto& m : risha::maqamTable()) maqams.add (m.name);

    auto addFloat = [&] (const char* id, const char* name, float lo, float hi, float step, float def, const char* unit, float skew = 0.0f)
    {
        NormalisableRange<float> r (lo, hi, step);
        if (skew > 0.0f) r.setSkewForCentre (skew);
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, def,
                                                           AudioParameterFloatAttributes().withLabel (unit)));
    };

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "maqam", 1 }, "Maqam", maqams, 1));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "tonic", 1 }, "Tonic", rootNames(), 0));

    addFloat ("brightness", "Brightness",     0.0f,  1.0f,  0.001f, 0.55f, "");
    addFloat ("pluckPos",   "Pluck Position", 0.05f, 0.5f,  0.001f, 0.16f, "");
    addFloat ("body",       "Body",           0.0f,  1.0f,  0.001f, 0.60f, "");
    addFloat ("width",      "Stereo Width",   0.0f,  1.0f,  0.001f, 0.60f, "");
    addFloat ("sustain",    "Sustain",        0.4f,  10.0f, 0.01f,  3.0f,  "s", 3.0f);
    addFloat ("release",    "Release",        0.03f, 3.0f,  0.001f, 0.35f, "s", 0.4f);
    addFloat ("detune",     "Course Detune",  0.0f,  20.0f, 0.1f,   4.0f,  "ct");
    addFloat ("strum",      "Course Strum",   0.0f,  25.0f, 0.1f,   6.0f,  "ms");
    addFloat ("tremolo",    "Tremolo (Rish)", 0.0f,  20.0f, 0.1f,   0.0f,  "Hz");
    addFloat ("glide",      "Slide / Glide",  0.0f,  500.0f, 1.0f,  0.0f,  "ms", 100.0f);
    addFloat ("vibrato",    "Vibrato Depth",  0.0f,  100.0f, 0.1f,  25.0f, "ct");
    addFloat ("bendRange",  "Bend Range",     0.5f,  12.0f, 0.5f,   2.0f,  "st");
    addFloat ("velSens",    "Velocity Sens.", 0.0f,  1.0f,  0.001f, 0.7f,  "");
    addFloat ("gain",       "Output Gain",   -24.0f, 12.0f, 0.1f,   0.0f,  "dB");

    const auto names = noteNames();
    for (int i = 0; i < 12; ++i)
    {
        const auto id = "fine" + String (i);
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, "Fine " + names[i],
                                                           NormalisableRange<float> (-100.0f, 100.0f, 1.0f), 0.0f,
                                                           AudioParameterFloatAttributes().withLabel ("ct")));
    }
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "scale", 1 }, "Scale", scaleNames(), 0));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "snap", 1 }, "Snap to Scale", true));
    return layout;
}

RishaOudProcessor::RishaOudProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "RishaOud", createLayout())
{
}

float RishaOudProcessor::raw (const char* id) const
{
    if (auto* v = apvts.getRawParameterValue (id)) return v->load();
    jassertfalse;
    return 0.0f;
}

risha::Params RishaOudProcessor::readParams() const
{
    risha::Params p;
    p.maqam        = (int) raw ("maqam");
    p.tonic        = (int) raw ("tonic");
    p.scale        = (int) raw ("scale");
    p.snap         = raw ("snap") > 0.5f;
    p.brightness   = raw ("brightness");
    p.pluckPos     = raw ("pluckPos");
    p.body         = raw ("body");
    p.width        = raw ("width");
    p.sustainSec   = raw ("sustain");
    p.releaseSec   = raw ("release");
    p.detuneCents  = raw ("detune");
    p.strumMs      = raw ("strum");
    p.tremoloHz    = raw ("tremolo");
    p.glideMs      = raw ("glide");
    p.vibratoCents = raw ("vibrato");
    p.bendRange    = raw ("bendRange");
    p.velSens      = raw ("velSens");
    p.gainDb       = raw ("gain");
    static const char* fineIds[12] = { "fine0", "fine1", "fine2", "fine3", "fine4", "fine5",
                                       "fine6", "fine7", "fine8", "fine9", "fine10", "fine11" };
    for (int i = 0; i < 12; ++i) p.fineCents[i] = raw (fineIds[i]);
    return p;
}

void RishaOudProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate);
    engine.setParams (readParams());
    scratch.assign ((size_t) juce::jmax (samplesPerBlock, 32), 0.0f);
    keyboardState.reset();
}

bool RishaOudProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void RishaOudProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    keyboardState.processNextMidiBuffer (midi, 0, numSamples, true); // merge on-screen keyboard
    engine.setParams (readParams());

    if ((int) scratch.size() < numSamples) scratch.resize ((size_t) numSamples); // only if the host exceeds its promised size

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : scratch.data();

    int pos = 0;
    auto renderTo = [&] (int end)
    {
        if (end > pos) { engine.render (L + pos, R + pos, end - pos); pos = end; }
    };

    for (const auto meta : midi)
    {
        renderTo (juce::jlimit (0, numSamples, meta.samplePosition));
        const auto m = meta.getMessage();
        if (m.isNoteOn())                 engine.noteOn (m.getNoteNumber(), m.getFloatVelocity());
        else if (m.isNoteOff())           engine.noteOff (m.getNoteNumber());
        else if (m.isPitchWheel())        engine.pitchWheel (m.getPitchWheelValue());
        else if (m.isController())        engine.controller (m.getControllerNumber(), m.getControllerValue());
        else if (m.isAllNotesOff())       engine.allNotesOff (false);
        else if (m.isAllSoundOff())       engine.allNotesOff (true);
    }
    renderTo (numSamples);

    if (buffer.getNumChannels() == 1) // mono bus: fold down
        for (int i = 0; i < numSamples; ++i) L[i] = 0.5f * (L[i] + R[i]);
    for (int ch = 2; ch < buffer.getNumChannels(); ++ch) buffer.clear (ch, 0, numSamples);
}

int RishaOudProcessor::getNumPrograms() { return (int) std::size (presets); }

const juce::String RishaOudProcessor::getProgramName (int index)
{
    return juce::isPositiveAndBelow (index, getNumPrograms()) ? presets[index].name : "";
}

void RishaOudProcessor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, getNumPrograms())) return;
    currentProgram = index;
    const auto& pr = presets[index];
    auto set = [this] (const char* id, float v)
    {
        if (auto* prm = apvts.getParameter (id)) prm->setValueNotifyingHost (prm->convertTo0to1 (v));
    };
    set ("brightness", pr.brightness); set ("pluckPos", pr.pluckPos); set ("sustain", pr.sustain);
    set ("release", pr.release); set ("body", pr.body); set ("detune", pr.detune);
    set ("strum", pr.strum); set ("tremolo", pr.tremolo); set ("glide", pr.glide);
}

void RishaOudProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void RishaOudProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* RishaOudProcessor::createEditor() { return new RishaOudEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RishaOudProcessor(); }
