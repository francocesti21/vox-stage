#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "Effects.h"

namespace vox
{
// Paleta BACKSTAGE: negro profundo + rojo medio fuerte
namespace colours
{
    // BACKSTAGE: negro + naranja
    const juce::Colour bg0       { 0xff080706 };
    const juce::Colour bg1       { 0xff0f0d0c };
    const juce::Colour panel     { 0xff161312 };
    const juce::Colour panelHi   { 0xff201c1a };
    const juce::Colour edge      { 0xff2e2926 };
    const juce::Colour screen    { 0xff060505 };
    const juce::Colour text      { 0xfff3eeea };
    const juce::Colour textDim   { 0xff8f8580 };
    const juce::Colour red       { 0xfff2470f };   // naranja BACKSTAGE (acento principal)
    const juce::Colour redDeep   { 0xffa02a06 };
    const juce::Colour coral     { 0xffff8a3d };
}

class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    LookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                               bool highlighted, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool highlighted, bool down) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getPopupMenuFont() override;
};

// Muestra una onda. En modo Select se elige la frase arrastrando;
// en modo Drag la onda completa se arrastra como archivo WAV hacia FL Studio.
class WaveformView : public juce::Component
{
public:
    enum class Mode { Select, Drag };
    explicit WaveformView (Mode m);

    void setSource (const juce::AudioBuffer<float>* buffer, double sampleRate);
    void update (int numValidSamples);
    void setBpm (double b);
    void setSnap (bool s) { snap = s; }
    void setLeadIn (int samples) { leadIn = samples; repaint(); }
    void setPlayPosition (int sample);

    juce::Range<int> getSelection() const { return selection; }
    void clearSelection() { selection = {}; repaint(); }
    void setSelection (juce::Range<int> r) { selection = r; repaint(); }

    std::function<void()> onSelectionWillChange;   // antes de tocar la selección (para deshacer)
    std::function<void()> onSelectionChanged;      // al soltar el mouse
    std::function<juce::File()> fileForDrag;       // modo Drag: el WAV que se arrastra a FL

    juce::String emptyText;
    float cornerRadius = 12.0f;

    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

private:
    enum class Grab { None, New, Start, End };
    Grab edgeAt (float x) const;
    int xToSample (float x) const;
    float sampleToX (int s) const;
    int snapSample (int s) const;

    Mode mode;
    const juce::AudioBuffer<float>* source = nullptr;
    double sampleRate = 48000.0, bpm = 120.0;
    int length = 0;
    static constexpr int binSize = 64;
    std::vector<float> bins;
    float maxBin = 0.0f;
    bool snap = false;
    juce::Range<int> selection;
    int dragAnchor = 0, leadIn = 0, playPos = -1;
    Grab grab = Grab::None;
    bool dragging = false;
};
} // namespace vox

class VoxFXEditor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    explicit VoxFXEditor (VoxFXProcessor&);
    ~VoxFXEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int x, int y) override;

private:
    struct Snapshot { juce::Range<int> selection; int preset; float intensity, length; bool wetOnly; };

    void timerCallback() override;
    void loadAudioFile (const juce::File& file);
    void showPresetMenu();
    void showSizeMenu();
    void selectPreset (int index);
    void setWetOnly (bool wet);
    void updateControls();
    void updateRecordButton();
    void markDirty();
    void applyEffect();
    juce::File writeResultFile();

    Snapshot snapshot() const;
    void pushUndo();
    void undo();

    VoxFXProcessor& proc;
    vox::LookAndFeel lnf;

    juce::TextButton recordButton, clearButton, presetButton, undoButton, sizeButton, playButton, fullButton, wetButton;
    juce::ToggleButton snapToggle;
    juce::Slider intensity, lengthKnob;
    juce::Label infoLabel;

    vox::WaveformView sourceView { vox::WaveformView::Mode::Select };
    vox::WaveformView resultView { vox::WaveformView::Mode::Drag };

    juce::AudioBuffer<float> lastRender;
    bool hasRendered = false;
    int renderVersion = 0, writtenVersion = -1;
    juce::File lastFile;
    double lastSampleRate = 0.0;
    bool dirty = false;
    juce::uint32 dirtyAt = 0;
    VoxFXProcessor::RecordState lastRecordState = VoxFXProcessor::RecordState::Idle;
    std::vector<Snapshot> undoStack;

    juce::Rectangle<int> header, recCard, fxCard, resCard, intensityArea, lengthArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VoxFXEditor)
};
