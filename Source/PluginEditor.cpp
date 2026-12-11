#include "PluginEditor.h"

using namespace juce;
namespace c = vlp::col;

//==============================================================================
// LookAndFeel
//==============================================================================
VelvetLookAndFeel::VelvetLookAndFeel()
{
    setColour (Slider::textBoxTextColourId,       c::ink);
    setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    setColour (Slider::textBoxOutlineColourId,    Colours::transparentBlack);
    setColour (Slider::textBoxHighlightColourId,  c::amber.withAlpha (0.35f));
    setColour (Label::textColourId,               c::ink);
    setColour (TextEditor::textColourId,          c::ink);
    setColour (TextEditor::backgroundColourId,    c::cream.brighter (0.05f));
    setColour (TextEditor::highlightColourId,     c::amber.withAlpha (0.4f));
    setColour (TextEditor::highlightedTextColourId, c::ink);
    setColour (TextEditor::outlineColourId,       c::amber);
    setColour (TextEditor::focusedOutlineColourId, c::amber);
    setColour (CaretComponent::caretColourId,     c::ink);
}

Label* VelvetLookAndFeel::createSliderTextBox (Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setColour (Label::textColourId,                  c::ink);                       // #3a342b forzado
    l->setColour (Label::backgroundColourId,            Colours::transparentBlack);    // fondo transparente
    l->setColour (Label::outlineColourId,               Colours::transparentBlack);
    l->setColour (Label::textWhenEditingColourId,       c::ink);
    l->setColour (Label::backgroundWhenEditingColourId, c::cream.brighter (0.05f));
    l->setColour (Label::outlineWhenEditingColourId,    c::amber);
    l->setJustificationType (Justification::centred);
    l->setFont (vlpFont (13.0f, true));
    return l;
}

void VelvetLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                                          float a0, float a1, Slider&)
{
    const auto bounds = Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
    const auto ctr = bounds.getCentre();
    const float size   = jmin (bounds.getWidth(), bounds.getHeight());
    const float outerR = size * 0.5f - 3.0f;
    const float knobR  = outerR - 11.0f;
    const float angle  = a0 + pos * (a1 - a0);

    // marcas
    g.setColour (c::ink.withAlpha (0.5f));
    for (int i = 0; i <= 10; ++i)
    {
        const float a = a0 + (float) i * (a1 - a0) / 10.0f;
        g.drawLine (Line<float> (ctr.getPointOnCircumference (knobR + 8.5f, a),
                                 ctr.getPointOnCircumference (outerR, a)), i % 5 == 0 ? 1.6f : 1.0f);
    }

    // arco de valor
    {
        Path track;   track.addCentredArc (ctr.x, ctr.y, knobR + 5.0f, knobR + 5.0f, 0.0f, a0, a1, true);
        g.setColour (c::ink.withAlpha (0.16f));
        g.strokePath (track, PathStrokeType (2.6f, PathStrokeType::curved, PathStrokeType::rounded));

        Path val;     val.addCentredArc (ctr.x, ctr.y, knobR + 5.0f, knobR + 5.0f, 0.0f, a0, jmax (a0 + 0.001f, angle), true);
        g.setColour (c::amber);
        g.strokePath (val, PathStrokeType (2.6f, PathStrokeType::curved, PathStrokeType::rounded));
    }

    // sombra + cuerpo
    g.setColour (Colours::black.withAlpha (0.28f));
    g.fillEllipse (ctr.x - knobR + 1.5f, ctr.y - knobR + 3.5f, knobR * 2.0f, knobR * 2.0f);

    g.setGradientFill (ColourGradient (Colour (0xff544b41), ctr.x - knobR * 0.35f, ctr.y - knobR * 0.55f,
                                       Colour (0xff1c1814), ctr.x + knobR * 0.75f, ctr.y + knobR * 0.95f, true));
    g.fillEllipse (ctr.x - knobR, ctr.y - knobR, knobR * 2.0f, knobR * 2.0f);

    g.setColour (Colour (0xff70655a));
    g.drawEllipse (ctr.x - knobR, ctr.y - knobR, knobR * 2.0f, knobR * 2.0f, 1.3f);
    g.setColour (Colours::black.withAlpha (0.35f));
    g.drawEllipse (ctr.x - knobR * 0.78f, ctr.y - knobR * 0.78f, knobR * 1.56f, knobR * 1.56f, 1.0f);

    // indicador ámbar
    const auto p1 = ctr.getPointOnCircumference (knobR * 0.36f, angle);
    const auto p2 = ctr.getPointOnCircumference (knobR * 0.88f, angle);
    g.setColour (c::amber.withAlpha (0.25f));
    g.drawLine (Line<float> (p1, p2), 6.5f);
    g.setColour (c::amber);
    Path ind; ind.startNewSubPath (p1); ind.lineTo (p2);
    g.strokePath (ind, PathStrokeType (3.2f, PathStrokeType::curved, PathStrokeType::rounded));
}

void VelvetLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool hover, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const float cr = r.getHeight() * 0.5f;
    const bool on = b.getToggleState();

    if (on)
    {
        g.setGradientFill (ColourGradient (c::amber.brighter (0.15f), r.getX(), r.getY(),
                                           c::amber.darker (0.15f),   r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, cr);
        g.setColour (c::ink.withAlpha (0.55f));
    }
    else
    {
        g.setColour (c::ink.withAlpha (down ? 0.18f : (hover ? 0.09f : 0.0f)));
        g.fillRoundedRectangle (r, cr);
        g.setColour (c::ink.withAlpha (0.55f));
    }
    g.drawRoundedRectangle (r, cr, 1.2f);
}

void VelvetLookAndFeel::drawButtonText (Graphics& g, TextButton& b, bool, bool)
{
    const auto area = b.getLocalBounds().toFloat().reduced (7.0f, 0.0f);
    float size = 10.5f;
    GlyphArrangement ga;
    ga.addLineOfText (vlpFont (size, true), b.getButtonText(), 0.0f, 0.0f);
    const float tw = ga.getBoundingBox (0, -1, true).getWidth();
    if (tw > area.getWidth()) size = jmax (7.0f, size * area.getWidth() / tw);     // nunca se sale del botón

    g.setFont (vlpFont (size, true));
    g.setColour (b.getToggleState() ? Colour (0xff2b2118) : c::ink);
    g.drawText (b.getButtonText(), area, Justification::centred, false);
}

