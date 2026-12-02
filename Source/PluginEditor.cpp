// Alpha XLim - editor implementation.
#include "PluginEditor.h"
#include "Parameters.h"
#include "Presets.h"

using namespace juce;
using namespace xlim::ui;

namespace layoutRects
{
// all coordinates at the 1000 x 600 base size
const Rectangle<float> topBar { 0, 0, 1000, 80 };
const Rectangle<float> pMax { 14, 90, 430, 290 };
const Rectangle<float> pAtt { 454, 90, 230, 290 };
const Rectangle<float> pHist { 694, 90, 292, 290 };
const Rectangle<float> pRel { 14, 390, 220, 198 };
const Rectangle<float> pDet { 244, 390, 200, 198 };
const Rectangle<float> pDith { 454, 390, 230, 198 };
const Rectangle<float> pLev { 694, 390, 146, 198 };
const Rectangle<float> pLoud { 850, 390, 136, 198 };

const Point<float> thC { 124, 222 }, ceC { 334, 222 };
constexpr float plateR = 100.0f, bigKnob = 150.0f;
const Point<float> relC { 78, 484 }, linkC { 300, 520 };
constexpr float relKnobSize = 96.0f, linkKnobSize = 84.0f;

constexpr float startAngle = MathConstants<float>::pi * 1.25f;
constexpr float endAngle = MathConstants<float>::pi * 2.75f;
} // namespace layoutRects

//==============================================================================
AlphaXLimEditor::Content::Content (AlphaXLimProcessor& p) : proc (p)
{
    setOpaque (true);
    noise = Image (Image::ARGB, 128, 128, true);
    Random rnd (4321);
    for (int y = 0; y < 128; ++y)
        for (int x = 0; x < 128; ++x)
        {
            const auto v = (uint8) rnd.nextInt (256);
            noise.setPixelAt (x, y, Colour (v, v, v).withAlpha ((uint8) 10));
        }
}

void AlphaXLimEditor::Content::paint (Graphics& g)
{
    background.draw (g, getLocalBounds(), 0, [this] (Graphics& gb) { paintBackground (gb); });
}

void AlphaXLimEditor::Content::drawBackdrop (Graphics& g, Rectangle<int> area)
{
    const float s = g.getInternalContext().getPhysicalPixelScaleFactor();
    if (background.image.isValid() && std::abs (background.scale - jlimit (1.0f, 4.0f, s)) < 0.001f
        && background.area == getLocalBounds())
    {
        g.drawImage (background.image, Rectangle<float> ((float) -area.getX(), (float) -area.getY(),
                                                         (float) getWidth(), (float) getHeight()));
        return;
    }
    Graphics::ScopedSaveState ss (g);
    g.reduceClipRegion (area.withZeroOrigin());
    g.addTransform (AffineTransform::translation ((float) -area.getX(), (float) -area.getY()));
    paintBackground (g);
}

void AlphaXLimEditor::Content::drawDialScale (Graphics& g, Point<float> c, float radius, const char* paramId,
                                              const std::vector<float>& values, bool negate, float fontH)
{
    using namespace layoutRects;
    auto* prm = dynamic_cast<RangedAudioParameter*> (proc.apvts.getParameter (paramId));
    if (prm == nullptr) return;
    const auto range = prm->getNormalisableRange();
    g.setFont (Fonts::label (fontH));
    for (float v : values)
    {
        float prop = range.convertTo0to1 (v);
        if (negate) prop = 1.0f - prop;   // threshold dial turns the other way
        const float a = startAngle + prop * (endAngle - startAngle);
        const auto p = c.getPointOnCircumference (radius, a);
        String t = std::abs (v - std::round (v)) > 0.01f ? String (v, 1) : String (roundToInt (v));
        if (std::abs (v) >= 1000.0f) t = String (roundToInt (v / 1000.0f)) + "k";
        g.setColour (colours::cream);
        g.drawText (t, Rectangle<float> (34.0f, fontH + 2.0f).withCentre (p), Justification::centred, false);
    }
}

