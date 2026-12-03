#include "PluginEditor.h"

namespace
{
juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }

juce::Font font (float size, bool bold = false, float kerning = 0.0f)
{
    return juce::Font (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain).withKerningFactor (kerning));
}

// Panel con relieve, como los módulos de la referencia
void drawPanel (juce::Graphics& g, juce::Rectangle<float> r, float radius)
{
    using namespace vox::colours;
    juce::Path p;
    p.addRoundedRectangle (r, radius);
    juce::DropShadow (juce::Colours::black.withAlpha (0.6f), 18, { 0, 6 }).drawForPath (g, p);
    g.setGradientFill (juce::ColourGradient (panelHi, r.getX(), r.getY(), panel, r.getX(), r.getBottom(), false));
    g.fillPath (p);
    g.setColour (juce::Colours::white.withAlpha (0.07f));
    g.drawRoundedRectangle (r.reduced (0.5f), radius, 1.0f);
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.drawRoundedRectangle (r.expanded (0.5f), radius + 0.5f, 1.0f);
}

void drawCardTitle (juce::Graphics& g, juce::Rectangle<int> card, const juce::String& title)
{
    g.setColour (vox::colours::text);
    g.setFont (font (15.0f, true, 0.06f));
    g.drawText (title, card.getX() + 18, card.getY() + 12, card.getWidth() - 36, 22, juce::Justification::centredLeft);
}

} // namespace

namespace vox
{
//==============================================================================
LookAndFeel::LookAndFeel()
{
    using namespace colours;
    setColour (juce::PopupMenu::backgroundColourId, panelHi);
    setColour (juce::PopupMenu::textColourId, text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, red.withAlpha (0.85f));
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour (juce::ComboBox::textColourId, text);
    setColour (juce::Label::textColourId, text);
    setColour (juce::ToggleButton::textColourId, textDim);
}

void LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                    float startAngle, float endAngle, juce::Slider&)
{
    using namespace colours;
    const auto bounds = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (6.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto c = bounds.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);

    // arco de valor
    const float arcR = radius - 2.0f;
    juce::Path track, value;
    track.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
    value.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, startAngle, angle, true);
    g.setColour (juce::Colours::white.withAlpha (0.06f));
    g.strokePath (track, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    juce::DropShadow (red.withAlpha (0.8f), 10, {}).drawForPath (g, value);
    g.setColour (red);
    g.strokePath (value, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // cuerpo de la perilla
    const float knobR = radius - 12.0f;
    const auto knob = juce::Rectangle<float> (knobR * 2, knobR * 2).withCentre (c);
    juce::Path body;
    body.addEllipse (knob);
    juce::DropShadow (juce::Colours::black.withAlpha (0.8f), 16, { 0, 6 }).drawForPath (g, body);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2a2a31), c.x, knob.getY(), juce::Colour (0xff121216), c.x, knob.getBottom(), false));
    g.fillPath (body);
    g.setColour (juce::Colours::white.withAlpha (0.08f));
    g.drawEllipse (knob.reduced (0.5f), 1.0f);

    // indicador
    const auto p1 = c.getPointOnCircumference (knobR * 0.45f, angle);
    const auto p2 = c.getPointOnCircumference (knobR * 0.82f, angle);
    juce::Path line;
    line.startNewSubPath (p1);
    line.lineTo (p2);
    juce::DropShadow (red, 8, {}).drawForPath (g, line);
    g.setColour (red.brighter (0.2f));
    g.strokePath (line, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void LookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                                        bool highlighted, bool down)
{
    using namespace colours;
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const float radius = juce::jmin (r.getHeight() * 0.5f, 14.0f);
    const bool segment = (bool) b.getProperties()["segment"];
    const bool accent = (bool) b.getProperties()["accent"] || (b.getToggleState() && ! segment);
    juce::Path p;
    p.addRoundedRectangle (r, radius);

    if (segment && b.getToggleState())
    {
        g.setColour (red.withAlpha (0.16f));
        g.fillPath (p);
        g.setColour (red);
        g.drawRoundedRectangle (r.reduced (0.5f), radius, 1.4f);
    }
    else if (accent && b.isEnabled())
    {
        juce::DropShadow (red.withAlpha (highlighted ? 0.75f : 0.5f), 18, {}).drawForPath (g, p);
        g.setGradientFill (juce::ColourGradient (red.brighter (down ? 0.0f : 0.15f), r.getX(), r.getY(),
                                                 redDeep, r.getX(), r.getBottom(), false));
        g.fillPath (p);
        g.setColour (juce::Colours::white.withAlpha (0.2f));
        g.drawRoundedRectangle (r.reduced (0.5f), radius, 1.0f);
    }
    else
    {
        g.setGradientFill (juce::ColourGradient (panelHi.brighter (highlighted ? 0.12f : 0.04f), r.getX(), r.getY(),
                                                 panel, r.getX(), r.getBottom(), false));
        g.fillPath (p);
        g.setColour (juce::Colours::white.withAlpha (down ? 0.18f : 0.09f));
        g.drawRoundedRectangle (r.reduced (0.5f), radius, 1.0f);
    }
}

void LookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    const bool segment = (bool) b.getProperties()["segment"];
    const bool accent = (bool) b.getProperties()["accent"] || b.getToggleState();
    g.setColour (accent ? juce::Colours::white
                        : (b.isEnabled() && ! segment ? colours::text : colours::textDim.withAlpha (b.isEnabled() ? 1.0f : 0.45f)));
    const float size = juce::jlimit (11.0f, 16.0f, b.getHeight() * 0.38f);
    g.setFont (font (size, true, 0.04f));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (8, 2), juce::Justification::centred, 1);
}

void LookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool, bool)
{
    using namespace colours;
    const auto r = b.getLocalBounds().toFloat();
    const auto sw = juce::Rectangle<float> (30.0f, 16.0f).withCentre ({ r.getX() + 17.0f, r.getCentreY() });
    const bool on = b.getToggleState();
    g.setColour (on ? red : juce::Colour (0xff2b2b33));
    g.fillRoundedRectangle (sw, 8.0f);
    const auto dot = juce::Rectangle<float> (12.0f, 12.0f).withCentre ({ on ? sw.getRight() - 8.0f : sw.getX() + 8.0f, sw.getCentreY() });
    g.setColour (juce::Colours::white);
    g.fillEllipse (dot);
    g.setColour (on ? text : textDim);
    g.setFont (font (12.0f, true));
    g.drawText (b.getButtonText(), r.withTrimmedLeft (38.0f), juce::Justification::centredLeft);
}

void LookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&)
{
    using namespace colours;
    const auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (1.0f);
    g.setColour (screen);
    g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setColour (juce::Colours::white.withAlpha (0.12f));
    g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.2f);
}

juce::Font LookAndFeel::getComboBoxFont (juce::ComboBox&) { return font (14.0f, true, 0.02f); }
juce::Font LookAndFeel::getPopupMenuFont() { return font (14.0f); }

void LookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (box.getLocalBounds().reduced (14, 1));
    label.setFont (getComboBoxFont (box));
    label.setJustificationType (juce::Justification::centred);
}

//==============================================================================
WaveformView::WaveformView (Mode m) : mode (m) {}

void WaveformView::setSource (const juce::AudioBuffer<float>* buffer, double sr)
{
    source = buffer;
    sampleRate = sr;
    length = 0;
    bins.clear();
    maxBin = 0.0f;
    selection = {};
    playPos = -1;
    repaint();
}

void WaveformView::update (int numValid)
{
    if (source == nullptr) return;
    numValid = juce::jlimit (0, source->getNumSamples(), numValid);
    if (numValid == length) return;
    if (numValid < length)
    {
        bins.clear();
        maxBin = 0.0f;
        selection = {};
    }
    length = numValid;

    const int numBins = (length + binSize - 1) / binSize;
    const int from = juce::jmax (0, (int) bins.size() - 1);
    bins.resize ((size_t) numBins, 0.0f);
    for (int b = from; b < numBins; ++b)
    {
        const int start = b * binSize;
        const int len = juce::jmin (binSize, length - start);
        float peak = 0.0f;
        for (int ch = 0; ch < source->getNumChannels(); ++ch)
            peak = juce::jmax (peak, source->getMagnitude (ch, start, len));
        bins[(size_t) b] = peak;
        maxBin = juce::jmax (maxBin, peak);
    }
    repaint();
}

void WaveformView::setBpm (double b)
{
    if (std::abs (b - bpm) > 0.01) { bpm = b; repaint(); }
}

void WaveformView::setPlayPosition (int s)
{
    if (s != playPos) { playPos = s; repaint(); }
}

int WaveformView::xToSample (float x) const
{
    return juce::jlimit (0, length, (int) std::round ((double) x / juce::jmax (1, getWidth()) * length));
}

float WaveformView::sampleToX (int s) const
{
    return length > 0 ? (float) ((double) s / length * getWidth()) : 0.0f;
}

int WaveformView::snapSample (int s) const
{
    if (! snap || bpm <= 0.0) return s;
    const double grid = 60.0 / bpm * sampleRate / 4.0; // semicorcheas
    return juce::jlimit (0, length, (int) (std::round (s / grid) * grid));
}

