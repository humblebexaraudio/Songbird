#pragma once

#include "PluginProcessor.h"

class SongbirdContent;

/** Hosts the faceplate. The faceplate is laid out at 1040 x 620 and scaled to the window. */
class SongbirdEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    static constexpr int kWidth = 1040, kHeight = 620;

    explicit SongbirdEditor (SongbirdProcessor&);
    ~SongbirdEditor() override;

    void paint (juce::Graphics&) override {}
    void resized() override;

    /** Pulls the latest meter and pitch data now (also called 30 times a second). */
    void refreshNow() { timerCallback(); }

    /** Opens or closes the built-in quick instructions. */
    void showInstructions (bool show);

private:
    void timerCallback() override;

    SongbirdProcessor& proc;
    std::unique_ptr<SongbirdContent> content;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SongbirdEditor)
};