void AlphaXLimEditor::Content::paintBackground (Graphics& g)
{
    using namespace layoutRects;
    const auto r = getLocalBounds().toFloat();

    // ivory chassis
    g.setGradientFill (ColourGradient (colours::ivoryHi, 0, 0, colours::ivoryLo, 0, r.getBottom(), false));
    g.fillRect (r);
    g.setTiledImageFill (noise, 0, 0, 1.0f);
    g.fillRect (r);
    g.setColour (colours::ivoryEdge);
    g.drawRect (r, 1.5f);

    // ---- top bar
    {
        auto tb = topBar.reduced (8.0f, 7.0f);
        g.setColour (Colours::black.withAlpha (0.12f));
        g.fillRoundedRectangle (tb.translated (0, 2.0f), 6.0f);
        g.setGradientFill (ColourGradient (colours::ivoryHi, 0, tb.getY(), colours::ivory, 0, tb.getBottom(), false));
        g.fillRoundedRectangle (tb, 6.0f);
        g.setColour (colours::ivoryEdge);
        g.drawRoundedRectangle (tb.reduced (0.5f), 6.0f, 1.0f);
        XLimLookAndFeel::drawScrew (g, { tb.getX() + 9, tb.getY() + 9 }, 3.8f, 0.4f);
        XLimLookAndFeel::drawScrew (g, { tb.getX() + 9, tb.getBottom() - 9 }, 3.8f, 1.4f);
        XLimLookAndFeel::drawScrew (g, { tb.getRight() - 9, tb.getY() + 9 }, 3.8f, 2.2f);
        XLimLookAndFeel::drawScrew (g, { tb.getRight() - 9, tb.getBottom() - 9 }, 3.8f, 0.9f);

        // logo
        const auto logo = Rectangle<float> (30, 13, 360, 42);
        g.setFont (Fonts::title (36.0f).withExtraKerningFactor (0.06f));
        g.setColour (Colours::white.withAlpha (0.75f));
        g.drawText ("ALPHA XLIM", logo.translated (0, 1.5f), Justification::centredLeft, false);
        g.setColour (colours::ink);
        g.drawText ("ALPHA XLIM", logo, Justification::centredLeft, false);
        g.setColour (colours::orange);
        g.fillRoundedRectangle (32.0f, 56.0f, 62.0f, 4.0f, 2.0f);
        XLimLookAndFeel::drawEngraved (g, "LOOK-AHEAD PEAK MAXIMIZER", { 102, 51, 290, 15 },
                                       Fonts::label (15.0f).withExtraKerningFactor (0.12f), Justification::centredLeft);

        XLimLookAndFeel::drawEngraved (g, "PRESET", { 412, 5, 120, 13 }, Fonts::label (12.0f).withExtraKerningFactor (0.15f),
                                       Justification::centredLeft);
        XLimLookAndFeel::drawEngraved (g, "BYPASS", { 762, 61, 58, 13 }, Fonts::label (12.0f).withExtraKerningFactor (0.15f));
        XLimLookAndFeel::drawVent (g, { 844, 17, 130, 46 }, 8);
    }

    // ---- panels
    XLimLookAndFeel::drawPanel (g, pMax, "MAXIMIZER");
    XLimLookAndFeel::drawPanel (g, pAtt, "ATTENUATION");
    XLimLookAndFeel::drawPanel (g, pHist, "HISTORY");
    XLimLookAndFeel::drawPanel (g, pRel, "RELEASE");
    XLimLookAndFeel::drawPanel (g, pDet, "DETECTION");
    XLimLookAndFeel::drawPanel (g, pDith, "DITHER");
    XLimLookAndFeel::drawPanel (g, pLev, "LEVELS");
    XLimLookAndFeel::drawPanel (g, pLoud, "LOUDNESS");

    // ---- big dial plates
    auto plate = [&] (Point<float> c, const char* label) {
        auto d = Rectangle<float> (plateR * 2.0f, plateR * 2.0f).withCentre (c);
        g.setColour (colours::orangeHi.brighter (0.4f).withAlpha (0.5f));
        g.fillEllipse (d.translated (0, 1.5f).expanded (1.5f));
        g.setColour (Colours::black.withAlpha (0.55f));
        g.fillEllipse (d.expanded (1.5f));
        g.setGradientFill (ColourGradient (Colour (0xff2b2019), c.x, c.y - plateR, Colour (0xff120d0a), c.x, c.y + plateR, false));
        g.fillEllipse (d);
        g.setGradientFill (ColourGradient (Colours::black.withAlpha (0.5f), c.x, d.getY(), Colours::transparentBlack, c.x, d.getY() + 14.0f, false));
        g.fillEllipse (d);
        // ticks
        for (int i = 0; i <= 50; ++i)
        {
            const float a = startAngle + (endAngle - startAngle) * (float) i / 50.0f;
            const bool major = i % 5 == 0;
            g.setColour (colours::cream.withAlpha (major ? 0.9f : 0.45f));
            g.drawLine ({ c.getPointOnCircumference (major ? 74.0f : 76.0f, a), c.getPointOnCircumference (80.0f, a) }, major ? 1.5f : 1.0f);
        }
        g.setFont (Fonts::label (15.0f).withExtraKerningFactor (0.12f));
        g.setColour (colours::amber);
        g.drawText (label, Rectangle<float> (120, 16).withCentre (c.translated (0, 76.0f)), Justification::centred, false);
    };
    plate (thC, "THRESHOLD");
    plate (ceC, "OUT CEILING");
    drawDialScale (g, thC, 89.0f, xlim::params::threshold, { 0, -3, -6, -9, -12, -15, -18, -21, -24, -27, -30 }, true, 13.0f);
    drawDialScale (g, ceC, 89.0f, xlim::params::ceiling, { -30, -18, -12, -8, -6, -4, -3, -2, -1, 0 }, false, 13.0f);

    // ---- small knob scales
    drawDialScale (g, relC, 60.0f, xlim::params::release, { 1, 10, 60, 300, 1000 }, false, 12.0f);
    XLimLookAndFeel::drawText (g, "MODE", { 146, 424, 76, 14 }, Fonts::label (13.0f).withExtraKerningFactor (0.15f), colours::cream);
    XLimLookAndFeel::drawText (g, "PROGRAM", { 146, 482, 76, 14 }, Fonts::label (12.0f).withExtraKerningFactor (0.1f), colours::cream.withAlpha (0.8f));
    XLimLookAndFeel::drawText (g, "ADAPTIVE", { 146, 495, 76, 14 }, Fonts::label (12.0f).withExtraKerningFactor (0.1f), colours::cream.withAlpha (0.8f));

    drawDialScale (g, linkC, 52.0f, xlim::params::stereoLink, { 0, 50, 100 }, false, 12.0f);
    XLimLookAndFeel::drawText (g, "STEREO LINK", { 350, 484, 84, 14 }, Fonts::label (13.0f).withExtraKerningFactor (0.08f), colours::cream);

    // ---- dither
    XLimLookAndFeel::drawText (g, "QUANTIZE", { 466, 424, 206, 16 }, Fonts::label (14.0f).withExtraKerningFactor (0.15f), colours::cream);
    XLimLookAndFeel::drawText (g, "NOISE SHAPING", { 466, 488, 206, 16 }, Fonts::label (14.0f).withExtraKerningFactor (0.15f), colours::cream);
    XLimLookAndFeel::drawText (g, "TPDF  /  ERROR FEEDBACK", { 466, 552, 206, 14 }, Fonts::label (12.0f).withExtraKerningFactor (0.1f),
                               colours::cream.withAlpha (0.7f));

    // ---- levels
    {
        const float xs[] = { 719, 751, 783, 815 };
        const char* lr[] = { "L", "R", "L", "R" };
        for (int i = 0; i < 4; ++i)
            XLimLookAndFeel::drawText (g, lr[i], { xs[i] - 10, 557, 20, 13 }, Fonts::label (12.0f), colours::cream);
        XLimLookAndFeel::drawText (g, "IN", { 715, 569, 40, 14 }, Fonts::label (13.0f).withExtraKerningFactor (0.15f), colours::cream);
        XLimLookAndFeel::drawText (g, "OUT", { 779, 569, 40, 14 }, Fonts::label (13.0f).withExtraKerningFactor (0.15f), colours::cream);
    }

    // ---- loudness
    {
        auto lbl = [&] (const char* t, float y) {
            XLimLookAndFeel::drawText (g, t, { 856, y, 124, 14 }, Fonts::label (12.5f).withExtraKerningFactor (0.08f), colours::cream);
        };
        lbl ("SHORT-TERM  LUFS", 420);
        lbl ("INTEGRATED  LUFS", 470);
        lbl ("TRUE PEAK  dBTP", 520);
    }

    // signature
    g.setFont (Fonts::title (10.0f).withExtraKerningFactor (0.2f));
    g.setColour (colours::inkSoft.withAlpha (0.8f));
    g.drawText ("alpha audio", Rectangle<float> (14, 589, 950, 11), Justification::centredRight, false);
}