void WaveformView::paint (juce::Graphics& g)
{
    using namespace colours;
    const auto r = getLocalBounds().toFloat();
    juce::Path clip;
    clip.addRoundedRectangle (r, cornerRadius);
    g.reduceClipRegion (clip);
    g.setGradientFill (juce::ColourGradient (screen, 0, 0, juce::Colour (0xff0b0b0f), 0, r.getBottom(), false));
    g.fillRect (r);

    if (length == 0)
    {
        g.setColour (textDim);
        g.setFont (font (mode == Mode::Select ? 12.5f : 11.0f));
        g.drawFittedText (emptyText, getLocalBounds().reduced (16), juce::Justification::centred, 3);
        return;
    }

    const float w = r.getWidth(), mid = r.getCentreY();

    // grilla de compases
    if (bpm > 0.0)
    {
        const double beat = 60.0 / bpm * sampleRate;
        const bool drawBeats = beat / length * w > 10.0;
        g.setFont (font (10.0f));
        for (int k = 0; k * beat < length; ++k)
        {
            const bool bar = (k % 4) == 0;
            if (! bar && ! drawBeats) continue;
            const float x = sampleToX ((int) (k * beat));
            g.setColour (juce::Colours::white.withAlpha (bar ? 0.09f : 0.035f));
            g.drawVerticalLine ((int) x, 0.0f, r.getBottom());
            if (bar && mode == Mode::Select)
            {
                g.setColour (textDim.withAlpha (0.8f));
                g.drawText (juce::String (k / 4 + 1), (int) x + 4, getHeight() - 18, 30, 14, juce::Justification::left);
            }
        }
    }

    // forma de onda con degradado y brillo
    const float scale = (r.getHeight() * 0.5f - 10.0f) / juce::jmax (0.02f, maxBin);
    juce::Path wave;
    std::vector<float> heights ((size_t) juce::jmax (1, (int) w) + 1);
    for (int x = 0; x <= (int) w; ++x)
    {
        const int b0 = juce::jmin ((int) bins.size() - 1, xToSample ((float) x) / binSize);
        const int b1 = juce::jmax (b0 + 1, juce::jmin ((int) bins.size(), xToSample ((float) x + 1.0f) / binSize));
        float peak = 0.0f;
        for (int b = b0; b < b1; ++b) peak = juce::jmax (peak, bins[(size_t) b]);
        heights[(size_t) x] = juce::jmax (0.5f, peak * scale);
    }
    wave.startNewSubPath (0.0f, mid);
    for (int x = 0; x <= (int) w; ++x) wave.lineTo ((float) x, mid - heights[(size_t) x]);
    for (int x = (int) w; x >= 0; --x) wave.lineTo ((float) x, mid + heights[(size_t) x]);
    wave.closeSubPath();

    juce::DropShadow (red.withAlpha (0.55f), 22, {}).drawForPath (g, wave);
    juce::ColourGradient grad (redDeep, 0.0f, mid, coral, w, mid, false);
    grad.addColour (0.5, red);
    g.setGradientFill (grad);
    g.fillPath (wave);
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.25f), 0.0f, mid,
                                             juce::Colours::transparentWhite, 0.0f, mid - r.getHeight() * 0.4f, true));
    g.fillPath (wave);

    // selección
    if (mode == Mode::Select && ! selection.isEmpty())
    {
        const float x0 = sampleToX (selection.getStart()), x1 = sampleToX (selection.getEnd());
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillRect (0.0f, 0.0f, x0, r.getHeight());
        g.fillRect (x1, 0.0f, w - x1, r.getHeight());
        g.setColour (juce::Colours::white.withAlpha (0.05f));
        g.fillRect (x0, 0.0f, x1 - x0, r.getHeight());
        g.setColour (juce::Colours::white.withAlpha (0.9f));
        g.drawVerticalLine ((int) x0, 0.0f, r.getBottom());
        g.drawVerticalLine ((int) x1, 0.0f, r.getBottom());
        g.fillRoundedRectangle (x0 - 4.0f, 8.0f, 8.0f, 18.0f, 3.0f);
        g.fillRoundedRectangle (x1 - 4.0f, 8.0f, 8.0f, 18.0f, 3.0f);
        const double secs = selection.getLength() / sampleRate;
        g.setFont (font (11.0f, true));
        g.drawText (juce::String (secs, 2) + " s", (int) x0 + 8, 8, 80, 16, juce::Justification::left);
    }

    // inicio de la frase original (para efectos que empiezan antes)
    if (leadIn > 0)
    {
        const float x = sampleToX (leadIn);
        const float dashes[] = { 4.0f, 4.0f };
        g.setColour (juce::Colours::white.withAlpha (0.8f));
        g.drawDashedLine ({ x, 0.0f, x, r.getBottom() }, dashes, 2, 1.0f);
        g.setFont (font (10.0f, true));
        g.drawText ("FRASE", (int) x + 4, 4, 50, 12, juce::Justification::left);
    }

    if (playPos >= 0)
    {
        g.setColour (juce::Colours::white);
        g.drawVerticalLine ((int) sampleToX (playPos), 0.0f, r.getBottom());
    }
}

