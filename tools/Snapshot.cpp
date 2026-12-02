// Developer tool: renders the Alpha XLim editor (with live meters) to a PNG and measures
// how long the editor takes to paint.
// Build with -DXLIM_BUILD_SNAPSHOT=ON, run: xlim_snapshot out.png [scale] [preset] [--paintbench]
#include "PluginEditor.h"
#include "PluginProcessor.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <cmath>
#include <cstring>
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
            paintBenchmark();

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

    /** Paints into pre-allocated software images, so the numbers show the drawing work of
        the editor itself (no GPU read-back or image allocation, same method on every OS). */
    double timePaint (juce::Rectangle<int> area, float scale, int repeats)
    {
        juce::Image img (juce::Image::ARGB, juce::jmax (1, juce::roundToInt ((float) area.getWidth() * scale)),
                         juce::jmax (1, juce::roundToInt ((float) area.getHeight() * scale)), true, juce::SoftwareImageType());
        auto once = [&] {
            juce::Graphics g (img);
            g.addTransform (juce::AffineTransform::translation ((float) -area.getX(), (float) -area.getY()).scaled (scale));
            g.reduceClipRegion (area);
            editor->paintEntireComponent (g, false);
        };
        once();   // warm-up: builds the cached layers for this scale
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        for (int i = 0; i < repeats; ++i)
            once();
        return (juce::Time::getMillisecondCounterHiRes() - t0) / repeats;
    }

    void paintBenchmark()
    {
        const float uiScale = (float) editor->getWidth() / 1000.0f;
        struct Area { const char* name; juce::Rectangle<int> r; };
        const Area areas[] = {
            { "needle meter", { 464, 122, 210, 150 } },
            { "history",      { 706, 120, 268, 244 } },
            { "LED meters",   { 702, 420, 130, 136 } },
            { "atten LCD",    { 482, 282, 174, 44 } },
        };
        for (float scale : { 1.0f, 2.0f })
        {
            std::printf ("== display scale %.0fx\n", scale);
            std::printf ("full editor paint (open / resize): %.2f ms\n", timePaint (editor->getLocalBounds(), scale, 10));
            double sum = 0.0;
            for (auto& a : areas)
            {
                const double t = timePaint ((a.r.toFloat() * uiScale).toNearestInt(), scale, 100);
                // the history graph is redrawn on every second frame (25 fps)
                sum += std::strcmp (a.name, "history") == 0 ? t * 0.5 : t;
                std::printf ("   %-13s %.3f ms\n", a.name, t);
            }
            // timer callback cost (reading meters, ballistics, text)
            const auto t0 = juce::Time::getMillisecondCounterHiRes();
            for (int i = 0; i < 200; ++i)
                editor->tickForTesting();
            const double tick = (juce::Time::getMillisecondCounterHiRes() - t0) / 200.0;
            std::printf ("   %-13s %.3f ms\n", "timer logic", tick);
            const double frame = sum + tick;
            std::printf ("average meter frame (all meters moving): %.3f ms -> %.1f %% of one core at 50 fps\n",
                         frame, frame * 50.0 / 10.0);
        }
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        for (int i = 0; i < 50; ++i) feedAudio();
        std::printf ("audio: %.3f ms per 20 ms of stereo audio (%.1f %% of one core, incl. test signal)\n",
                     (juce::Time::getMillisecondCounterHiRes() - t0) / 50.0, (juce::Time::getMillisecondCounterHiRes() - t0) / 50.0 * 5.0);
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
