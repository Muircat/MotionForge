#include "PluginEditor.h"

namespace mf
{
// =============================================================================================
// Look & feel
// =============================================================================================
LnF::LnF()
{
    setColour (juce::ResizableWindow::backgroundColourId, ui::bg);
    setColour (juce::Label::textColourId, ui::text);
    setColour (juce::ComboBox::backgroundColourId, ui::panel2);
    setColour (juce::ComboBox::outlineColourId, ui::line);
    setColour (juce::ComboBox::textColourId, ui::text);
    setColour (juce::ComboBox::arrowColourId, ui::textDim);
    setColour (juce::PopupMenu::backgroundColourId, ui::panel2);
    setColour (juce::PopupMenu::textColourId, ui::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, ui::line.brighter (0.3f));
    setColour (juce::TextButton::buttonColourId, ui::panel2);
    setColour (juce::TextButton::buttonOnColourId, ui::line.brighter (0.4f));
    setColour (juce::TextButton::textColourOffId, ui::text);
    setColour (juce::TextButton::textColourOnId, juce::Colours::white);
    setColour (juce::ToggleButton::textColourId, ui::text);
    setColour (juce::ToggleButton::tickColourId, ui::text);
    setColour (juce::ToggleButton::tickDisabledColourId, ui::textDim);
    setColour (juce::Slider::textBoxTextColourId, ui::text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::rotarySliderOutlineColourId, ui::line);
    setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::TextEditor::backgroundColourId, ui::panel2);
    setColour (juce::TextEditor::outlineColourId, ui::line);
    setColour (juce::TextEditor::textColourId, ui::text);
}

void LnF::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    const auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (3.0f);
    const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float ang = a0 + pos * (a1 - a0);
    const float lw = juce::jmax (2.5f, r * 0.16f);
    const auto fill = s.findColour (juce::Slider::rotarySliderFillColourId);
    const float alpha = s.isEnabled() ? 1.0f : 0.35f;

    juce::Path track;
    track.addCentredArc (c.x, c.y, r - lw * 0.5f, r - lw * 0.5f, 0, a0, a1, true);
    g.setColour (ui::line.withMultipliedAlpha (alpha));
    g.strokePath (track, juce::PathStrokeType (lw, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path val;
    val.addCentredArc (c.x, c.y, r - lw * 0.5f, r - lw * 0.5f, 0, a0, ang, true);
    g.setColour (fill.withMultipliedAlpha (alpha));
    g.strokePath (val, juce::PathStrokeType (lw, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setColour (ui::panel2.withMultipliedAlpha (alpha));
    g.fillEllipse (b.withSizeKeepingCentre (r * 1.25f, r * 1.25f));
    const juce::Point<float> tip (c.x + std::sin (ang) * r * 0.5f, c.y - std::cos (ang) * r * 0.5f);
    g.setColour (ui::text.withMultipliedAlpha (alpha));
    g.drawLine ({ c, tip }, 2.0f);
}

void LnF::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& base, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    auto col = b.getToggleState() ? b.findColour (juce::TextButton::buttonOnColourId) : base;
    if (down) col = col.brighter (0.2f);
    else if (over) col = col.brighter (0.08f);
    g.setColour (col);
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (ui::line);
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
}

void LnF::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (box.findColour (juce::ComboBox::backgroundColourId).withMultipliedAlpha (box.isEnabled() ? 1.0f : 0.5f));
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (ui::line);
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
    juce::Path arrow;
    const float ax = (float) w - 12.0f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3);
    g.setColour (ui::textDim);
    g.fillPath (arrow);
}

// =============================================================================================
// Knob / Combo cells
// =============================================================================================
Knob::Knob (juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& name, juce::Colour c)
{
    slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    slider.setColour (juce::Slider::textBoxTextColourId, ui::text);
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 74, 15);
    slider.setColour (juce::Slider::rotarySliderFillColourId, c);
    slider.setDoubleClickReturnValue (true, s.getParameter (id)->convertFrom0to1 (s.getParameter (id)->getDefaultValue()));
    label.setText (name, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (ui::font (11.5f));
    label.setColour (juce::Label::textColourId, ui::textDim);
    addAndMakeVisible (slider);
    addAndMakeVisible (label);
    att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (s, id, slider);
    slider.setNumDecimalPlacesToDisplay (1);
}

void Knob::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (14));
    slider.setBounds (r);
}

Combo::Combo (juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& name)
{
    if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (s.getParameter (id)))
        box.addItemList (p->choices, 1);
    label.setText (name, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (ui::font (11.5f));
    label.setColour (juce::Label::textColourId, ui::textDim);
    addAndMakeVisible (box);
    addAndMakeVisible (label);
    att = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (s, id, box);
}

void Combo::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (14));
    box.setBounds (r.withSizeKeepingCentre (r.getWidth() - 4, juce::jmin (24, r.getHeight())));
}

// =============================================================================================
// Wave editor
// =============================================================================================
WaveEditor::WaveEditor (Processor& p) : proc (p)
{
    pts = proc.getCurve (0, 0);
    startTimerHz (30);
}

void WaveEditor::setTarget (int slot, int band)
{
    slotIdx = slot; bandIdx = band;
    drag = Drag::None;
    pts = proc.getCurve (slot, band);
    repaint();
}

juce::Point<float> WaveEditor::toScreen (float x, float y) const
{
    auto r = plot();
    return { r.getX() + x * r.getWidth(), r.getBottom() - y * r.getHeight() };
}
float WaveEditor::toX (float px) const { auto r = plot(); return juce::jlimit (0.0f, 1.0f, (px - r.getX()) / r.getWidth()); }
float WaveEditor::toY (float py) const { auto r = plot(); return juce::jlimit (0.0f, 1.0f, (r.getBottom() - py) / r.getHeight()); }