//==============================================================================
// Osciloscopio
//==============================================================================
void ScopeView::paint (Graphics& g)
{
    constexpr int N = VelvetLimiterProAudioProcessor::kScopeCols;
    const auto b = getLocalBounds().toFloat();

    // bisel + pantalla
    g.setColour (Colour (0xff0b0907));
    g.fillRoundedRectangle (b, 7.0f);
    const auto s = b.reduced (2.0f);
    g.setGradientFill (ColourGradient (c::screen.brighter (0.10f), s.getX(), s.getY(),
                                       c::screen.darker (0.40f),   s.getX(), s.getBottom(), false));
    g.fillRoundedRectangle (s, 5.0f);
    g.setColour (c::screenLight.withAlpha (0.07f));
    g.drawRoundedRectangle (s, 5.0f, 1.0f);

    // zona de trazado (márgenes para escalas de dB y tiempo)
    const auto plot = Rectangle<float> (s.getX() + 28.0f, s.getY() + 6.0f, s.getWidth() - 28.0f - 30.0f, s.getHeight() - 6.0f - 16.0f);
    const float cy = plot.getCentreY(), halfH = plot.getHeight() * 0.5f;
    constexpr float ampFull = 1.15f;
    auto ampY = [&] (float a) { return cy - (a / ampFull) * halfH; };
    const float dx = plot.getWidth() / (float) (N - 1);

    // rejilla discreta: marcas de dB (amplitud) y de tiempo (1 s = 50 columnas)
    g.setFont (vlpFont (8.5f));
    for (int db : { 0, -3, -6, -12, -24 })
    {
        const float a = Decibels::decibelsToGain ((float) db);
        const bool major = (db == 0 || db == -6 || db == -12);
        g.setColour (c::screenLight.withAlpha (major ? 0.085f : 0.045f));
        g.fillRect (plot.getX(), ampY (a) - 0.25f, plot.getWidth(), 0.5f);
        g.fillRect (plot.getX(), cy + (cy - ampY (a)) - 0.25f, plot.getWidth(), 0.5f);
        if (major)
        {
            g.setColour (c::screenLight.withAlpha (0.42f));
            g.drawText (String (db), Rectangle<float> (s.getX() + 2.0f, ampY (a) - 6.0f, 24.0f, 12.0f), Justification::centredRight, false);
        }
    }
    g.setColour (c::screenLight.withAlpha (0.16f));
    g.fillRect (plot.getX(), cy - 0.25f, plot.getWidth(), 0.5f);
    for (int sec = 0; sec <= 5; ++sec)
    {
        const float x = plot.getRight() - (float) (sec * 50) * dx;
        if (x < plot.getX() - 1.0f) break;
        g.setColour (c::screenLight.withAlpha (0.055f));
        g.fillRect (x - 0.25f, plot.getY(), 0.5f, plot.getHeight());
        g.setColour (c::screenLight.withAlpha (0.38f));
        g.drawText (sec == 0 ? "0 s" : "-" + String (sec) + " s", Rectangle<float> (x - 16.0f, plot.getBottom() + 2.0f, 32.0f, 11.0f), Justification::centred, false);
    }

    // curvas suaves por puntos medios (quadraticTo): sin dientes de sierra
    auto smooth = [] (Path& p, const std::vector<Point<float>>& v, bool newSub)
    {
        if (newSub) p.startNewSubPath (v.front()); else p.lineTo (v.front());
        for (size_t i = 1; i + 1 < v.size(); ++i) p.quadraticTo (v[i], (v[i] + v[i + 1]) * 0.5f);
        p.lineTo (v.back());
    };

    const int w0 = proc.scopeWrite.load (std::memory_order_acquire);
    auto points = [&] (std::atomic<float>* arr, float sign)
    {
        std::vector<Point<float>> v; v.reserve (N);
        for (int k = 0; k < N; ++k)
        {
            const float a = jmin (ampFull, arr[(w0 + k) % N].load (std::memory_order_relaxed));
            v.push_back ({ plot.getX() + (float) k * dx, cy - sign * (a / ampFull) * halfH });
        }
        return v;
    };

    {
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (plot.expanded (0.0f, 1.0f).toNearestInt());

        auto inTop = points (proc.scopeIn, 1.0f), inBot = points (proc.scopeIn, -1.0f);
        auto ouTop = points (proc.scopeOut, 1.0f), ouBot = points (proc.scopeOut, -1.0f);

        // entrada: solo trazo fino y tenue
        Path pin; smooth (pin, inTop, true); smooth (pin, inBot, true);
        g.setColour (c::screenLight.withAlpha (0.30f));
        g.strokePath (pin, PathStrokeType (0.8f));

        // salida: relleno tenue + contorno fino y preciso
        Path fill; smooth (fill, ouTop, true);
        std::reverse (ouBot.begin(), ouBot.end());
        smooth (fill, ouBot, false);
        fill.closeSubPath();
        g.setColour (c::screenLight.withAlpha (0.20f));
        g.fillPath (fill);

        Path lt, lb; smooth (lt, ouTop, true); smooth (lb, ouBot, true);
        g.setColour (c::screenLight.withAlpha (0.92f));
        g.strokePath (lt, PathStrokeType (1.0f, PathStrokeType::curved, PathStrokeType::rounded));
        g.strokePath (lb, PathStrokeType (1.0f, PathStrokeType::curved, PathStrokeType::rounded));
    }

    // línea de ceiling
    {
        const float lin = Decibels::decibelsToGain (ceilDb), yT = ampY (lin), yB = cy + (cy - yT);
        const float dash[] { 4.0f, 3.5f };
        g.setColour (c::amber.withAlpha (0.50f));
        g.drawDashedLine (Line<float> (plot.getX(), yT, plot.getRight(), yT), dash, 2, 0.9f);
        g.drawDashedLine (Line<float> (plot.getX(), yB, plot.getRight(), yB), dash, 2, 0.9f);
        g.setFont (vlpFont (9.0f, true));
        g.setColour (c::amber.withAlpha (0.85f));
        g.drawText ("CEIL " + String (ceilDb, 1) + " dBTP", Rectangle<float> (plot.getX() + 6.0f, yT + 2.0f, 100.0f, 11.0f), Justification::centredLeft, false);
    }

    // curva ámbar de reducción de ganancia (0 .. -18 dB), suave, con degradado y brillo sutil
    {
        const float top = plot.getY(), span = plot.getHeight() * 0.60f;
        std::vector<Point<float>> v; v.reserve (N);
        for (int k = 0; k < N; ++k)
        {
            const float gr = jlimit (0.0f, 18.0f, proc.scopeGr[(w0 + k) % N].load (std::memory_order_relaxed));
            v.push_back ({ plot.getX() + (float) k * dx, top + (gr / 18.0f) * span });
        }
        Path line; smooth (line, v, true);
        Path fill (line);
        fill.lineTo (plot.getRight(), top); fill.lineTo (plot.getX(), top); fill.closeSubPath();

        g.setGradientFill (ColourGradient (c::amber.withAlpha (0.36f), 0.0f, top,
                                           c::amber.withAlpha (0.02f), 0.0f, top + span, false));
        g.fillPath (fill);
        g.setColour (c::amber.withAlpha (0.14f));
        g.strokePath (line, PathStrokeType (4.0f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour (c::amber);
        g.strokePath (line, PathStrokeType (1.5f, PathStrokeType::curved, PathStrokeType::rounded));

        g.setFont (vlpFont (8.5f));
        for (int db : { 0, 6, 12, 18 })
        {
            const float y = top + ((float) db / 18.0f) * span;
            g.setColour (c::amber.withAlpha (0.35f));
            g.fillRect (plot.getRight(), y - 0.25f, 3.0f, 0.5f);
            g.setColour (c::amber.withAlpha (0.65f));
            g.drawText (db == 0 ? "0" : String (-db), Rectangle<float> (plot.getRight() + 4.0f, y - 6.0f, 24.0f, 12.0f), Justification::centredLeft, false);
        }
    }

    // lectura de GR
    {
        const auto r = Rectangle<float> (plot.getX() + 8.0f, plot.getBottom() - 24.0f, 120.0f, 18.0f);
        g.setColour (Colours::black.withAlpha (0.55f));
        g.fillRoundedRectangle (r, 9.0f);
        g.setColour (c::amber);
        g.setFont (vlpFont (11.0f, true));
        g.drawText ("GR  -" + String (grNow, 1) + " dB", r, Justification::centred, false);
    }
}

//==============================================================================
// Barras de nivel Output / dBTP / LUFS
//==============================================================================
void MeterView::paint (Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    g.setColour (Colour (0xff0b0907));
    g.fillRoundedRectangle (b, 7.0f);
    const auto s = b.reduced (2.0f);
    g.setGradientFill (ColourGradient (c::screen.brighter (0.09f), s.getX(), s.getY(),
                                       c::screen.darker (0.35f),   s.getX(), s.getBottom(), false));
    g.fillRoundedRectangle (s, 5.0f);

    constexpr float lo = -36.0f, hi = 0.0f;
    const float barTop = s.getY() + 24.0f, barBot = s.getBottom() - 44.0f, barH = barBot - barTop;
    auto yOf = [&] (float db) { return barBot - jlimit (0.0f, 1.0f, (db - lo) / (hi - lo)) * barH; };

    // columnas: escala | OUT (2 barras) | dBTP | LUFS
    const float wScale = 22.0f, wOut = 36.0f, wTp = 30.0f, wLufs = 30.0f;
    const float gap = (s.getWidth() - 12.0f - wScale - wOut - wTp - wLufs) / 3.0f;
    const float xScale = s.getX() + 6.0f, xOut = xScale + wScale + gap * 0.5f, xTp = xOut + wOut + gap, xLufs = xTp + wTp + gap;

    auto drawBar = [&] (float x, float w, float value, float hold, bool gradient)
    {
        const auto track = Rectangle<float> (x, barTop, w, barH);
        g.setColour (Colour (0xff0f0d0a));
        g.fillRoundedRectangle (track, 3.0f);
        g.setColour (c::screenLight.withAlpha (0.10f));
        g.drawRoundedRectangle (track, 3.0f, 1.0f);

        const float y = yOf (value);
        if (y < barBot - 0.5f)
        {
            Graphics::ScopedSaveState st (g);
            g.reduceClipRegion (Rectangle<float> (x, y, w, barBot - y).toNearestInt());
            if (gradient)
            {
                ColourGradient cg (Colour (0xffc9472c), 0.0f, barTop, Colour (0xff86a05a), 0.0f, barBot, false);
                cg.addColour (0.08, Colour (0xffe6a23c));
                cg.addColour (0.35, Colour (0xffc9b24a));
                g.setGradientFill (cg);
            }
            else
                g.setColour (c::amber);
            g.fillRoundedRectangle (track.reduced (1.5f, 0.0f), 2.0f);
        }
        if (hold > lo)
        {
            g.setColour (c::screenLight);
            g.fillRect (x, yOf (hold) - 0.75f, w, 1.5f);
        }
    };

    g.setFont (vlpFont (9.0f));
    for (int db = 0; db >= -30; db -= 6)
    {
        const float y = yOf ((float) db);
        g.setColour (c::screenLight.withAlpha (0.12f));
        g.drawHorizontalLine ((int) y, xOut - 2.0f, xLufs + wLufs + 2.0f);
        g.setColour (c::screenLight.withAlpha (0.55f));
        g.drawText (String (db), Rectangle<float> (xScale - 4.0f, y - 6.0f, wScale, 12.0f), Justification::centredRight, false);
    }

    drawBar (xOut,                    wOut * 0.5f - 1.5f, data.outL, data.outHold, true);
    drawBar (xOut + wOut * 0.5f + 1.5f, wOut * 0.5f - 1.5f, data.outR, data.outHold, true);
    drawBar (xTp,   wTp,   data.tp,    data.tpHold, true);
    drawBar (xLufs, wLufs, data.lufsS, data.lufsI,  false);

    // rótulos
    auto text = [&] (const String& t, float cx, float y, float size, bool bold, Colour col, float width = 58.0f)
    {
        g.setFont (vlpFont (size, bold));
        g.setColour (col);
        g.drawText (t, Rectangle<float> (cx - width * 0.5f, y, width, 14.0f), Justification::centred, false);
    };
    auto fmt = [] (float v) { return v <= -99.0f ? String ("--") : String (v, 1); };

    const float cOut = xOut + wOut * 0.5f, cTp = xTp + wTp * 0.5f, cLufs = xLufs + wLufs * 0.5f;
    const Colour lab = c::screenLight.withAlpha (0.75f);
    text ("OUTPUT", cOut,  s.getY() + 6.0f, 9.5f, true, lab);
    text ("dBTP",   cTp,   s.getY() + 6.0f, 9.5f, true, lab);
    text ("LUFS-S", cLufs, s.getY() + 6.0f, 9.5f, true, lab);

    const float v1 = barBot + 4.0f, v2 = barBot + 20.0f;
    text (fmt (data.outHold), cOut,  v1, 11.5f, true, c::screenLight);
    text (fmt (data.tpHold),  cTp,   v1, 11.5f, true, data.tpHold > 0.0f ? Colour (0xffe0553a) : c::screenLight);
    text (fmt (data.lufsS),   cLufs, v1, 11.5f, true, c::amber);
    text ("PEAK", cOut, v2, 8.5f, false, lab);
    text ("HOLD", cTp,  v2, 8.5f, false, lab);
    text ("INT " + fmt (data.lufsI), cLufs, v2, 9.0f, true, lab, 60.0f);
}

//==============================================================================
// Grupo de pastillas ligado a un parámetro de tipo Choice
//==============================================================================
PillGroup::PillGroup (RangedAudioParameter& p, const StringArray& names)
    : attachment (p, [this] (float v) { setSelected ((int) std::lround (v)); }, nullptr)
{
    for (int i = 0; i < names.size(); ++i)
    {
        auto* b = buttons.add (new TextButton (names[i].toUpperCase()));
        b->onClick = [this, i] { attachment.setValueAsCompleteGesture ((float) i); };
        addAndMakeVisible (b);
    }
    attachment.sendInitialUpdate();
}

void PillGroup::setSelected (int idx)
{
    for (int i = 0; i < buttons.size(); ++i)
        buttons[i]->setToggleState (i == idx, dontSendNotification);
}

void PillGroup::resized()
{
    const int n = buttons.size(), gap = 4;
    std::vector<float> wt;
    float sum = 0.0f;
    for (auto* btn : buttons)
    {
        GlyphArrangement ga;
        ga.addLineOfText (vlpFont (10.5f, true), btn->getButtonText(), 0.0f, 0.0f);
        wt.push_back (ga.getBoundingBox (0, -1, true).getWidth() + 22.0f);     // texto + padding
        sum += wt.back();
    }
    const float scale = (float) (getWidth() - gap * (n - 1)) / jmax (1.0f, sum);
    float x = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        const float w = wt[(size_t) i] * scale;
        buttons[i]->setBounds (roundToInt (x), 0, roundToInt (x + w) - roundToInt (x), getHeight());
        x += w + (float) gap;
    }
}

//==============================================================================
// Editor
//==============================================================================
VelvetLimiterProAudioProcessorEditor::VelvetLimiterProAudioProcessorEditor (VelvetLimiterProAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p), scope (p),
      stylePills (*p.apvts.getParameter (vlp::ids::style), StringArray { "Transparent", "Punchy", "Warm", "Aggressive" }),
      osPills    (*p.apvts.getParameter (vlp::ids::oversampling), StringArray { "1x", "4x", "8x" })
{
    setLookAndFeel (&laf);
    setSize (820, 440);
    setResizable (false, false);

    addAndMakeVisible (scope);
    addAndMakeVisible (meters);
    meters.onClick = [this] { proc.resetMeters(); };

    addKnob (kGain,    vlp::ids::gain,        "GAIN");
    addKnob (kLook,    vlp::ids::lookahead,   "LOOKAHEAD");
    addKnob (kAttack,  vlp::ids::attack,      "ATTACK");
    addKnob (kRelease, vlp::ids::release,     "RELEASE");
    addKnob (kCeil,    vlp::ids::ceiling,     "CEILING");
    addKnob (kLinkT,   vlp::ids::linkTrans,   "TRANSIENT LINK");
    addKnob (kLinkR,   vlp::ids::linkRelease, "RELEASE LINK");

    addAndMakeVisible (stylePills);
    addAndMakeVisible (osPills);

    deltaButton.setClickingTogglesState (true);
    addAndMakeVisible (deltaButton);
    deltaAttachment = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, vlp::ids::delta, deltaButton);

    resetButton.onClick = [this] { proc.resetMeters(); };
    addAndMakeVisible (resetButton);

    startTimerHz (30);
}

