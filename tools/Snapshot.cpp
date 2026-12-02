// Developer tool: renders the Alpha XLim editor (with live meters) to a PNG and measures
// how long the editor takes to paint.
// Build with -DXLIM_BUILD_SNAPSHOT=ON, run: xlim_snapshot out.png [scale] [preset] [--paintbench]
#include "PluginEditor.h"
#include "PluginProcessor.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <cmath>
#include <random>

class SnapshotApp final : public juce::JUCEApplication, private juce::Timer
{
public:
    const juce::String getApplicationName() override { return "xlim_snapshot"; }
    const juce::String getApplicationVersion() override { return "1.0"; }

    void initialise (const juce::String& cmd) override
    {
        args = juce::StringArray::fromTokens (cmd, true);
        args.removeEmptyStrings();
        proc = std::make_unique<AlphaXLimProcessor>();
        proc->setCurrentProgram (args.size() > 2 && args[2].containsOnly ("0123456789") ? args[2].getIntValue() : 3);
        proc->prepareToPlay (48000.0, 480);
        buffer.setSize (2, 480);
        editor.reset (dynamic_cast<AlphaXLimEditor*> (proc->createEditor()));
        window = std::make_unique<juce::DocumentWindow> ("snap", juce::Colours::black, 0);
        window->setContentNonOwned (editor.get(), true);
        window->setVisible (true);
        startTimer (20);
    }

    void feedAudio()
    {
        // 20 ms of a drum-and-bass style loop per call (real time pace)
        for (int b = 0; b < 2; ++b)
        {
            for (int i = 0; i < 480; ++i)
            {
                const double t = (double) n++ / 48000.0;
                const double beat = std::fmod (t, 0.5);
                kick += 2.0 * 3.14159265 * (50.0 + 120.0 * std::exp (-beat * 40.0)) / 48000.0;
                const double k = 0.9 * std::exp (-beat * 8.0) * std::sin (kick);
                const double bass = 0.3 * std::sin (2 * 3.14159265 * 55.0 * t);
                const double hat = std::fmod (t, 0.125) < 0.02 ? 0.2 * nd (rng) * std::exp (-std::fmod (t, 0.125) * 150.0) : 0.0;
                const double pad = 0.12 * (std::sin (2 * 3.14159265 * 220.0 * t) + std::sin (2 * 3.14159265 * 277.2 * t + 0.4));
                buffer.setSample (0, i, (float) (k + bass + hat + pad));
                buffer.setSample (1, i, (float) (k + bass - 0.6 * hat + pad * 0.9));
            }
            juce::MidiBuffer mb;
            proc->processBlock (buffer, mb);
        }
    }

    void timerCallback() override
    {
        feedAudio();

        if (ticks == 149 && args.contains ("--paintbench"))
        {
            for (float scale : { 1.0f, 2.0f })
            {
                // full repaint (window opened / resized)
                editor->createComponentSnapshot (editor->getLocalBounds(), true, scale);
                auto t0 = juce::Time::getMillisecondCounterHiRes();
                for (int i = 0; i < 20; ++i)
                    editor->createComponentSnapshot (editor->getLocalBounds(), true, scale);
                auto t1 = juce::Time::getMillisecondCounterHiRes();
                std::printf ("full editor paint @%.0fx: %.2f ms\n", scale, (t1 - t0) / 20.0);

                // one meter frame: everything that a 50 Hz refresh repaints while audio plays
                const juce::Rectangle<int> areas[] = {
                    { 464, 122, 210, 150 },   // needle
                    { 716, 130, 248, 224 },   // scope screen
                    { 702, 420, 130, 136 },   // LED meters
                };
                const float uiScale = (float) editor->getWidth() / 1000.0f;
                auto t2 = juce::Time::getMillisecondCounterHiRes();
                const int frames = 100;
                for (int f = 0; f < frames; ++f)
                {
                    feedAudio();
                    editor->tickForTesting();
                    for (auto a : areas)
                        editor->createComponentSnapshot ((a.toFloat() * uiScale).toNearestInt(), true, scale);
                }
                auto t3 = juce::Time::getMillisecondCounterHiRes();
                const double perFrame = (t3 - t2) / frames;
                std::printf ("meter frame (audio + timer + repaint) @%.0fx: %.3f ms -> %.1f %% of one core at 50 fps\n",
                             scale, perFrame, perFrame * 50.0 / 10.0);
                const char* names[] = { "needle", "scope", "leds" };
                for (int a = 0; a < 3; ++a)
                {
                    auto r = (areas[a].toFloat() * uiScale).toNearestInt();
                    auto ta = juce::Time::getMillisecondCounterHiRes();
                    for (int f = 0; f < 50; ++f)
                        editor->createComponentSnapshot (r, true, scale);
                    std::printf ("   %-7s %.3f ms\n", names[a], (juce::Time::getMillisecondCounterHiRes() - ta) / 50.0);
                }
                {
                    auto ta = juce::Time::getMillisecondCounterHiRes();
                    for (int f = 0; f < 50; ++f) { feedAudio(); }
                    std::printf ("   audio   %.3f ms (2 x 480 samples)\n", (juce::Time::getMillisecondCounterHiRes() - ta) / 50.0);
                }
            }
        }

        if (++ticks == 150)
        {
            const float scale = args.size() > 1 ? (float) args[1].getDoubleValue() : 1.0f;
            auto img = editor->createComponentSnapshot (editor->getLocalBounds(), true, scale);
            juce::File out (args.size() > 0 ? juce::File::getCurrentWorkingDirectory().getChildFile (args[0]) : juce::File ("snapshot.png"));
            out.deleteFile();
            juce::FileOutputStream os (out);
            juce::PNGImageFormat().writeImageToStream (img, os);
            os.flush();
            quit();
        }
    }

    void shutdown() override
    {
        stopTimer();
        if (window) window->clearContentComponent();
        window = nullptr;
        editor = nullptr;
        proc = nullptr;
    }

private:
    juce::StringArray args;
    std::unique_ptr<AlphaXLimProcessor> proc;
    std::unique_ptr<AlphaXLimEditor> editor;
    std::unique_ptr<juce::DocumentWindow> window;
    juce::AudioBuffer<float> buffer;
    std::mt19937 rng { 1 };
    std::normal_distribution<float> nd { 0.0f, 1.0f };
    int64_t n = 0;
    double kick = 0.0;
    int ticks = 0;
};

START_JUCE_APPLICATION (SnapshotApp)