int WaveEditor::hitPoint (juce::Point<float> p) const
{
    int best = -1; float bd = 9.0f;
    for (int i = 0; i < (int) pts.size(); ++i)
    {
        const float d = toScreen (pts[(size_t) i].x, pts[(size_t) i].y).getDistanceFrom (p);
        if (d < bd) { bd = d; best = i; }
    }
    return best;
}

bool WaveEditor::segmentHasHandle (int seg) const
{
    if (seg < 0 || seg + 1 >= (int) pts.size()) return false;
    const auto& a = pts[(size_t) seg]; const auto& b = pts[(size_t) seg + 1];
    return (b.x - a.x) > 0.015f && std::abs (b.y - a.y) > 0.02f;
}

juce::Point<float> WaveEditor::handlePos (int seg) const
{
    const auto& a = pts[(size_t) seg]; const auto& b = pts[(size_t) seg + 1];
    const float y = a.y + (b.y - a.y) * curve::shapeT (0.5f, a.tension);
    return toScreen (0.5f * (a.x + b.x), y);
}

int WaveEditor::hitHandle (juce::Point<float> p) const
{
    for (int i = 0; i + 1 < (int) pts.size(); ++i)
        if (segmentHasHandle (i) && handlePos (i).getDistanceFrom (p) < 8.0f) return i;
    return -1;
}

void WaveEditor::push() { proc.setCurve (slotIdx, bandIdx, pts); }

void WaveEditor::paint (juce::Graphics& g)
{
    if (drag == Drag::None) pts = proc.getCurve (slotIdx, bandIdx);
    auto& s = proc.slot (slotIdx);
    const auto col = moduleColour (slotIdx);
    const auto r = plot();
    const bool envMode = proc.apvts.getRawParameterValue (pid (slotIdx, "source"))->load() > 0.5f;

    g.setColour (ui::panel);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 6.0f);

    // grid
    for (int i = 0; i <= grid; ++i)
    {
        const float x = r.getX() + r.getWidth() * (float) i / (float) grid;
        g.setColour (i % 4 == 0 ? ui::line.brighter (0.15f) : ui::line);
        g.drawVerticalLine ((int) x, r.getY(), r.getBottom());
    }
    for (int i = 0; i <= 4; ++i)
    {
        g.setColour (ui::line);
        g.drawHorizontalLine ((int) (r.getY() + r.getHeight() * i / 4.0f), r.getX(), r.getRight());
    }

    // scope (audio before/after, folded onto one wave cycle)
    if (! envMode && s.active.load())
    {
        const float bw = r.getWidth() / (float) kScopeBins;
        for (int i = 0; i < kScopeBins; ++i)
        {
            const float a = std::pow (juce::jmin (1.0f, s.scopeIn[(size_t) i].load()), 0.6f);
            const float b = std::pow (juce::jmin (1.0f, s.scopeOut[(size_t) i].load()), 0.6f);
            const float x = r.getX() + i * bw;
            g.setColour (juce::Colours::white.withAlpha (0.07f));
            g.fillRect (x, r.getBottom() - a * r.getHeight(), bw + 0.5f, a * r.getHeight());
            g.setColour (col.withAlpha (0.22f));
            g.fillRect (x, r.getBottom() - b * r.getHeight(), bw + 0.5f, b * r.getHeight());
        }
    }

    // curve
    juce::Path path;
    path.startNewSubPath (toScreen (pts.front().x, pts.front().y));
    for (size_t i = 0; i + 1 < pts.size(); ++i)
    {
        const auto& a = pts[i]; const auto& b = pts[i + 1];
        const int steps = std::abs (a.tension) > 1.0e-3f ? 32 : 1;
        for (int k = 1; k <= steps; ++k)
        {
            const float t = (float) k / steps;
            path.lineTo (toScreen (a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * curve::shapeT (t, a.tension)));
        }
    }
    juce::Path fillP (path);
    fillP.lineTo (r.getRight(), r.getBottom());
    fillP.lineTo (r.getX(), r.getBottom());
    fillP.closeSubPath();
    g.setGradientFill (juce::ColourGradient (col.withAlpha (0.28f), 0, r.getY(), col.withAlpha (0.03f), 0, r.getBottom(), false));
    g.fillPath (fillP);
    g.setColour (col);
    g.strokePath (path, juce::PathStrokeType (2.2f));

    // tension handles
    for (int i = 0; i + 1 < (int) pts.size(); ++i)
        if (segmentHasHandle (i))
        {
            const auto hp = handlePos (i);
            g.setColour (i == hoverHandle ? juce::Colours::white : col.withAlpha (0.7f));
            g.drawEllipse (hp.x - 3.5f, hp.y - 3.5f, 7.0f, 7.0f, 1.3f);
        }

    // points
    for (int i = 0; i < (int) pts.size(); ++i)
    {
        const auto p = toScreen (pts[(size_t) i].x, pts[(size_t) i].y);
        const float rad = (i == hoverPoint || (drag == Drag::Point && i == dragIndex)) ? 6.0f : 4.5f;
        g.setColour (ui::bg);
        g.fillEllipse (p.x - rad, p.y - rad, rad * 2, rad * 2);
        g.setColour (juce::Colours::white);
        g.drawEllipse (p.x - rad, p.y - rad, rad * 2, rad * 2, 1.8f);
    }

    // playhead
    if (s.active.load())
    {
        const float xn = s.xNow.load();
        const float px = r.getX() + xn * r.getWidth();
        g.setColour (juce::Colours::white.withAlpha (0.35f));
        g.drawVerticalLine ((int) px, r.getY(), r.getBottom());
        const auto dot = toScreen (xn, curve::evalPoints (pts, xn));
        g.setColour (juce::Colours::white);
        g.fillEllipse (dot.x - 4, dot.y - 4, 8, 8);
    }

    g.setColour (ui::textDim);
    g.setFont (ui::font (11.0f));
    if (envMode)
    {
        g.drawText ("ENVELOPE MODE  -  x: input level (-48 dB to 0 dB)   y: modulation", r.reduced (6).toNearestInt(), juce::Justification::topLeft);
    }
    else
    {
        g.drawText (drawMode ? "DRAW MODE: click or drag to paint steps on the grid  (change Grid for finer steps)"
                             : "click: add point  |  drag: move  |  dbl/right-click: delete  |  drag ring: curve  |  shift: no snap",
                    r.reduced (6).toNearestInt(), juce::Justification::bottomRight);
    }
}