WaveformView::Grab WaveformView::edgeAt (float x) const
{
    if (selection.isEmpty()) return Grab::New;
    if (std::abs (x - sampleToX (selection.getStart())) <= 7.0f) return Grab::Start;
    if (std::abs (x - sampleToX (selection.getEnd())) <= 7.0f) return Grab::End;
    return Grab::New;
}

void WaveformView::mouseMove (const juce::MouseEvent& e)
{
    if (mode != Mode::Select || length == 0) return;
    setMouseCursor (edgeAt ((float) e.x) == Grab::New ? juce::MouseCursor::IBeamCursor
                                                       : juce::MouseCursor::LeftRightResizeCursor);
}

void WaveformView::mouseDown (const juce::MouseEvent& e)
{
    if (mode != Mode::Select || length == 0) return;
    if (onSelectionWillChange) onSelectionWillChange();
    grab = edgeAt ((float) e.x);
    if (grab == Grab::New)
    {
        dragAnchor = snapSample (xToSample ((float) e.x));
        selection = { dragAnchor, dragAnchor };
    }
    repaint();
}

void WaveformView::mouseDrag (const juce::MouseEvent& e)
{
    if (mode == Mode::Drag)
    {
        if (! dragging && fileForDrag != nullptr && length > 0 && e.getDistanceFromDragStart() > 4)
        {
            const auto f = fileForDrag();
            if (! f.existsAsFile()) return;
            dragging = true;
            juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this,
                                                                        [this] { dragging = false; });
        }
        return;
    }
    if (length == 0 || grab == Grab::None) return;
    const int s = snapSample (xToSample ((float) juce::jlimit (0, getWidth(), e.x)));
    const int minLen = juce::jmax (1, (int) (0.02 * sampleRate));
    if (grab == Grab::Start)
        selection.setStart (juce::jmin (s, selection.getEnd() - minLen));
    else if (grab == Grab::End)
        selection.setEnd (juce::jmax (s, selection.getStart() + minLen));
    else
        selection = juce::Range<int>::between (dragAnchor, s);
    repaint();
}

void WaveformView::mouseUp (const juce::MouseEvent&)
{
    dragging = false;
    if (mode == Mode::Select && grab != Grab::None && onSelectionChanged) onSelectionChanged();
    grab = Grab::None;
}

void WaveformView::mouseDoubleClick (const juce::MouseEvent&)
{
    if (mode != Mode::Select || length == 0) return;
    if (onSelectionWillChange) onSelectionWillChange();
    selection = { 0, length };
    repaint();
    if (onSelectionChanged) onSelectionChanged();
}
} // namespace vox

//==============================================================================
namespace
{
constexpr int baseW = 344, baseH = 502; // vertical y angosto (margen inferior = laterales, 14 px)


juce::String presetLabel (const VoxFXProcessor& p)
{
    return (p.presetChosen ? u8 (voxfx::getPresets()[(size_t) p.presetIndex].name) : juce::String ("PRESETS")) + u8 ("  ▾");
}
} // namespace