//==============================================================================
AlphaXLimEditor::AlphaXLimEditor (AlphaXLimProcessor& p)
    : AudioProcessorEditor (&p), proc (p), content (p)
{
    using namespace xlim::params;
    setOpaque (true);
    setLookAndFeel (&lnf);
    content.setLookAndFeel (&lnf);
    addAndMakeVisible (content);

    // ---- top bar
    content.addAndMakeVisible (presetLcd);
    presetLcd.onClick = [this] { showPresetMenu(); };
    presetLcd.setMouseCursor (MouseCursor::PointingHandCursor);
    presetLcd.setTooltip ("Factory presets");
    prevBtn.getProperties().set ("kind", "arrowL");
    nextBtn.getProperties().set ("kind", "arrowR");
    prevBtn.onClick = [this] { stepPreset (-1); };
    nextBtn.onClick = [this] { stepPreset (+1); };
    content.addAndMakeVisible (prevBtn);
    content.addAndMakeVisible (nextBtn);
    bypassBtn.getProperties().set ("kind", "power");
    bypassBtn.setClickingTogglesState (true);
    bypassBtn.setTooltip ("Bypass (the latency stays compensated, so nothing shifts in time)");
    content.addAndMakeVisible (bypassBtn);
    bypassAtt = std::make_unique<ButtonAttachment> (proc.apvts, bypass, bypassBtn);

    // ---- threshold: the dial shows "how much" (clockwise = lower threshold = louder)
    content.addAndMakeVisible (thresholdKnob);
    thresholdKnob.setRange (0.0, 30.0, 0.1);
    thresholdKnob.setDoubleClickReturnValue (true, 0.0);
    thresholdKnob.setTooltip ("Threshold: drives the signal into the limiter. Lower = louder. Shift-drag for fine steps, double-click resets.");
    thresholdAtt = std::make_unique<ParameterAttachment> (*proc.apvts.getParameter (threshold), [this] (float v) {
        thresholdKnob.setValue (-v, dontSendNotification);
        updateValueLcds();
    });
    thresholdKnob.onDragStart = [this] { thresholdDragging = true; thresholdAtt->beginGesture(); };
    thresholdKnob.onDragEnd = [this] { thresholdAtt->endGesture(); thresholdDragging = false; };
    thresholdKnob.onValueChange = [this] {
        const float v = (float) -thresholdKnob.getValue();
        if (thresholdDragging) thresholdAtt->setValueAsPartOfGesture (v);
        else thresholdAtt->setValueAsCompleteGesture (v);
        updateValueLcds();
    };
    thresholdAtt->sendInitialUpdate();
    content.addAndMakeVisible (thresholdLcd);

    content.addAndMakeVisible (ceilingKnob);
    ceilingAtt = std::make_unique<SliderAttachment> (proc.apvts, ceiling, ceilingKnob);
    ceilingKnob.setDoubleClickReturnValue (true, -1.0);
    ceilingKnob.setTooltip ("Out Ceiling: the maximum output level. -1 dB with TRUE PEAK on suits streaming and broadcast.");
    ceilingKnob.onValueChange = [this] { updateValueLcds(); };
    content.addAndMakeVisible (ceilingLcd);

    // ---- attenuation / history
    content.addAndMakeVisible (needle);
    content.addAndMakeVisible (attenLcd);
    attenLcd.setTooltip ("Gain reduction (dB)");
    content.addAndMakeVisible (statusLcd);
    content.addAndMakeVisible (scope);
    scope.setTooltip ("History: output level (ivory) and gain reduction (amber), last 3 seconds");

    // ---- release
    content.addAndMakeVisible (releaseKnob);
    releaseAtt = std::make_unique<SliderAttachment> (proc.apvts, release, releaseKnob);
    releaseKnob.setDoubleClickReturnValue (true, 60.0);
    releaseKnob.setTooltip ("Release time. With AUTO on it sets the base of the program-adaptive release.");
    releaseKnob.onValueChange = [this] { updateValueLcds(); };
    content.addAndMakeVisible (releaseLcd);
    autoBtn.getProperties().set ("kind", "lamp");
    autoBtn.setClickingTogglesState (true);
    autoBtn.setTooltip ("Auto release: fast recovery after transients, slower on sustained limiting (less pumping and distortion)");
    content.addAndMakeVisible (autoBtn);
    autoAtt = std::make_unique<ButtonAttachment> (proc.apvts, autoRelease, autoBtn);

    // ---- detection
    tpBtn.getProperties().set ("kind", "lamp");
    tpBtn.setClickingTogglesState (true);
    tpBtn.setTooltip ("True peak: 8x oversampled detection, also catches the peaks between samples (inter-sample peaks)");
    content.addAndMakeVisible (tpBtn);
    tpAtt = std::make_unique<ButtonAttachment> (proc.apvts, truePeak, tpBtn);
    content.addAndMakeVisible (linkKnob);
    linkAtt = std::make_unique<SliderAttachment> (proc.apvts, stereoLink, linkKnob);
    linkKnob.setDoubleClickReturnValue (true, 100.0);
    linkKnob.setTooltip ("Stereo link: 100% keeps the stereo image stable, lower values limit each channel more independently");
    linkKnob.onValueChange = [this] { updateValueLcds(); };
    content.addAndMakeVisible (linkLcd);

    // ---- dither
    const char* dNames[] = { "OFF", "24", "20", "16" };
    for (int i = 0; i < 4; ++i)
    {
        auto& b = ditherBtns[i];
        b.setButtonText (dNames[i]);
        b.getProperties().set ("kind", "seg");
        b.setTooltip (i == 0 ? "No quantization (keep float output)" : String ("Quantize to ") + dNames[i] + " bit with dither");
        b.onClick = [this, i] { ditherAtt->setValueAsCompleteGesture ((float) i); };
        content.addAndMakeVisible (b);
    }
    const char* sNames[] = { "MOD", "NORM", "ULTRA" };
    const char* sTips[] = { "Moderate noise shaping (1st order)", "Normal noise shaping (psychoacoustic, 3rd order)",
                            "Ultra noise shaping (psychoacoustic, 9th order): lowest audible noise" };
    for (int i = 0; i < 3; ++i)
    {
        auto& b = shapeBtns[i];
        b.setButtonText (sNames[i]);
        b.getProperties().set ("kind", "seg");
        b.setTooltip (sTips[i]);
        b.onClick = [this, i] { shapingAtt->setValueAsCompleteGesture ((float) i); };
        content.addAndMakeVisible (b);
    }
    ditherAtt = std::make_unique<ParameterAttachment> (*proc.apvts.getParameter (dither), [this] (float v) {
        const int idx = roundToInt (v);
        for (int i = 0; i < 4; ++i) ditherBtns[i].setToggleState (i == idx, dontSendNotification);
        for (auto& b : shapeBtns) b.setAlpha (idx == 0 ? 0.45f : 1.0f);
    });
    shapingAtt = std::make_unique<ParameterAttachment> (*proc.apvts.getParameter (shaping), [this] (float v) {
        const int idx = roundToInt (v);
        for (int i = 0; i < 3; ++i) shapeBtns[i].setToggleState (i == idx, dontSendNotification);
    });
    ditherAtt->sendInitialUpdate();
    shapingAtt->sendInitialUpdate();

    // ---- levels / loudness
    content.addAndMakeVisible (leds);
    content.addAndMakeVisible (shortLcd);
    content.addAndMakeVisible (integLcd);
    content.addAndMakeVisible (tpLcd);
    integLcd.setTooltip ("Integrated loudness since the last reset. Click to reset.");
    tpLcd.setTooltip ("Highest output true peak since the last reset. Click to reset.");
    integLcd.onClick = [this] { proc.getEngine().resetLoudness(); };
    tpLcd.onClick = [this] { proc.getEngine().resetLoudness(); };
    integLcd.setMouseCursor (MouseCursor::PointingHandCursor);
    tpLcd.setMouseCursor (MouseCursor::PointingHandCursor);

    tooltips = std::make_unique<TooltipWindow> (this, 700);

    // opaque widgets carry a copy of the background behind them
    auto giveBackdrop = [this] (Component& c, BackdropClient& b) {
        b.backdrop = [this, &c] (Graphics& g) { content.drawBackdrop (g, c.getBounds()); };
    };
    for (auto* k : { &thresholdKnob, &ceilingKnob, &releaseKnob, &linkKnob })
        giveBackdrop (*k, *k);
    for (auto* l : { &presetLcd, &thresholdLcd, &ceilingLcd, &attenLcd, &statusLcd, &releaseLcd, &linkLcd,
                     &shortLcd, &integLcd, &tpLcd })
        giveBackdrop (*l, *l);
    giveBackdrop (needle, needle);
    giveBackdrop (scope, scope);
    giveBackdrop (leds, leds);

    layout();
    updateValueLcds();
    refreshPresetName();
    historyRead = proc.getEngine().meters.historyWrite.load();

    setResizable (true, true);
    if (auto* c = getConstrainer())
    {
        c->setFixedAspectRatio ((double) kBaseWidth / (double) kBaseHeight);
        c->setSizeLimits (kBaseWidth * 6 / 10, kBaseHeight * 6 / 10, kBaseWidth * 2, kBaseHeight * 2);
    }
    const float s = jlimit (0.6f, 2.0f, proc.uiScale.load());
    setSize (roundToInt ((float) kBaseWidth * s), roundToInt ((float) kBaseHeight * s));

    timerCallback();
    startTimerHz (50);
}

