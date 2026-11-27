#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "Effects.h"

namespace vox
{
// Paleta BACKSTAGE: negro profundo + rojo medio fuerte
namespace colours
{
    const juce::Colour bg0       { 0xff07070a };
    const juce::Colour bg1       { 0xff0e0e12 };
    const juce::Colour panel     { 0xff141419 };
    const juce::Colour panelHi   { 0xff1d1d23 };
    const juce::Colour edge      { 0xff2a2a32 };
    const juce::Colour screen    { 0xff050507 };
    const juce::Colour text      { 0xffececf1 };
    const juce::Colour textDim   { 0xff85858f };
    const juce::Colour red       { 0xffee2a3c };
    const juce::Colour redDeep   { 0xff9c0f22 };
    const juce::Colour coral     { 0xffff5a3d };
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
    void setDragFile (const juce::File& f);

    juce::Range<int> getSelection() const { return selection; }
    void clearSelection() { selection = {}; repaint(); }
    void setSelection (juce::Range<int> r) { selection = r; repaint(); }

    juce::String emptyText;
    float cornerRadius = 16.0f;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

private:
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
    juce::File dragFile;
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
    void loadAudioFile (const juce::File& file);
    void timerCallback() override;
    void selectPreset (int index);
    void applyEffect();
    void updateRecordButton();
    void setWetOnly (bool wet);
    void updateModeButtons();

    VoxFXProcessor& proc;
    vox::LookAndFeel lnf;

    juce::TextButton recordButton, clearButton, prevButton { "<" }, nextButton { ">" };
    juce::TextButton applyButton, playButton, revealButton, fullButton, wetButton;
    juce::ToggleButton snapToggle;
    juce::ComboBox presetBox;
    juce::Slider intensity;
    juce::Label bpmLabel, descLabel, infoLabel, dragHint;

    vox::WaveformView sourceView { vox::WaveformView::Mode::Select };
    vox::WaveformView resultView { vox::WaveformView::Mode::Drag };

    juce::AudioBuffer<float> lastRender;
    bool hasRendered = false;
    juce::File lastFile;
    double lastSampleRate = 0.0;

    juce::Rectangle<int> header, screenFrame, cardKnob, cardApply, cardResult, lcdArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VoxFXEditor)
};