void WaveEditor::mouseMove (const juce::MouseEvent& e)
{
    const int hp = hitPoint (e.position), hh = hp < 0 ? hitHandle (e.position) : -1;
    if (hp != hoverPoint || hh != hoverHandle) { hoverPoint = hp; hoverHandle = hh; repaint(); }
    setMouseCursor (drawMode ? juce::MouseCursor::CrosshairCursor
                             : (hp >= 0 || hh >= 0 ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::CrosshairCursor));
}

void WaveEditor::paintSteps (juce::Point<float> pos)
{
    const int g = juce::jmax (1, grid);
    const int k = juce::jlimit (0, g - 1, (int) (toX (pos.x) * g));
    const float y = toY (pos.y);
    if (lastStep < 0) stepVals[(size_t) k] = y;
    else
    {
        // fill every step between the last and current position (fast drags)
        const int a = juce::jmin (lastStep, k), b = juce::jmax (lastStep, k);
        for (int j = a; j <= b; ++j)
        {
            const float t = b == a ? 1.0f : (float) (j - lastStep) / (float) (k - lastStep);
            stepVals[(size_t) j] = lastStepY + (y - lastStepY) * juce::jlimit (0.0f, 1.0f, t);
        }
    }
    lastStep = k; lastStepY = y;
    pts.clear();
    for (int j = 0; j < g; ++j)
    {
        pts.push_back ({ (float) j / g, stepVals[(size_t) j], 0 });
        pts.push_back ({ (float) (j + 1) / g, stepVals[(size_t) j], 0 });
    }
    push();
    repaint();
}

void WaveEditor::mouseDown (const juce::MouseEvent& e)
{
    pts = proc.getCurve (slotIdx, bandIdx);
    if (onBeginEdit) onBeginEdit();

    if (drawMode && ! e.mods.isPopupMenu())
    {
        const int g = juce::jmax (1, grid);
        stepVals.assign ((size_t) g, 0.0f);
        for (int j = 0; j < g; ++j) stepVals[(size_t) j] = curve::evalPoints (pts, ((float) j + 0.5f) / g);
        lastStep = -1;
        drag = Drag::Draw;
        paintSteps (e.position);
        return;
    }

    const int hp = hitPoint (e.position);
    const int hh = hp < 0 ? hitHandle (e.position) : -1;

    if (e.mods.isPopupMenu())
    {
        if (hp > 0 && hp < (int) pts.size() - 1) { pts.erase (pts.begin() + hp); push(); }
        else if (hh >= 0) { pts[(size_t) hh].tension = 0; push(); }
        hoverPoint = -1;
        repaint();
        return;
    }

    if (hp >= 0) { drag = Drag::Point; dragIndex = hp; return; }
    if (hh >= 0) { drag = Drag::Tension; dragIndex = hh; startTension = pts[(size_t) hh].tension; startY = e.position.y; return; }

    // add new point
    float x = toX (e.position.x), y = toY (e.position.y);
    if (snap && ! e.mods.isShiftDown()) x = std::round (x * grid) / (float) grid;
    size_t idx = 0;
    while (idx < pts.size() && pts[idx].x <= x) ++idx;
    if (idx == 0) idx = 1;
    if (idx >= pts.size()) idx = pts.size() - 1;
    pts.insert (pts.begin() + (long) idx, { x, y, 0.0f });
    drag = Drag::Point;
    dragIndex = (int) idx;
    push();
    repaint();
}

void WaveEditor::mouseDrag (const juce::MouseEvent& e)
{
    if (drag == Drag::Draw) { paintSteps (e.position); return; }
    if (drag == Drag::Point && dragIndex >= 0 && dragIndex < (int) pts.size())
    {
        auto& p = pts[(size_t) dragIndex];
        float x = toX (e.position.x), y = toY (e.position.y);
        if (snap && ! e.mods.isShiftDown())
        {
            x = std::round (x * grid) / (float) grid;
            if (y < 0.02f) y = 0; else if (y > 0.98f) y = 1;
        }
        const bool last = dragIndex == (int) pts.size() - 1;
        if (dragIndex == 0) x = 0.0f;
        else if (last) x = 1.0f;
        else x = juce::jlimit (pts[(size_t) dragIndex - 1].x, pts[(size_t) dragIndex + 1].x, x);
        p.x = x; p.y = y;
        push();
        repaint();
    }
    else if (drag == Drag::Tension && dragIndex >= 0 && dragIndex + 1 < (int) pts.size())
    {
        const auto& a = pts[(size_t) dragIndex];
        const auto& b = pts[(size_t) dragIndex + 1];
        const float dy = (startY - e.position.y) / 120.0f;
        const float sign = b.y < a.y ? 1.0f : -1.0f;
        pts[(size_t) dragIndex].tension = juce::jlimit (-1.0f, 1.0f, startTension + dy * sign);
        push();
        repaint();
    }
}

