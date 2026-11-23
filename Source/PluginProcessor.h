#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "SongbirdDSP.h"

namespace ids
{
    static const juce::String key = "key", scale = "scale", correction = "correction", humanize = "humanize",
                              vibrato = "vibrato", smooth = "smooth", warmth = "warmth", presence = "presence",
                              air = "air", doubler = "double", space = "space", output = "output",
                              tuneOn = "tuneOn", voiceOn = "voiceOn", stageOn = "stageOn";
}

enum class Finish { Silver = 0, GunmetalBlue, BurntOrange, Vintage, GlacierBlue, Pecan, EnamelCream, EnamelBlack };
constexpr int kNumFinishes = 8;

class SongbirdProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    SongbirdProcessor();
    ~SongbirdProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Songbird"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    songbird::Engine engine;

    // ---- Learn
    void toggleLearn();
    bool isLearning() const { return engine.isLearning(); }
    float learnSeconds() const { return engine.learnSeconds(); }
    juce::String learnStatus() const { return lastLearnStatus; }

    // ---- Faceplate finish (look only; saved with the session, last pick becomes the default)
    Finish getFinish() const { return finish; }
    void setFinish (Finish f);
    static juce::String finishName (Finish f);

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void timerCallback() override;
    void readParams (songbird::Params& p) const;
    static std::unique_ptr<juce::PropertiesFile> openSettings();

    Finish finish = Finish::Silver;
    juce::String lastLearnStatus;
    std::atomic<float>* pv[15] {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SongbirdProcessor)
};