AlphaXLimEditor::~AlphaXLimEditor()
{
    stopTimer();
    tooltips = nullptr;
    content.setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void AlphaXLimEditor::layout()
{
    using namespace layoutRects;
    content.setBounds (0, 0, kBaseWidth, kBaseHeight);

    presetLcd.setBounds (410, 19, 262, 40);
    prevBtn.setBounds (678, 19, 34, 40);
    nextBtn.setBounds (716, 19, 34, 40);
    bypassBtn.setBounds (769, 12, 44, 44);

    auto centred = [] (Point<float> c, float size) {
        return Rectangle<float> (size, size).withCentre (c).toNearestInt();
    };
    thresholdKnob.setBounds (centred (thC, bigKnob));
    ceilingKnob.setBounds (centred (ceC, bigKnob));
    thresholdLcd.setBounds ((int) thC.x - 66, 330, 132, 38);
    ceilingLcd.setBounds ((int) ceC.x - 66, 330, 132, 38);

    needle.setBounds (464, 122, 210, 150);
    attenLcd.setBounds (482, 282, 174, 44);
    statusLcd.setBounds (468, 334, 202, 28);
    scope.setBounds (706, 120, 268, 244);

    releaseKnob.setBounds (centred (relC, relKnobSize));
    releaseLcd.setBounds (26, 544, 104, 32);
    autoBtn.setBounds (146, 442, 76, 34);

    tpBtn.setBounds (256, 426, 176, 34);
    linkKnob.setBounds (centred (linkC, linkKnobSize));
    linkLcd.setBounds (350, 502, 84, 32);

    for (int i = 0; i < 4; ++i)
        ditherBtns[i].setBounds (466 + i * 53, 444, 47, 32);
    for (int i = 0; i < 3; ++i)
        shapeBtns[i].setBounds (466 + i * 71, 508, 65, 32);

    leds.setBounds (702, 420, 130, 136);
    shortLcd.setBounds (858, 435, 120, 30);
    integLcd.setBounds (858, 485, 120, 30);
    tpLcd.setBounds (858, 535, 120, 30);
}

void AlphaXLimEditor::resized()
{
    const float s = (float) getWidth() / (float) kBaseWidth;
    content.setTransform (AffineTransform::scale (s));
    proc.uiScale.store (s);
}

//==============================================================================
String AlphaXLimEditor::formatDb (float db, int decimals)
{
    if (db <= -99.0f) return "--.-";
    if (std::abs (db) < 0.05f && decimals == 1) return "0.0";
    return String (db, decimals);
}

void AlphaXLimEditor::updateValueLcds()
{
    const float th = (float) -thresholdKnob.getValue();
    thresholdLcd.setText (formatDb (th) + " dB");
    ceilingLcd.setText (formatDb ((float) ceilingKnob.getValue()) + " dB");
    const float rel = (float) releaseKnob.getValue();
    releaseLcd.setText ((rel < 10.0f ? String (rel, 1) : String (roundToInt (rel))) + " ms");
    linkLcd.setText (String (roundToInt (linkKnob.getValue())) + " %");
}

void AlphaXLimEditor::refreshPresetName()
{
    const int p = proc.getCurrentProgram();
    if (p != lastProgram)
    {
        lastProgram = p;
        presetLcd.setText (proc.getProgramName (p));
    }
}

void AlphaXLimEditor::showPresetMenu()
{
    PopupMenu m;
    m.setLookAndFeel (&lnf);
    for (int i = 0; i < proc.getNumPrograms(); ++i)
        m.addItem (i + 1, proc.getProgramName (i), true, i == proc.getCurrentProgram());
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (&presetLcd).withMinimumWidth (presetLcd.getWidth()),
                     [safe = Component::SafePointer<AlphaXLimEditor> (this)] (int r) {
                         if (safe != nullptr && r > 0)
                         {
                             safe->proc.setCurrentProgram (r - 1);
                             safe->refreshPresetName();
                         }
                     });
}