VoxFXEditor::VoxFXEditor (VoxFXProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);

    recordButton.onClick = [this]
    {
        if (proc.getRecordState() == VoxFXProcessor::RecordState::Idle)
        {
            sourceView.clearSelection();
            proc.setArmed (true);
        }
        else
            proc.setArmed (false);
        updateRecordButton();
    };
    clearButton.setButtonText ("LIMPIAR");
    clearButton.onClick = [this] { proc.clearCapture(); sourceView.clearSelection(); undoStack.clear(); updateControls(); };
    snapToggle.setButtonText (u8 ("GRILLA"));
    snapToggle.onClick = [this] { sourceView.setSnap (snapToggle.getToggleState()); };

    presetButton.onClick = [this] { showPresetMenu(); };
    undoButton.setButtonText (u8 ("↶"));
    undoButton.setTooltip ("Deshacer");
    undoButton.onClick = [this] { undo(); };
    sizeButton.onClick = [this] { showSizeMenu(); };

    for (auto* k : { &intensity, &lengthKnob })
    {
        k->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        k->setRange (0.0, 1.0, 0.01);
        k->setDoubleClickReturnValue (true, 0.5);
        k->onDragStart = [this] { pushUndo(); };
    }
    intensity.setValue (proc.intensity, juce::dontSendNotification);
    lengthKnob.setValue (proc.length, juce::dontSendNotification);
    intensity.onValueChange = [this] { proc.intensity = (float) intensity.getValue(); repaint (fxCard); markDirty(); };
    lengthKnob.onValueChange = [this] { proc.length = (float) lengthKnob.getValue(); repaint (fxCard); markDirty(); };

    fullButton.setButtonText ("COMPLETO");
    wetButton.setButtonText ("SOLO EFECTO");
    fullButton.getProperties().set ("segment", true);
    wetButton.getProperties().set ("segment", true);
    fullButton.onClick = [this] { if (proc.wetOnly) { pushUndo(); setWetOnly (false); } };
    wetButton.onClick = [this] { if (! proc.wetOnly) { pushUndo(); setWetOnly (true); } };

    playButton.onClick = [this]
    {
        if (proc.isPreviewing()) proc.stopPreview();
        else if (hasRendered) proc.startPreview();
    };

    infoLabel.setFont (font (11.5f));
    infoLabel.setColour (juce::Label::textColourId, vox::colours::textDim);
    infoLabel.setJustificationType (juce::Justification::centredLeft);

    sourceView.emptyText = u8 ("Pulsa GRABAR y dale play a la frase en FL (o suelta aquí un audio).\nArrastra para elegir la parte; mueve los bordes para ajustarla.");
    resultView.emptyText = u8 ("Aquí aparece el efecto");
    resultView.cornerRadius = 10.0f;
    sourceView.setSource (&proc.getCaptureBuffer(), proc.getCaptureSampleRate());
    lastSampleRate = proc.getCaptureSampleRate();
    sourceView.onSelectionWillChange = [this] { pushUndo(); };
    sourceView.onSelectionChanged = [this] { markDirty(); };
    resultView.fileForDrag = [this] { return writeResultFile(); };

    for (juce::Component* c : std::initializer_list<juce::Component*> {
             &sourceView, &resultView, &recordButton, &clearButton, &snapToggle, &presetButton, &undoButton,
             &sizeButton, &intensity, &lengthKnob, &fullButton, &wetButton, &playButton, &infoLabel })
        addAndMakeVisible (c);

    proc.presetIndex = juce::jlimit (0, (int) voxfx::getPresets().size() - 1, proc.presetIndex);
    updateControls();
    updateRecordButton();

    setResizable (false, false);
    setSize (baseW, baseH);
    setScaleFactor (proc.uiScale);
    startTimerHz (30);

   #if VOXFX_DEMO_HOOK
    if (auto demo = juce::SystemStats::getEnvironmentVariable ("VOXFX_DEMO", {}); demo.isNotEmpty())
    {
        loadAudioFile (juce::File (demo));
        sourceView.update (proc.getCaptureLength());
        const int len = proc.getCaptureLength();
        sourceView.setSelection ({ len / 5, len * 3 / 4 });
        proc.presetChosen = true;
        selectPreset (juce::SystemStats::getEnvironmentVariable ("VOXFX_PRESET", "1").getIntValue());
        proc.wetOnly = juce::SystemStats::getEnvironmentVariable ("VOXFX_WET", "0") == "1";
        updateControls();
        applyEffect();
        dirty = false;
    }
   #endif
}

VoxFXEditor::~VoxFXEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

bool VoxFXEditor::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (auto& f : files)
        if (juce::File (f).hasFileExtension ("wav;aif;aiff;flac;mp3")) return true;
    return false;
}

void VoxFXEditor::filesDropped (const juce::StringArray& files, int, int)
{
    if (! files.isEmpty()) loadAudioFile (juce::File (files[0]));
}

void VoxFXEditor::loadAudioFile (const juce::File& file)
{
    if (file == lastFile) return; // no recargar el propio resultado
    juce::AudioFormatManager fm;
    fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (file));
    if (reader == nullptr) { infoLabel.setText (u8 ("No pude abrir ese audio."), juce::dontSendNotification); return; }
    const int len = (int) juce::jmin<juce::int64> (reader->lengthInSamples, (juce::int64) (reader->sampleRate * VoxFXProcessor::maxCaptureSeconds));
    juce::AudioBuffer<float> audio ((int) juce::jmax (1u, reader->numChannels), len);
    reader->read (&audio, 0, len, 0, true, true);
    sourceView.clearSelection();
    undoStack.clear();
    proc.loadIntoCapture (audio, reader->sampleRate);
    markDirty();
}

//==============================================================================
void VoxFXEditor::showPresetMenu()
{
    juce::PopupMenu menu;
    const auto& presets = voxfx::getPresets();
    juce::String category;
    juce::PopupMenu sub;
    auto flush = [&]
    {
        if (category.isNotEmpty()) menu.addSubMenu (category, sub);
        sub = juce::PopupMenu();
    };
    for (int i = 0; i < (int) presets.size(); ++i)
    {
        const auto cat = u8 (presets[(size_t) i].category);
        if (cat != category) { flush(); category = cat; }
        sub.addItem (i + 1, u8 (presets[(size_t) i].name), true, i == proc.presetIndex);
    }
    flush();
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (presetButton), [this] (int r)
    {
        if (r <= 0 || r - 1 == proc.presetIndex) return;
        pushUndo();
        proc.presetChosen = true;
        selectPreset (r - 1);
    });
}