void WaveEditor::mouseUp (const juce::MouseEvent&) { drag = Drag::None; dragIndex = -1; }

void WaveEditor::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (drawMode) return;
    pts = proc.getCurve (slotIdx, bandIdx);
    if (onBeginEdit) onBeginEdit();
    const int hp = hitPoint (e.position);
    if (hp > 0 && hp < (int) pts.size() - 1) { pts.erase (pts.begin() + hp); push(); }
    else if (const int hh = hitHandle (e.position); hh >= 0) { pts[(size_t) hh].tension = 0; push(); }
    drag = Drag::None;
    repaint();
}

// =============================================================================================
// Module panel
// =============================================================================================
Knob* ModulePanel::addKnob (const char* id, const juce::String& name)
{
    auto* k = new Knob (proc.apvts, pid (slot, id), name, colour);
    k->slider.setTooltip (tipFor (slot, id));
    k->label.setTooltip (tipFor (slot, id));
    owned.add (k);
    addAndMakeVisible (k);
    return k;
}

Combo* ModulePanel::addCombo (const char* id, const juce::String& name)
{
    auto* c = new Combo (proc.apvts, pid (slot, id), name);
    c->box.setTooltip (tipFor (slot, id));
    c->label.setTooltip (tipFor (slot, id));
    owned.add (c);
    addAndMakeVisible (c);
    return c;
}

ModulePanel::ModulePanel (Processor& p, int s) : proc (p), slot (s), colour (moduleColour (s))
{
    // essentials
    mode = addCombo ("mode", "Rate Mode");
    rate = addCombo ("rate", "Rate");
    hz = addKnob ("hz", "Rate Hz");
    row1 = { mode, rate, hz };
    for (auto& spec : specificParams (s))
    {
        auto* c = spec.choices.empty() ? (juce::Component*) addKnob (spec.id, spec.name)
                                       : (juce::Component*) addCombo (spec.id, spec.name);
        if (s == Time && juce::String (spec.id) == "ms") timeMs = c;
        row1.push_back (c);
    }
    bands = addCombo ("bands", "Multiband");
    row1.push_back (bands);
    row1.push_back (addKnob ("mix", "Mix"));

    // advanced
    auto* phase = addKnob ("phase", "Phase");
    auto* smooth = addKnob ("smooth", "Smooth");
    source = addCombo ("source", "Source");
    atk = addKnob ("atk", "Attack");
    rel = addKnob ("rel", "Release");
    egain = addKnob ("egain", "Env Gain");
    xlo = addKnob ("xlo", "X-Over Lo");
    xhi = addKnob ("xhi", "X-Over Hi");
    static const char* bn[] = { "Low Amt", "Mid Amt", "High Amt" };
    for (int b = 0; b < kMaxBands; ++b) amt[b] = addKnob (("amt" + juce::String (b)).toRawUTF8(), bn[b]);
    row2 = { phase, smooth, source, atk, rel, egain, xlo, xhi, amt[0], amt[1], amt[2] };

    advBtn.setTooltip ("Show or hide phase, smoothing, envelope follower and multiband controls");
    advBtn.onClick = [this]
    {
        showAdvanced = ! showAdvanced;
        if (onAdvancedToggled) onAdvancedToggled();
    };
    addAndMakeVisible (advBtn);

    startTimerHz (10);
}

void ModulePanel::paint (juce::Graphics& g)
{
    g.setColour (ui::panel);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 6.0f);
    g.setColour (colour.withAlpha (0.6f));
    g.fillRect (0, 0, 3, getHeight());
    if (shownAdvanced)
    {
        g.setColour (ui::line);
        g.drawHorizontalLine (getHeight() / 2, 10.0f, (float) getWidth() - 130.0f);
    }
}

void ModulePanel::timerCallback()
{
    const int m = (int) proc.apvts.getRawParameterValue (pid (slot, "mode"))->load();
    const bool env = proc.apvts.getRawParameterValue (pid (slot, "source"))->load() > 0.5f;
    const bool multi = proc.apvts.getRawParameterValue (pid (slot, "bands"))->load() > 0.5f;
    const bool msUnit = slot == Time && proc.apvts.getRawParameterValue (pid (slot, "unit"))->load() < 0.5f;
    const int state = (m == ModeHz ? 1 : 0) | (env ? 2 : 0) | (multi ? 4 : 0) | (showAdvanced ? 8 : 0) | (msUnit ? 16 : 0);
    if (state == lastState) return;
    lastState = state;
    shownAdvanced = showAdvanced;
    rate->setVisible (m != ModeHz);
    hz->setVisible (m == ModeHz);
    for (auto* c : row2) c->setVisible (shownAdvanced);
    for (auto* c : { (juce::Component*) atk, (juce::Component*) rel, (juce::Component*) egain })
    {
        c->setEnabled (env); c->setAlpha (env ? 1.0f : 0.35f);
    }
    for (auto* c : { (juce::Component*) xlo, (juce::Component*) xhi, (juce::Component*) amt[1], (juce::Component*) amt[2] })
    {
        c->setEnabled (multi); c->setAlpha (multi ? 1.0f : 0.35f);
    }
    amt[0]->label.setText (multi ? "Low Amt" : "Amount", juce::dontSendNotification);
    if (timeMs != nullptr) { timeMs->setEnabled (msUnit); timeMs->setAlpha (msUnit ? 1.0f : 0.35f); }
    advBtn.setButtonText (shownAdvanced ? "Fewer controls" : "More controls");
    resized();
    repaint();
}