VelvetLimiterProAudioProcessorEditor::~VelvetLimiterProAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void VelvetLimiterProAudioProcessorEditor::addKnob (Knob& k, const char* id, const String& title)
{
    k.title = title;
    auto& sl = k.slider;
    sl.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    sl.setTextBoxStyle (Slider::TextBoxBelow, false, 96, 22);
    sl.setMouseDragSensitivity (200);
    sl.setColour (Slider::textBoxTextColourId,       c::ink);
    sl.setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    sl.setColour (Slider::textBoxOutlineColourId,    Colours::transparentBlack);
    addAndMakeVisible (sl);

    k.attachment = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, sl);
    if (auto* prm = proc.apvts.getParameter (id))
        sl.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
}

void VelvetLimiterProAudioProcessorEditor::paint (Graphics& g)
{
    namespace L = vlp::layout;
    g.setGradientFill (ColourGradient (c::cream.brighter (0.03f), 0.0f, 0.0f,
                                       c::cream.darker (0.04f), 0.0f, (float) getHeight(), false));
    g.fillAll();

    // tornillos de chasis
    for (auto pt : { Point<float> (8.0f, 8.0f), Point<float> (812.0f, 8.0f), Point<float> (8.0f, 432.0f), Point<float> (812.0f, 432.0f) })
    {
        g.setColour (c::ink.withAlpha (0.18f));
        g.fillEllipse (pt.x - 2.5f, pt.y - 2.5f, 5.0f, 5.0f);
        g.setColour (c::ink.withAlpha (0.35f));
        g.drawLine (pt.x - 1.8f, pt.y + 1.0f, pt.x + 1.8f, pt.y - 1.0f, 0.8f);
    }

    // cabecera (margen 20 px)
    g.setColour (c::ink);
    g.setFont (vlpFont (19.0f, true));
    g.drawText ("VELVET LIMITER PRO", L::margin + 2, 8, 250, 26, Justification::centredLeft, false);
    g.setColour (c::muted);
    g.setFont (vlpFont (11.0f, true));
    g.drawText ("VELVET SUITE  |  by Vidal", 276, 8, 200, 26, Justification::centredLeft, false);
    g.drawText ("TRUE PEAK MASTERING LIMITER", L::W - L::margin - 260, 8, 260, 26, Justification::centredRight, false);

    // títulos de perillas
    g.setFont (vlpFont (10.5f, true));
    g.setColour (c::ink);
    for (int i = 0; i < L::knobCols; ++i)
        g.drawText (knobs[i]->title, L::margin + 1 + i * L::knobColW, 228, L::knobColW, 16, Justification::centred, false);

    // franja inferior: grupos enmarcados con título sobre el borde
    g.setColour (c::ink.withAlpha (0.22f));
    g.drawHorizontalLine (L::stripLineY, (float) L::margin, (float) (L::W - L::margin));

    auto group = [&] (Rectangle<int> r, const String& caption)
    {
        const float tw = 9.0f + (float) caption.length() * 6.4f;
        const auto cap = Rectangle<float> ((float) r.getX() + 12.0f, (float) r.getY() - 7.0f, tw, 14.0f);
        {
            Graphics::ScopedSaveState ss (g);
            g.excludeClipRegion (cap.toNearestInt());
            g.setColour (c::ink.withAlpha (0.42f));
            g.drawRoundedRectangle (r.toFloat(), 9.0f, 1.2f);
        }
        g.setColour (c::ink);
        g.setFont (vlpFont (9.0f, true));
        g.drawText (caption, cap, Justification::centred, false);
    };
    group (L::styleBox, "STYLE");
    group (L::osBox,    "OVERSAMPLING");
}

