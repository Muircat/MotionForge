#pragma once
#include "PluginProcessor.h"

namespace mf
{
namespace ui
{
    const juce::Colour bg       { 0xff121418 };
    const juce::Colour panel    { 0xff1a1d23 };
    const juce::Colour panel2   { 0xff21252c };
    const juce::Colour line     { 0xff2c313a };
    const juce::Colour text     { 0xffd9dee7 };
    const juce::Colour textDim  { 0xff8a93a3 };

    inline juce::Font font (float h, bool bold = false)
    {
        return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain));
    }
}

// ---------------------------------------------------------------------------------------------
class LnF : public juce::LookAndFeel_V4
{
public:
    LnF();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return ui::font (13.0f); }
    juce::Font getTextButtonFont (juce::TextButton&, int) override { return ui::font (12.5f); }
    juce::Font getLabelFont (juce::Label& l) override { return l.getFont(); }
    juce::Font getPopupMenuFont() override { return ui::font (14.0f); }
};

// ---------------------------------------------------------------------------------------------
struct Knob : juce::Component
{
    Knob (juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& name, juce::Colour c);
    void resized() override;
    juce::Slider slider;
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};

struct Combo : juce::Component
{
    Combo (juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& name);
    void resized() override;
    juce::ComboBox box;
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> att;
};

// ---------------------------------------------------------------------------------------------
class WaveEditor : public juce::Component, private juce::Timer
{
public:
    explicit WaveEditor (Processor& p);
    void setTarget (int slot, int band);
    int getSlot() const { return slotIdx; }
    int getBand() const { return bandIdx; }

    int grid = 8;
    bool snap = true;
    bool drawMode = false;
    std::function<void()> onBeginEdit; // called before any change, for undo

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { hoverPoint = hoverHandle = -1; repaint(); }

private:
    void timerCallback() override { repaint(); }
    juce::Rectangle<float> plot() const { return getLocalBounds().toFloat().reduced (12.0f, 12.0f); }
    juce::Point<float> toScreen (float x, float y) const;
    float toX (float px) const;
    float toY (float py) const;
    int hitPoint (juce::Point<float>) const;
    int hitHandle (juce::Point<float>) const;
    juce::Point<float> handlePos (int seg) const;
    bool segmentHasHandle (int seg) const;
    void push();

    Processor& proc;
    int slotIdx = 0, bandIdx = 0;
    CurvePoints pts;
    void paintSteps (juce::Point<float> pos);
    enum class Drag { None, Point, Tension, Draw } drag = Drag::None;
    std::vector<float> stepVals;
    int lastStep = -1;
    float lastStepY = 0;
    int dragIndex = -1;
    float startTension = 0, startY = 0;
    int hoverPoint = -1, hoverHandle = -1;
};

// ---------------------------------------------------------------------------------------------
class ModulePanel : public juce::Component, private juce::Timer
{
public:
    ModulePanel (Processor& p, int slot);
    void resized() override;
    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;
    Knob* addKnob (const char* id, const juce::String& name);
    Combo* addCombo (const char* id, const juce::String& name);

    Processor& proc;
    int slot;
    juce::Colour colour;
    juce::OwnedArray<juce::Component> owned;
    std::vector<juce::Component*> row1, row2; // row1 = essentials, row2 = advanced
    juce::TextButton advBtn;
    juce::Component* timeMs = nullptr;
    bool shownAdvanced = false;
public:
    static inline bool showAdvanced = false;
    std::function<void()> onAdvancedToggled;
private:
    Combo* mode {}, *rate {}, *source {}, *bands {};
    Knob* hz {}, *atk {}, *rel {}, *egain {}, *xlo {}, *xhi {}, *amt[kMaxBands] {};
    int lastState = -1;
};

// ---------------------------------------------------------------------------------------------
class PowerButton : public juce::ToggleButton
{
public:
    explicit PowerButton (juce::Colour c) : colour (c) {}
    void paintButton (juce::Graphics&, bool over, bool down) override;
    juce::Colour colour;
};

class ModuleRow : public juce::Component
{
public:
    ModuleRow (Processor& p, int slot);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override { if (onSelect) onSelect (slot); }

    const int slot;
    bool selected = false;
    std::function<void (int)> onSelect;
    std::function<void (int, int)> onMove;

private:
    Processor& proc;
    PowerButton power;
    juce::TextButton up { juce::CharPointer_UTF8 ("\xe2\x96\xb2") }, down { juce::CharPointer_UTF8 ("\xe2\x96\xbc") };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> att;
};

// ---------------------------------------------------------------------------------------------
class Editor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Editor (Processor&);
    ~Editor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void selectModule (int slot);
    void selectBand (int b);
    void modifyCurve (std::function<void (CurvePoints&)> fn);
    void pushUndo (std::vector<std::pair<int, int>> targets);
    void applyHistory (bool isUndo);
    void refreshPresetList();
    void loadPresetById (int id);
    void stepPreset (int delta);
    void savePreset();

    struct Snapshot { std::vector<std::tuple<int, int, CurvePoints>> items; };
    std::vector<Snapshot> undoStack, redoStack;
    juce::Array<juce::File> userPresets;
    std::unique_ptr<juce::FileChooser> chooser;
    static juce::File presetFolder();
    juce::TooltipWindow tooltips { this, 600 };
    juce::TextButton prevBtn { "<" }, nextBtn { ">" }, saveBtn { "Save" };
    juce::ToggleButton clipBtn { "Soft Clip" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> clipAtt;
    juce::ToggleButton drawBtn { "Draw" };
    juce::TextButton undoBtn { "Undo" }, redoBtn { "Redo" }, diceBtn { "Dice" };

    Processor& proc;
    LnF lnf;

    juce::ComboBox presetBox;
    juce::OwnedArray<juce::Component> globals;
    juce::OwnedArray<ModuleRow> rows;
    juce::OwnedArray<ModulePanel> panels;

    WaveEditor wave;
    juce::TextButton bandBtn[kMaxBands];
    juce::ComboBox shapeBox, gridBox;
    juce::ToggleButton snapBtn { "Snap" };
    juce::TextButton invertBtn { "Invert" }, flipBtn { "Mirror" }, copyBtn { "Copy" }, pasteBtn { "Paste" }, allBandsBtn { "To all bands" };

    int selected = 0, band = 0;
    int lastBands = -1, lastCounter = -1;
    std::array<int, kNumModules> lastOrder {};
    CurvePoints clipboard;
    juce::Rectangle<int> headerArea, rackArea, titleArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Editor)
};
} // namespace mf