void VoxFXEditor::showSizeMenu()
{
    juce::PopupMenu m;
    for (float s : { 0.75f, 1.0f, 1.25f })
        m.addItem ((int) (s * 100), juce::String ((int) (s * 100)) + " %", true, std::abs (proc.uiScale - s) < 0.01f);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (sizeButton), [this] (int r)
    {
        if (r <= 0) return;
        proc.uiScale = (float) r / 100.0f;
        setScaleFactor (proc.uiScale);
        updateControls();
    });
}

void VoxFXEditor::selectPreset (int index)
{
    const auto& preset = voxfx::getPresets()[(size_t) index];
    proc.presetIndex = index;
    intensity.setValue (preset.defaultIntensity, juce::dontSendNotification);
    const float len = voxfx::knobForSeconds (voxfx::defaultSeconds (preset));
    lengthKnob.setValue (len, juce::dontSendNotification);
    proc.intensity = preset.defaultIntensity;
    proc.length = len;
    updateControls();
    markDirty();
}

void VoxFXEditor::setWetOnly (bool wet)
{
    proc.wetOnly = wet;
    updateControls();
    markDirty();
}

void VoxFXEditor::updateControls()
{
    const auto& preset = voxfx::getPresets()[(size_t) proc.presetIndex];
    presetButton.setButtonText (presetLabel (proc));
    const bool canWet = voxfx::supportsWetOnly (preset.type);
    const bool wet = proc.wetOnly && canWet;
    fullButton.setToggleState (! wet, juce::dontSendNotification);
    wetButton.setToggleState (wet, juce::dontSendNotification);
    wetButton.setEnabled (canWet);
    lengthKnob.setEnabled (voxfx::supportsLength (preset.type));
    lengthKnob.setAlpha (lengthKnob.isEnabled() ? 1.0f : 0.35f);
    undoButton.setEnabled (! undoStack.empty());
    sizeButton.setButtonText (juce::String (juce::roundToInt (proc.uiScale * 100)) + " %");
    repaint (fxCard);
}

void VoxFXEditor::updateRecordButton()
{
    switch (proc.getRecordState())
    {
        case VoxFXProcessor::RecordState::Idle:      recordButton.setButtonText (u8 ("●  GRABAR")); recordButton.setToggleState (false, juce::dontSendNotification); break;
        case VoxFXProcessor::RecordState::Waiting:   recordButton.setButtonText (u8 ("ESPERANDO PLAY…")); recordButton.setToggleState (true, juce::dontSendNotification); break;
        case VoxFXProcessor::RecordState::Recording: recordButton.setButtonText (u8 ("●  GRABANDO")); recordButton.setToggleState (true, juce::dontSendNotification); break;
    }
}

//==============================================================================
VoxFXEditor::Snapshot VoxFXEditor::snapshot() const
{
    return { sourceView.getSelection(), proc.presetIndex, proc.intensity, proc.length, proc.wetOnly };
}

void VoxFXEditor::pushUndo()
{
    undoStack.push_back (snapshot());
    if (undoStack.size() > 60) undoStack.erase (undoStack.begin());
    undoButton.setEnabled (true);
}

void VoxFXEditor::undo()
{
    if (undoStack.empty()) return;
    const auto s = undoStack.back();
    undoStack.pop_back();
    sourceView.setSelection (s.selection);
    proc.presetIndex = s.preset;
    proc.intensity = s.intensity;
    proc.length = s.length;
    proc.wetOnly = s.wetOnly;
    intensity.setValue (s.intensity, juce::dontSendNotification);
    lengthKnob.setValue (s.length, juce::dontSendNotification);
    updateControls();
    markDirty();
}

void VoxFXEditor::markDirty()
{
    dirty = true;
    dirtyAt = juce::Time::getMillisecondCounter();
}