void ModulePanel::resized()
{
    auto r = getLocalBounds().reduced (10, 6);
    advBtn.setBounds (getWidth() - 122, 6, 112, 22);
    auto layoutRow = [] (juce::Rectangle<int> area, const std::vector<juce::Component*>& items, float maxUnit)
    {
        std::vector<juce::Component*> vis;
        for (auto* c : items) if (c->isVisible()) vis.push_back (c);
        if (vis.empty()) return;
        float total = 0;
        for (auto* c : vis) total += dynamic_cast<Combo*> (c) ? 1.5f : 1.0f;
        const float unit = juce::jmin (maxUnit, (float) area.getWidth() / total);
        float x = (float) area.getX();
        for (auto* c : vis)
        {
            const bool combo = dynamic_cast<Combo*> (c) != nullptr;
            const float w = unit * (combo ? 1.5f : 1.0f);
            if (combo)
                c->setBounds (juce::Rectangle<int> ((int) x, area.getCentreY() - 24, (int) w, 42));
            else
                c->setBounds (juce::Rectangle<int> ((int) x, area.getY(), (int) w, area.getHeight()));
            x += w;
        }
    };
    r.removeFromRight (124);
    if (shownAdvanced)
    {
        const int h = r.getHeight() / 2;
        layoutRow (r.removeFromTop (h).reduced (0, 2), row1, 84.0f);
        layoutRow (r.reduced (0, 2), row2, 84.0f);
    }
    else
    {
        layoutRow (r.withSizeKeepingCentre (r.getWidth(), juce::jmin (r.getHeight(), 120)), row1, 104.0f);
    }
}

// =============================================================================================
// Rack rows
// =============================================================================================
void PowerButton::paintButton (juce::Graphics& g, bool over, bool)
{
    auto r = getLocalBounds().toFloat().reduced (3.0f);
    const bool on = getToggleState();
    g.setColour (on ? colour : ui::line.brighter (over ? 0.3f : 0.1f));
    g.fillEllipse (r);
    g.setColour (on ? ui::bg : ui::textDim);
    const auto c = r.getCentre();
    const float rad = r.getWidth() * 0.27f;
    juce::Path p;
    p.addCentredArc (c.x, c.y, rad, rad, 0, 0.7f, juce::MathConstants<float>::twoPi - 0.7f, true);
    g.strokePath (p, juce::PathStrokeType (1.6f));
    g.drawLine (c.x, c.y - rad - 1.5f, c.x, c.y - 0.5f, 1.6f);
}

ModuleRow::ModuleRow (Processor& p, int s) : slot (s), proc (p), power (moduleColour (s))
{
    addAndMakeVisible (power);
    addAndMakeVisible (up);
    addAndMakeVisible (down);
    att = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, pid (s, "on"), power);
    up.onClick = [this] { if (onMove) onMove (slot, -1); };
    down.onClick = [this] { if (onMove) onMove (slot, 1); };
    up.setTooltip ("Move earlier in the chain");
    down.setTooltip ("Move later in the chain");
}

void ModuleRow::resized()
{
    auto r = getLocalBounds().reduced (6, 5);
    power.setBounds (r.removeFromLeft (r.getHeight()));
    down.setBounds (r.removeFromRight (22).reduced (0, 3));
    r.removeFromRight (2);
    up.setBounds (r.removeFromRight (22).reduced (0, 3));
}

void ModuleRow::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (2.0f, 2.0f);
    const auto col = moduleColour (slot);
    g.setColour (selected ? ui::panel2.brighter (0.08f) : ui::panel);
    g.fillRoundedRectangle (r, 5.0f);
    if (selected)
    {
        g.setColour (col);
        g.drawRoundedRectangle (r, 5.0f, 1.5f);
    }
    auto& s = proc.slot (slot);
    const bool on = s.on->load() > 0.5f;
    auto tr = getLocalBounds().reduced (6, 5);
    tr.removeFromLeft (tr.getHeight() + 8);
    tr.removeFromRight (50);
    g.setColour (on ? ui::text : ui::textDim);
    g.setFont (ui::font (14.0f, true));
    g.drawText (moduleName (slot), tr, juce::Justification::centredLeft);

    // activity meter
    if (s.active.load())
    {
        const float v = s.modNow[0].load();
        auto mr = juce::Rectangle<float> ((float) tr.getRight() - 30.0f, (float) tr.getCentreY() - 3.0f, 26.0f, 6.0f);
        g.setColour (ui::line);
        g.fillRoundedRectangle (mr, 3.0f);
        g.setColour (col);
        g.fillRoundedRectangle (mr.withWidth (juce::jmax (2.0f, mr.getWidth() * v)), 3.0f);
    }
}

