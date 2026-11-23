// Feeds a sung phrase through Songbird, then saves the faceplate in each finish as a PNG.
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

using namespace juce;

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init;
    const File outDir (argc > 1 ? String (argv[1]) : File::getCurrentWorkingDirectory().getFullPathName());
    const float scale = argc > 2 ? String (argv[2]).getFloatValue() : 1.0f;

    SongbirdProcessor proc;
    proc.setPlayConfigDetails (1, 2, 48000.0, 512);
    proc.prepareToPlay (48000.0, 512);
    auto set = [&] (const char* id, float v) { auto* p = proc.apvts.getParameter (id); p->setValueNotifyingHost (p->convertTo0to1 (v)); };
    set ("key", 9); set ("scale", 2); set ("correction", 62); set ("humanize", 45); set ("vibrato", 30);
    set ("smooth", 40); set ("warmth", 35); set ("presence", 45); set ("air", 30); set ("double", 25); set ("space", 22);

    std::unique_ptr<AudioProcessorEditor> ed (proc.createEditor());
    ed->setSize (SongbirdEditor::kWidth, SongbirdEditor::kHeight);

    // A short slightly-off melody in A minor so the screen and meters have something to show.
    const double fs = 48000.0;
    const int notes[] = { 57, 60, 64, 62, 60, 64, 65, 64 };
    const double cents[] = { 28, -22, 35, -15, 18, -30, 24, 31 };
    AudioBuffer<float> buf (2, 512);
    MidiBuffer midi;
    double ph = 0.0;
    const double total = 5.6;
    for (int64 n = 0; n < (int64) (total * fs); n += 512)
    {
        for (int i = 0; i < 512; ++i)
        {
            const double t = (double) (n + i) / fs;
            const int k = std::min (7, (int) (t / 0.7));
            const double local = std::fmod (t, 0.7);
            float x = 0.0f;
            if (local < 0.64)
            {
                const double drift = 8.0 * std::sin (2 * MathConstants<double>::pi * 4.8 * t) * std::min (1.0, local / 0.3);
                const double scoop = local < 0.06 ? -70.0 * (1.0 - local / 0.06) : 0.0;
                const double hz = 440.0 * std::pow (2.0, (notes[k] - 69 + (cents[k] + drift + scoop) / 100.0) / 12.0);
                ph += 2 * MathConstants<double>::pi * hz / fs;
                double s = 0;
                for (int h = 1; h < 30; ++h) s += std::sin (h * ph) / h;
                x = (float) (0.18 * s * std::min (1.0, local / 0.02) * std::min (1.0, (0.64 - local) / 0.03));
            }
            buf.setSample (0, i, x);
            buf.setSample (1, i, 0.0f);
        }
        proc.processBlock (buf, midi);
        if (n % (512 * 4) == 0)
            if (auto* e = dynamic_cast<SongbirdEditor*> (ed.get())) e->refreshNow();
    }
    for (int i = 0; i < 3; ++i)
        if (auto* e = dynamic_cast<SongbirdEditor*> (ed.get())) e->refreshNow();

    const char* names[] = { "silver", "gunmetal-blue", "burnt-orange", "vintage", "glacier-blue", "pecan",
                            "enamel-cream", "enamel-black" };
    for (int f = 0; f < kNumFinishes; ++f)
    {
        proc.setFinish ((Finish) f);
        if (auto* e = dynamic_cast<SongbirdEditor*> (ed.get())) e->refreshNow();
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, scale);
        auto file = outDir.getChildFile (String (names[f]) + ".png");
        file.deleteFile();
        FileOutputStream os (file);
        PNGImageFormat().writeImageToStream (img, os);
        std::printf ("wrote %s\n", file.getFullPathName().toRawUTF8());
    }
    proc.setFinish (Finish::Silver);
    if (auto* e = dynamic_cast<SongbirdEditor*> (ed.get()))
    {
        e->refreshNow();
        e->showInstructions (true);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, scale);
        auto file = outDir.getChildFile ("instructions.png");
        file.deleteFile();
        FileOutputStream os (file);
        PNGImageFormat().writeImageToStream (img, os);
        std::printf ("wrote %s\n", file.getFullPathName().toRawUTF8());
    }
    return 0;
}