//==============================================================================
void VoxFXEditor::timerCallback()
{
    if (std::abs (proc.getCaptureSampleRate() - lastSampleRate) > 0.5)
    {
        lastSampleRate = proc.getCaptureSampleRate();
        sourceView.setSource (&proc.getCaptureBuffer(), lastSampleRate);
    }
    sourceView.setBpm (proc.getBpm());
    sourceView.update (proc.getCaptureLength());

    // Al terminar de grabar, el efecto se aplica solo
    const auto state = proc.getRecordState();
    if (state != lastRecordState)
    {
        if (lastRecordState == VoxFXProcessor::RecordState::Recording && state == VoxFXProcessor::RecordState::Idle
            && proc.getCaptureLength() > 0)
        {
            undoStack.clear();
            updateControls();
            markDirty();
        }
        lastRecordState = state;
        updateRecordButton();
    }

    // Cada cambio (selección, preset, perillas) vuelve a aplicar el efecto
    if (dirty && state == VoxFXProcessor::RecordState::Idle && juce::Time::getMillisecondCounter() - dirtyAt > 180)
    {
        dirty = false;
        applyEffect();
    }

    resultView.setPlayPosition (proc.isPreviewing() ? proc.getPreviewPosition() : -1);
    playButton.setButtonText (proc.isPreviewing() ? u8 ("■  PARAR") : u8 ("▶  ESCUCHAR"));
    playButton.setEnabled (hasRendered);
}

void VoxFXEditor::applyEffect()
{
    const int len = proc.getCaptureLength();
    const double sr = proc.getCaptureSampleRate();
    if (len < (int) (sr * 0.1)) return;

    auto sel = sourceView.getSelection().getIntersectionWith ({ 0, len });
    if (sel.getLength() < (int) (sr * 0.05)) sel = { 0, len };

    const auto& capture = proc.getCaptureBuffer();
    juce::AudioBuffer<float> phrase (2, sel.getLength());
    for (int ch = 0; ch < 2; ++ch) phrase.copyFrom (ch, 0, capture, ch, sel.getStart(), sel.getLength());

    const auto& preset = voxfx::getPresets()[(size_t) proc.presetIndex];
    const double bpm = proc.getBpm();
    auto result = voxfx::render (phrase, sr, bpm, preset, proc.intensity, proc.length);
    const bool wetOnly = proc.wetOnly && result.hasWetOnly();
    lastRender = std::move (wetOnly ? result.wet : result.audio);
    hasRendered = true;
    ++renderVersion;

    proc.setRendered (lastRender);
    resultView.setSource (&lastRender, sr);
    resultView.update (lastRender.getNumSamples());
    resultView.setLeadIn (result.leadInSamples);

    juce::String info;
    if (result.leadInSamples > 0)
        info = u8 ("Ponla ") + juce::String (result.leadInSamples / sr * bpm / 60.0, 2) + u8 (" tiempos antes de la frase");
    else if (preset.type == voxfx::EffectType::LongRiser)
        info = u8 ("El final del clip cae en el drop");
    else
        info = u8 ("Ponla donde empieza la frase");
    infoLabel.setText (info, juce::dontSendNotification);
}

juce::File VoxFXEditor::writeResultFile()
{
    // El WAV se crea recién al arrastrar (uno por resultado), en Música/VOX STAGE
    if (! hasRendered) return {};
    if (writtenVersion == renderVersion && lastFile.existsAsFile()) return lastFile;

    const auto& preset = voxfx::getPresets()[(size_t) proc.presetIndex];
    auto dir = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("VOX STAGE");
    dir.createDirectory();
    const bool wet = proc.wetOnly && voxfx::supportsWetOnly (preset.type);
    const auto name = juce::File::createLegalFileName ("VOX STAGE " + u8 (preset.name) + (wet ? " (efecto)" : "") + " "
                                                       + juce::Time::getCurrentTime().formatted ("%H%M%S"));
    auto file = dir.getNonexistentChildFile (name, ".wav");
    juce::WavAudioFormat wav;
    auto stream = std::make_unique<juce::FileOutputStream> (file);
    if (! stream->openedOk()) return {};
    std::unique_ptr<juce::AudioFormatWriter> writer (wav.createWriterFor (stream.get(), proc.getCaptureSampleRate(),
                                                                          (unsigned) lastRender.getNumChannels(), 24, {}, 0));
    if (writer == nullptr) return {};
    stream.release();
    writer->writeFromAudioSampleBuffer (lastRender, 0, lastRender.getNumSamples());
    writer.reset();
    lastFile = file;
    writtenVersion = renderVersion;
    return file;
}

