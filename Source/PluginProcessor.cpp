#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;

namespace
{
    const StringArray kNoteNames { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" };
    const StringArray kScaleNames { "Chromatic", "Major", "Minor", "Major Pentatonic", "Minor Pentatonic" };

    std::unique_ptr<AudioParameterFloat> percent (const String& id, const String& name, float def)
    {
        return std::make_unique<AudioParameterFloat> (
            ParameterID { id, 1 }, name, NormalisableRange<float> (0.0f, 100.0f, 0.1f), def,
            AudioParameterFloatAttributes().withLabel ("%")
                .withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + " %"; })
                .withValueFromStringFunction ([] (const String& s) { return s.retainCharacters ("-0123456789.").getFloatValue(); }));
    }
}

SongbirdProcessor::SongbirdProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", AudioChannelSet::mono(), true)
                          .withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "SONGBIRD", createLayout())
{
    const String order[15] = { ids::key, ids::scale, ids::correction, ids::humanize, ids::vibrato, ids::smooth, ids::warmth,
                               ids::presence, ids::air, ids::doubler, ids::space, ids::output, ids::tuneOn, ids::voiceOn, ids::stageOn };
    for (int i = 0; i < 15; ++i)
        pv[i] = apvts.getRawParameterValue (order[i]);

    if (auto s = openSettings())
        finish = (Finish) jlimit (0, kNumFinishes - 1, s->getIntValue ("finish", 0));

    startTimerHz (10);
}

SongbirdProcessor::~SongbirdProcessor() { stopTimer(); }

AudioProcessorValueTreeState::ParameterLayout SongbirdProcessor::createLayout()
{
    AudioProcessorValueTreeState::ParameterLayout l;
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::key, 1 }, "Key", kNoteNames, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::scale, 1 }, "Scale", kScaleNames, 0));
    l.add (percent (ids::correction, "Correction", 60.0f));
    l.add (percent (ids::humanize, "Humanize", 40.0f));
    l.add (percent (ids::vibrato, "Vibrato", 0.0f));
    l.add (percent (ids::smooth, "Smooth", 35.0f));
    l.add (percent (ids::warmth, "Warmth", 30.0f));
    l.add (percent (ids::presence, "Presence", 35.0f));
    l.add (percent (ids::air, "Air", 30.0f));
    l.add (percent (ids::doubler, "Double", 0.0f));
    l.add (percent (ids::space, "Space", 20.0f));
    l.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ids::output, 1 }, "Output", NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("dB")
            .withStringFromValueFunction ([] (float v, int) { return (v > 0.05f ? "+" : "") + String (v, 1) + " dB"; })
            .withValueFromStringFunction ([] (const String& s) { return s.retainCharacters ("-0123456789.").getFloatValue(); })));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { ids::tuneOn, 1 }, "Tune On", true));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { ids::voiceOn, 1 }, "Voice On", true));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { ids::stageOn, 1 }, "Stage On", true));
    return l;
}

bool SongbirdProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet(), out = layouts.getMainOutputChannelSet();
    if (in != AudioChannelSet::mono() && in != AudioChannelSet::stereo()) return false;
    if (out != AudioChannelSet::mono() && out != AudioChannelSet::stereo()) return false;
    return ! (in == AudioChannelSet::stereo() && out == AudioChannelSet::mono());
}

void SongbirdProcessor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate, jmax (1, getTotalNumInputChannels()));
    songbird::Params p;
    readParams (p);
    engine.setParams (p);
    engine.reset();
    setLatencySamples (engine.latencySamples());
}

void SongbirdProcessor::readParams (songbird::Params& p) const
{
    p.key        = (int) pv[0]->load();
    p.scale      = (int) pv[1]->load();
    p.correction = pv[2]->load() * 0.01f;
    p.humanize   = pv[3]->load() * 0.01f;
    p.vibrato    = pv[4]->load() * 0.01f;
    p.smooth     = pv[5]->load() * 0.01f;
    p.warmth     = pv[6]->load() * 0.01f;
    p.presence   = pv[7]->load() * 0.01f;
    p.air        = pv[8]->load() * 0.01f;
    p.doubler    = pv[9]->load() * 0.01f;
    p.space      = pv[10]->load() * 0.01f;
    p.outputDb   = pv[11]->load();
    p.tuneOn     = pv[12]->load() > 0.5f;
    p.voiceOn    = pv[13]->load() > 0.5f;
    p.stageOn    = pv[14]->load() > 0.5f;
}

void SongbirdProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer&)
{
    ScopedNoDenormals noDenormals;
    const int numIn = getTotalNumInputChannels(), numOut = getTotalNumOutputChannels();
    const int n = buffer.getNumSamples();
    if (numIn < 1 || numOut < 1 || n == 0) { buffer.clear(); return; }

    songbird::Params p;
    readParams (p);
    engine.setParams (p);

    const float* in[2] = { buffer.getReadPointer (0), buffer.getReadPointer (jmin (1, numIn - 1)) };
    float* out[2] = { buffer.getWritePointer (0), buffer.getWritePointer (jmin (1, numOut - 1)) };
    engine.process (in, jmin (2, numIn), out, jmin (2, numOut), n);

    for (int c = 2; c < numOut; ++c)
        buffer.clear (c, 0, n);
}

//==============================================================================
void SongbirdProcessor::toggleLearn()
{
    if (engine.isLearning())
        engine.requestLearn (false);
    else
    {
        lastLearnStatus = {};
        engine.requestLearn (true);
    }
}

void SongbirdProcessor::timerCallback()
{
    songbird::KeyLearner::Result r;
    if (! engine.takeLearnResult (r)) return;

    if (r.ok)
    {
        auto setChoice = [this] (const String& id, int index) {
            if (auto* prm = dynamic_cast<AudioParameterChoice*> (apvts.getParameter (id)))
            {
                prm->beginChangeGesture();
                prm->setValueNotifyingHost (prm->convertTo0to1 ((float) index));
                prm->endChangeGesture();
            }
        };
        setChoice (ids::key, r.key);
        setChoice (ids::scale, r.scale);
        lastLearnStatus = "LEARNED: " + String (songbird::noteName (r.key)) + " " + String (songbird::scaleName (r.scale))
                        + (r.confidence < 0.35f ? "  (LOW CONFIDENCE - CHECK BY EAR)" : "");
    }
    else
        lastLearnStatus = "NOT ENOUGH SINGING - PLAY 10 S OR MORE AND TRY AGAIN";
}

//==============================================================================
std::unique_ptr<PropertiesFile> SongbirdProcessor::openSettings()
{
    PropertiesFile::Options o;
    o.applicationName = "Songbird";
    o.filenameSuffix = ".settings";
    o.folderName = "Humble Bexar Audio";
    o.osxLibrarySubFolder = "Application Support";
    o.commonToAllUsers = false;
    return std::make_unique<PropertiesFile> (o);
}

void SongbirdProcessor::setFinish (Finish f)
{
    finish = f;
    if (auto s = openSettings())
    {
        s->setValue ("finish", (int) f);
        s->saveIfNeeded();
    }
}

String SongbirdProcessor::finishName (Finish f)
{
    switch (f)
    {
        case Finish::GunmetalBlue: return "GUNMETAL BLUE";
        case Finish::BurntOrange:  return "BURNT ORANGE";
        case Finish::Vintage:      return "VINTAGE";
        case Finish::GlacierBlue:  return "GLACIER BLUE";
        case Finish::Pecan:        return "PECAN";
        case Finish::EnamelCream:  return "POLISHED ENAMEL CREAM";
        case Finish::EnamelBlack:  return "POLISHED ENAMEL BLACK";
        case Finish::Silver:
        default:                   return "SILVER";
    }
}

void SongbirdProcessor::getStateInformation (MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("finish", (int) finish, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void SongbirdProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = ValueTree::fromXml (*xml);
            if (tree.hasProperty ("finish"))
                finish = (Finish) jlimit (0, kNumFinishes - 1, (int) tree.getProperty ("finish"));
            apvts.replaceState (tree);   // the editor picks up a changed finish on its next timer tick
        }
}

AudioProcessorEditor* SongbirdProcessor::createEditor() { return new SongbirdEditor (*this); }

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SongbirdProcessor(); }