// =============================================================================================
// Editor
// =============================================================================================
Editor::Editor (Processor& p) : AudioProcessorEditor (p), proc (p), wave (p)
{
    setLookAndFeel (&lnf);

    // ---------------- presets ----------------
    presetBox.setTooltip ("Factory and user presets. Use < > to step through them.");
    presetBox.onChange = [this] { if (presetBox.getSelectedId() > 0) loadPresetById (presetBox.getSelectedId()); };
    prevBtn.onClick = [this] { stepPreset (-1); };
    nextBtn.onClick = [this] { stepPreset (1); };
    saveBtn.onClick = [this] { savePreset(); };
    saveBtn.setTooltip ("Save the current sound as a user preset (Documents/MotionForge/Presets)");
    for (auto* c : std::initializer_list<juce::Component*> { &presetBox, &prevBtn, &nextBtn, &saveBtn }) addAndMakeVisible (c);
    refreshPresetList();

    const auto gcol = juce::Colour (0xffcfd8dc);
    auto addG = [this] (juce::Component* c) { globals.add (c); addAndMakeVisible (c); };
    auto* in = new Knob (proc.apvts, gid::in, "Input", gcol);          in->slider.setTooltip ("Input gain");
    auto* out = new Knob (proc.apvts, gid::out, "Output", gcol);       out->slider.setTooltip ("Output gain");
    auto* mix = new Knob (proc.apvts, gid::mix, "Mix", gcol);          mix->slider.setTooltip ("Dry/wet for the whole plugin");
    auto* thr = new Knob (proc.apvts, gid::trigThr, "Trig Thresh", gcol); thr->slider.setTooltip ("How loud a hit must be to restart waves in Audio Trig mode");
    auto* det = new Combo (proc.apvts, gid::detSrc, "Detector");       det->box.setTooltip ("What Audio Trig and Envelope listen to: this track, or the sidechain input");
    auto* trg = new Combo (proc.apvts, gid::retrig, "Trigger");        trg->box.setTooltip ("Loop: the wave keeps cycling after a trigger. One-shot: it plays once and holds.");
    for (auto* c : std::initializer_list<juce::Component*> { in, out, mix, thr, det, trg }) addG (c);
    clipAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, gid::clip, clipBtn);
    clipBtn.setTooltip ("Gentle limiter on the output so feedback, drive or noise can't blow your speakers");
    addAndMakeVisible (clipBtn);

    // ---------------- rack + panels ----------------
    for (int s = 0; s < kNumModules; ++s)
    {
        auto* row = rows.add (new ModuleRow (proc, s));
        row->onSelect = [this] (int sl) { selectModule (sl); };
        row->onMove = [this] (int sl, int delta)
        {
            for (int pos = 0; pos < kNumModules; ++pos)
                if (proc.orderAt (pos) == sl) { proc.moveModule (pos, delta); break; }
            resized();
        };
        addAndMakeVisible (row);

        auto* panel = panels.add (new ModulePanel (proc, s));
        panel->onAdvancedToggled = [this] { for (auto* pn : panels) pn->repaint(); };
        addChildComponent (panel);
    }

    // ---------------- wave editor + toolbar ----------------
    addAndMakeVisible (wave);
    wave.onBeginEdit = [this] { pushUndo ({ { selected, band } }); };

    static const char* bn[] = { "Low", "Mid", "High" };
    for (int b = 0; b < kMaxBands; ++b)
    {
        bandBtn[b].setButtonText (bn[b]);
        bandBtn[b].setTooltip ("Edit the wave for this band");
        bandBtn[b].onClick = [this, b] { selectBand (b); };
        addAndMakeVisible (bandBtn[b]);
    }

    shapeBox.setTextWhenNothingSelected ("Load shape...");
    shapeBox.setTooltip ("Replace the wave with a ready-made shape");
    shapeBox.addItemList (curve::presetNames(), 1);
    shapeBox.onChange = [this]
    {
        if (shapeBox.getSelectedId() > 0)
        {
            const auto name = shapeBox.getText();
            pushUndo ({ { selected, band } });
            proc.setCurve (selected, band, curve::makePreset (name));
            shapeBox.setSelectedId (0, juce::dontSendNotification);
        }
    };
    addAndMakeVisible (shapeBox);

    for (int gsz : { 2, 3, 4, 6, 8, 12, 16, 24, 32 }) gridBox.addItem ("Grid " + juce::String (gsz), gsz);
    gridBox.setSelectedId (16, juce::dontSendNotification);
    wave.grid = 16;
    gridBox.setTooltip ("Grid divisions for snapping and Draw mode");
    gridBox.onChange = [this] { wave.grid = juce::jmax (1, gridBox.getSelectedId()); wave.repaint(); };
    addAndMakeVisible (gridBox);

    snapBtn.setToggleState (true, juce::dontSendNotification);
    snapBtn.setTooltip ("Snap points to the grid (hold Shift to place freely)");
    snapBtn.onClick = [this] { wave.snap = snapBtn.getToggleState(); };
    addAndMakeVisible (snapBtn);

    drawBtn.setTooltip ("Paint the wave as steps: quick way to make gates, stutters and rhythms");
    drawBtn.onClick = [this] { wave.drawMode = drawBtn.getToggleState(); wave.repaint(); };
    addAndMakeVisible (drawBtn);

    invertBtn.setTooltip ("Flip the wave upside down");
    invertBtn.onClick = [this] { modifyCurve ([] (CurvePoints& cp) { for (auto& c : cp) { c.y = 1.0f - c.y; } }); };
    flipBtn.setTooltip ("Reverse the wave left to right");
    flipBtn.onClick = [this]
    {
        modifyCurve ([] (CurvePoints& cp)
        {
            CurvePoints o;
            for (int i = (int) cp.size() - 1; i >= 0; --i)
            {
                CurvePoint c = cp[(size_t) i];
                c.x = 1.0f - c.x;
                c.tension = i > 0 ? -cp[(size_t) i - 1].tension : 0.0f;
                o.push_back (c);
            }
            cp = o;
        });
    };
    copyBtn.setTooltip ("Copy this wave (paste into any module or band)");
    copyBtn.onClick = [this] { clipboard = proc.getCurve (selected, band); };
    pasteBtn.setTooltip ("Paste the copied wave here");
    pasteBtn.onClick = [this] { if (! clipboard.empty()) { pushUndo ({ { selected, band } }); proc.setCurve (selected, band, clipboard); } };
    allBandsBtn.setButtonText ("All bands");
    allBandsBtn.setTooltip ("Copy this band's wave to all three bands");
    allBandsBtn.onClick = [this]
    {
        pushUndo ({ { selected, 0 }, { selected, 1 }, { selected, 2 } });
        const auto c = proc.getCurve (selected, band);
        for (int b = 0; b < kMaxBands; ++b) proc.setCurve (selected, b, c);
    };
    undoBtn.setTooltip ("Undo the last wave edit");
    undoBtn.onClick = [this] { applyHistory (true); };
    redoBtn.setTooltip ("Redo");
    redoBtn.onClick = [this] { applyHistory (false); };
    diceBtn.setTooltip ("Randomise this module: new wave, rate and settings (undoable for the wave)");
    diceBtn.onClick = [this]
    {
        pushUndo ({ { selected, 0 }, { selected, 1 }, { selected, 2 } });
        proc.randomizeModule (selected);
    };
    for (auto* b : { &invertBtn, &flipBtn, &copyBtn, &pasteBtn, &allBandsBtn, &undoBtn, &redoBtn, &diceBtn }) addAndMakeVisible (b);

    selectModule (0);
    setResizable (true, true);
    setResizeLimits (1160, 700, 1900, 1200);
    setSize (1200, 760);
    startTimerHz (20);
}