//==============================================================================
void VoxFXEditor::paint (juce::Graphics& g)
{
    using namespace vox::colours;
    g.setGradientFill (juce::ColourGradient (bg1, 0, 0, bg0, 0, (float) getHeight(), false));
    g.fillAll();

    // Logo: [ VOX STAGE ] con STAGE en naranja
    const auto lf = font (14.0f, true, 0.04f);
    g.setFont (lf);
    int x = header.getX();
    auto word = [&] (const juce::String& t, juce::Colour c)
    {
        g.setColour (c);
        juce::GlyphArrangement ga;
        ga.addLineOfText (lf, t, 0.0f, 0.0f);
        const int w = (int) std::ceil (ga.getBoundingBox (0, -1, true).getWidth());
        g.drawText (t, x, header.getY(), w + 2, header.getHeight(), juce::Justification::centredLeft);
        x += w + 3;
    };
    word ("[", textDim);
    word ("VOX", text);
    word ("STAGE", red);
    word ("]", textDim);

    for (auto card : { recCard, fxCard, resCard })
        drawPanel (g, card.toFloat(), 12.0f);

    g.setFont (font (10.0f, true, 0.1f));
    g.setColour (text);
    g.drawText ("EFECTO", fxCard.getX() + 12, fxCard.getY() + 9, 100, 13, juce::Justification::centredLeft);
    g.drawText ("RESULTADO", resCard.getX() + 12, resCard.getY() + 9, 120, 13, juce::Justification::centredLeft);
    g.setColour (textDim);
    g.setFont (font (10.0f));
    g.drawText (u8 ("Arrastra la onda a FL"), resCard.getRight() - 152, resCard.getY() + 9, 140, 13, juce::Justification::centredRight);

    // Perillas: nombre y valor al costado
    const auto& preset = voxfx::getPresets()[(size_t) proc.presetIndex];
    auto knobText = [&] (juce::Rectangle<int> area, const juce::String& title, const juce::String& value, bool on)
    {
        auto t = area.withTrimmedLeft (58);
        g.setColour (on ? text : textDim.withAlpha (0.5f));
        g.setFont (font (10.0f, true, 0.1f));
        g.drawText (title, t.withHeight (t.getHeight() / 2).withTrimmedBottom (1), juce::Justification::bottomLeft);
        g.setColour (on ? coral : textDim.withAlpha (0.5f));
        g.setFont (font (13.0f, true));
        g.drawText (value, t.withTrimmedTop (t.getHeight() / 2 + 1), juce::Justification::topLeft);
    };
    knobText (intensityArea, "MIX", juce::String (juce::roundToInt (proc.intensity * 100)) + " %", true);
    const bool hasLength = voxfx::supportsLength (preset.type);
    juce::String lenText = u8 ("—");
    if (hasLength)
    {
        const double secs = voxfx::lengthSeconds (proc.length);
        lenText = secs < 1.0 ? juce::String (juce::roundToInt (secs * 1000.0)) + " ms" : juce::String (secs, 2) + " s";
    }
    knobText (lengthArea, "LARGO", lenText, hasLength);
}

void VoxFXEditor::resized()
{
    auto area = juce::Rectangle<int> (0, 0, baseW, baseH).reduced (14, 0);

    // Cabecera: logo, PRESETS, deshacer y tamaño
    header = area.removeFromTop (48);
    auto h = header.reduced (0, 11);
    h.removeFromLeft (124);
    sizeButton.setBounds (h.removeFromRight (48));
    h.removeFromRight (6);
    undoButton.setBounds (h.removeFromRight (30));
    h.removeFromRight (6);
    presetButton.setBounds (h);

    // Grabación: franja delgada arriba
    recCard = area.removeFromTop (128);
    auto r = recCard.reduced (11);
    auto row = r.removeFromTop (23);
    recordButton.setBounds (row.removeFromLeft (116));
    row.removeFromLeft (7);
    clearButton.setBounds (row.removeFromLeft (74));
    row.removeFromLeft (10);
    snapToggle.setBounds (row);
    r.removeFromTop (9);
    sourceView.setBounds (r);

    // Efecto: MIX y LARGO con el valor al costado, y el modo
    area.removeFromTop (12);
    fxCard = area.removeFromTop (138);
    auto f = fxCard.reduced (11).withTrimmedTop (18);
    auto modeRow = f.removeFromBottom (24);
    fullButton.setBounds (modeRow.removeFromLeft (modeRow.getWidth() / 2).reduced (3, 0));
    wetButton.setBounds (modeRow.reduced (3, 0));
    f.removeFromBottom (8);
    intensityArea = f.removeFromLeft (f.getWidth() / 2);
    lengthArea = f;
    intensity.setBounds (intensityArea.withWidth (58).withSizeKeepingCentre (58, 58));
    lengthKnob.setBounds (lengthArea.withWidth (58).withSizeKeepingCentre (58, 58));

    // Resultado: abajo
    area.removeFromTop (12);
    resCard = area.removeFromTop (150);
    auto rs = resCard.reduced (11).withTrimmedTop (18);
    auto bottomRow = rs.removeFromBottom (25);
    playButton.setBounds (bottomRow.removeFromLeft (108));
    bottomRow.removeFromLeft (10);
    infoLabel.setBounds (bottomRow);
    rs.removeFromBottom (9);
    resultView.setBounds (rs);
}