void AlphaXLimEditor::stepPreset (int delta)
{
    const int n = proc.getNumPrograms();
    proc.setCurrentProgram ((proc.getCurrentProgram() + delta + n) % n);
    refreshPresetName();
}

//==============================================================================
void AlphaXLimEditor::timerCallback()
{
    // nothing to draw when the window is hidden (e.g. FL Studio keeps closed editors alive)
    if (! isShowing() && tick > 0)
        return;

    constexpr float dt = 1.0f / 50.0f;
    auto& m = proc.getEngine().meters;

    const float levels[4] = { m.inPeak[0].exchange (0.0f), m.inPeak[1].exchange (0.0f),
                              m.outPeak[0].exchange (0.0f), m.outPeak[1].exchange (0.0f) };
    leds.setLevels (levels, dt);

    const float gr = m.grDb.exchange (0.0f);
    needle.setReduction (gr, dt);
    attenMax = jmax (attenMax, gr);

    // history (one point every 10 ms)
    const uint32_t w = m.historyWrite.load (std::memory_order_acquire);
    if (w - historyRead > (uint32_t) xlim::ui::Scope::points)
        historyRead = w - (uint32_t) xlim::ui::Scope::points;
    while (historyRead != w)
    {
        const auto i = (size_t) (historyRead % xlim::MeterState::historySize);
        scope.push (m.historyGr[i].load (std::memory_order_relaxed), m.historyOut[i].load (std::memory_order_relaxed));
        ++historyRead;
    }
    // the history graph scrolls at a steady 25 fps (it is the largest animated area);
    // needle and LEDs keep 50 fps
    if ((++frame & 1) == 0)
        scope.commit();

    // text read-outs at 10 Hz (readable, and cheap)
    if (tick++ % 5 == 0)
    {
        attenLcd.setText (attenMax < 0.05f ? "0.0" : String (attenMax, 1));
        attenMax = 0.0f;
        shortLcd.setText (formatDb (m.shortTerm.load()));
        integLcd.setText (formatDb (m.integrated.load()));
        const float tpk = m.truePeakHold.load();
        tpLcd.setText (tpk > 0.0f ? formatDb (20.0f * std::log10 (tpk)) : "--.-");
        tpLcd.setTextColour (tpk > Decibels::decibelsToGain ((float) ceilingKnob.getValue()) * 1.0012f ? colours::red : colours::amber);

        const int lat = proc.getLatencySamples();
        const double rate = proc.getCurrentSampleRate();
        if (lat != lastLatency || std::abs (rate - lastRate) > 0.5)
        {
            lastLatency = lat;
            lastRate = rate;
            statusLcd.setText ("LATENCY " + String (lat) + " smp  " + String (1000.0 * lat / jmax (1.0, rate), 2) + " ms");
        }
        refreshPresetName();
    }
}