void VelvetLimiterProAudioProcessorEditor::resized()
{
    namespace L = vlp::layout;
    scope.setBounds  (L::scope);
    meters.setBounds (L::meters);

    for (int i = 0; i < L::knobCols; ++i)
        knobs[i]->slider.setBounds (L::margin + 1 + i * L::knobColW + 5, L::knobsY, 101, L::knobsH);

    stylePills.setBounds (L::styleBox.reduced (10, 6));
    osPills.setBounds    (L::osBox.reduced (10, 6));
    deltaButton.setBounds (L::deltaBtn);
    resetButton.setBounds (L::resetBtn);
}

void VelvetLimiterProAudioProcessorEditor::timerCallback()
{
    constexpr float dt = 1.0f / 30.0f;

    const float oL = proc.meterOutL.exchange (-100.0f), oR = proc.meterOutR.exchange (-100.0f);
    const float tp = proc.meterTp.exchange (-100.0f),   gr = proc.meterGr.exchange (0.0f);

    md.outL = jmax (oL, md.outL - 40.0f * dt);
    md.outR = jmax (oR, md.outR - 40.0f * dt);
    md.tp   = jmax (tp, md.tp   - 40.0f * dt);
    grDisp  = jmax (gr, grDisp  - 14.0f * dt);

    // peak hold del Output: 1.5 s y luego cae
    const float pk = jmax (oL, oR);
    if (pk >= outHoldL) { outHoldL = pk; holdFrames = 45; }
    else if (holdFrames > 0) --holdFrames;
    else outHoldL = jmax (-100.0f, outHoldL - 20.0f * dt);

    md.outHold = outHoldL;
    md.tpHold  = proc.tpHold.load();
    md.lufsS   = proc.loudness.getShortTerm();
    md.lufsI   = proc.loudness.getIntegrated();

    meters.setData (md);
    scope.setReadout (grDisp, proc.apvts.getRawParameterValue (vlp::ids::ceiling)->load());
    scope.repaint();
    meters.repaint();
}