Editor::~Editor() { setLookAndFeel (nullptr); }

// ---------------- presets ----------------
juce::File Editor::presetFolder()
{
    auto f = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("MotionForge").getChildFile ("Presets");
    f.createDirectory();
    return f;
}

void Editor::refreshPresetList()
{
    presetBox.clear (juce::dontSendNotification);
    juce::String cat;
    const auto& fp = factoryPresets();
    for (size_t i = 0; i < fp.size(); ++i)
    {
        if (cat != fp[i].category) { cat = fp[i].category; presetBox.addSectionHeading (cat); }
        presetBox.addItem (fp[i].name, (int) i + 1);
    }
    userPresets.clear();
    for (auto& f : presetFolder().findChildFiles (juce::File::findFiles, false, "*.mfpreset"))
        userPresets.add (f);
    std::sort (userPresets.begin(), userPresets.end(), [] (const juce::File& a, const juce::File& b)
               { return a.getFileName().compareIgnoreCase (b.getFileName()) < 0; });
    if (! userPresets.isEmpty())
    {
        presetBox.addSectionHeading ("User");
        for (int i = 0; i < userPresets.size(); ++i) presetBox.addItem (userPresets[i].getFileNameWithoutExtension(), 1000 + i);
    }
    presetBox.setText (proc.presetName, juce::dontSendNotification);
}

void Editor::loadPresetById (int id)
{
    if (id >= 1000)
    {
        const auto f = userPresets[id - 1000];
        if (auto xml = juce::XmlDocument::parse (f))
        {
            proc.loadStateXml (*xml);
            proc.presetName = f.getFileNameWithoutExtension();
        }
    }
    else if (id >= 1) proc.setCurrentProgram (id - 1);
    undoStack.clear(); redoStack.clear();
    presetBox.setText (proc.presetName, juce::dontSendNotification);
    selectModule (selected);
}

void Editor::stepPreset (int delta)
{
    std::vector<int> ids;
    for (int i = 0; i < (int) factoryPresets().size(); ++i) ids.push_back (i + 1);
    for (int i = 0; i < userPresets.size(); ++i) ids.push_back (1000 + i);
    int cur = 0;
    for (int i = 0; i < (int) ids.size(); ++i)
        if (presetBox.getItemText (presetBox.indexOfItemId (ids[(size_t) i])) == proc.presetName) { cur = i; break; }
    const int n = (int) ids.size();
    loadPresetById (ids[(size_t) (((cur + delta) % n + n) % n)]);
}

void Editor::savePreset()
{
    chooser = std::make_unique<juce::FileChooser> ("Save preset", presetFolder().getChildFile (proc.presetName + ".mfpreset"), "*.mfpreset");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
                          [this] (const juce::FileChooser& fc)
                          {
                              auto f = fc.getResult();
                              if (f == juce::File()) return;
                              f = f.withFileExtension ("mfpreset");
                              proc.presetName = f.getFileNameWithoutExtension();
                              if (auto xml = proc.createStateXml()) xml->writeTo (f);
                              refreshPresetList();
                          });
}

// ---------------- undo ----------------
void Editor::pushUndo (std::vector<std::pair<int, int>> targets)
{
    Snapshot snap;
    for (auto& [s, b] : targets) snap.items.emplace_back (s, b, proc.getCurve (s, b));
    undoStack.push_back (std::move (snap));
    if (undoStack.size() > 100) undoStack.erase (undoStack.begin());
    redoStack.clear();
}

void Editor::applyHistory (bool isUndo)
{
    auto& from = isUndo ? undoStack : redoStack;
    auto& to = isUndo ? redoStack : undoStack;
    if (from.empty()) return;
    Snapshot snap = std::move (from.back());
    from.pop_back();
    Snapshot opposite;
    for (auto& [s, b, pts] : snap.items)
    {
        opposite.items.emplace_back (s, b, proc.getCurve (s, b));
        proc.setCurve (s, b, pts);
    }
    to.push_back (std::move (opposite));
    if (! snap.items.empty()) selectModule (std::get<0> (snap.items.front()));
    wave.setTarget (selected, band);
}

void Editor::selectModule (int s)
{
    selected = s;
    for (auto* r : rows) { r->selected = r->slot == s; r->repaint(); }
    for (int i = 0; i < panels.size(); ++i) panels[i]->setVisible (i == s);
    if (band >= proc.numBands (s)) band = 0;
    selectBand (band);
    repaint();
}

void Editor::selectBand (int b)
{
    band = juce::jlimit (0, proc.numBands (selected) - 1, b);
    for (int i = 0; i < kMaxBands; ++i) bandBtn[i].setToggleState (i == band, juce::dontSendNotification);
    wave.setTarget (selected, band);
}

void Editor::modifyCurve (std::function<void (CurvePoints&)> fn)
{
    pushUndo ({ { selected, band } });
    auto c = proc.getCurve (selected, band);
    fn (c);
    proc.setCurve (selected, band, c);
}

void Editor::timerCallback()
{
    const int nb = proc.numBands (selected);
    if (nb != lastBands)
    {
        lastBands = nb;
        for (auto& b : bandBtn) b.setVisible (nb == 3);
        allBandsBtn.setVisible (nb == 3);
        if (band >= nb) selectBand (0);
        resized();
    }
    bool orderChanged = false;
    for (int i = 0; i < kNumModules; ++i)
        if (proc.orderAt (i) != lastOrder[(size_t) i]) orderChanged = true;
    if (orderChanged) resized();

    const int cnt = proc.curveEditCounter.load();
    if (cnt != lastCounter)
    {
        lastCounter = cnt;
        presetBox.setText (proc.presetName, juce::dontSendNotification);
        wave.setTarget (selected, band);
    }
    undoBtn.setEnabled (! undoStack.empty());
    redoBtn.setEnabled (! redoStack.empty());
    for (auto* r : rows) r->repaint();
}

void Editor::paint (juce::Graphics& g)
{
    g.fillAll (ui::bg);
    g.setColour (ui::panel);
    g.fillRect (headerArea);
    g.setColour (ui::line);
    g.drawHorizontalLine (headerArea.getBottom(), 0, (float) getWidth());

    auto t = headerArea.reduced (16, 0);
    g.setColour (ui::text);
    g.setFont (ui::font (22.0f, true));
    g.drawText ("MOTIONFORGE", t.removeFromLeft (180), juce::Justification::centredLeft);

    g.setColour (ui::textDim);
    g.setFont (ui::font (11.0f, true));
    g.drawText ("SIGNAL CHAIN  (top to bottom)", rackArea.withHeight (20).translated (4, -22), juce::Justification::centredLeft);

    const auto col = moduleColour (selected);
    auto ta = titleArea;
    g.setColour (col);
    g.setFont (ui::font (18.0f, true));
    g.drawText (juce::String (moduleName (selected)) + " Shaper", ta.removeFromLeft (170), juce::Justification::centredLeft);
    g.setColour (ui::textDim);
    g.setFont (ui::font (13.0f));
    g.drawText (moduleBlurb (selected), ta, juce::Justification::centredLeft);
}

void Editor::resized()
{
    auto r = getLocalBounds();
    headerArea = r.removeFromTop (70);
    {
        auto h = headerArea.reduced (12, 6);
        h.removeFromLeft (184);
        auto pc = h.removeFromLeft (26 + 4 + 220 + 4 + 26 + 6 + 52).withSizeKeepingCentre (26 + 4 + 220 + 4 + 26 + 6 + 52, 28);
        prevBtn.setBounds (pc.removeFromLeft (26)); pc.removeFromLeft (4);
        presetBox.setBounds (pc.removeFromLeft (220)); pc.removeFromLeft (4);
        nextBtn.setBounds (pc.removeFromLeft (26)); pc.removeFromLeft (6);
        saveBtn.setBounds (pc.removeFromLeft (52));
        h.removeFromLeft (16);
        for (auto* c : globals)
        {
            const bool combo = dynamic_cast<Combo*> (c) != nullptr;
            auto cell = h.removeFromLeft (combo ? 112 : 66);
            c->setBounds (combo ? cell.withSizeKeepingCentre (cell.getWidth(), 44) : cell);
        }
        clipBtn.setBounds (h.removeFromLeft (96).withSizeKeepingCentre (96, 24));
    }

    r.reduce (12, 12);
    rackArea = r.removeFromLeft (220);
    rackArea.removeFromTop (24);
    {
        auto rr = rackArea;
        const int rh = juce::jmin (48, rr.getHeight() / kNumModules);
        for (int pos = 0; pos < kNumModules; ++pos)
        {
            const int s = proc.orderAt (pos);
            lastOrder[(size_t) pos] = s;
            rows[s]->setBounds (rr.removeFromTop (rh));
        }
    }
    r.removeFromLeft (12);

    titleArea = r.removeFromTop (30);
    auto tb = r.removeFromTop (34).reduced (0, 3);
    auto place = [&tb] (juce::Component& c, int w) { c.setBounds (tb.removeFromLeft (w)); tb.removeFromLeft (4); };
    if (lastBands == 3)
    {
        for (auto& b : bandBtn) place (b, 46);
        tb.removeFromLeft (6);
    }
    place (shapeBox, 128); place (gridBox, 80); place (snapBtn, 58); place (drawBtn, 58);
    place (invertBtn, 54); place (flipBtn, 56); place (copyBtn, 46); place (pasteBtn, 48);
    place (undoBtn, 48); place (redoBtn, 46); place (diceBtn, 46);
    if (lastBands == 3) place (allBandsBtn, 74);

    auto panelArea = r.removeFromBottom (196);
    for (auto* p : panels) p->setBounds (panelArea);
    r.removeFromBottom (10);
    wave.setBounds (r);
}
} // namespace mf
