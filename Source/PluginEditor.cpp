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

juce::String describe (voxfx::EffectType t)
{
    using T = voxfx::EffectType;
    switch (t)
    {
        case T::Stutter:      return u8 ("Repite el inicio de la frase antes de que entre (\"yo-yo-yo-yo...\").");
        case T::StutterBuild: return u8 ("Repeticiones que se aceleran hasta el drop.");
        case T::Riser:        return u8 ("La frase sube de tono, abre el filtro y crece la reverb.");
        case T::LongRiser:    return u8 ("La voz se congela y sube hasta el drop. El final del clip cae en el drop.");
        case T::ReverbThrow:  return u8 ("Reverb grande solo en la última palabra.");
        case T::DelayThrow:   return u8 ("Eco ping-pong en la última palabra.");
        case T::TravisSpace:  return u8 ("Doble una octava abajo, chorus, reverb oscura y delay.");
        case T::TravisAdlib:  return u8 ("Octavas arriba y abajo filtradas, con delay y reverb.");
        case T::OctaveDouble: return u8 ("Capa de la voz a una octava. Usa Solo efecto para tenerla aparte.");
        case T::ReverseSwell: return u8 ("Reverb al revés que entra chupando hacia la frase.");
        case T::Reverse:      return u8 ("La frase al revés.");
        case T::TapeStop:     return u8 ("La cinta se frena al final de la frase.");
        case T::Gate:         return u8 ("Corta la voz al ritmo del tempo.");
        case T::Radio:        return u8 ("Voz filtrada de radio o teléfono.");
    }
    return {};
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

void WaveformView::setDragFile (const juce::File& f)
{
    dragFile = f;
    setMouseCursor (f.existsAsFile() ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor);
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
        g.setFont (font (mode == Mode::Select ? 15.0f : 12.0f));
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

void WaveformView::mouseDown (const juce::MouseEvent& e)
{
    if (mode != Mode::Select || length == 0) return;
    dragAnchor = snapSample (xToSample ((float) e.x));
    selection = { dragAnchor, dragAnchor };
    repaint();
}

void WaveformView::mouseDrag (const juce::MouseEvent& e)
{
    if (mode == Mode::Drag)
    {
        if (! dragging && dragFile.existsAsFile() && e.getDistanceFromDragStart() > 4)
        {
            dragging = true;
            juce::DragAndDropContainer::performExternalDragDropOfFiles ({ dragFile.getFullPathName() }, false, this,
                                                                        [this] { dragging = false; });
        }
        return;
    }
    if (length == 0) return;
    const int s = snapSample (xToSample ((float) juce::jlimit (0, getWidth(), e.x)));
    selection = juce::Range<int>::between (dragAnchor, s);
    repaint();
}

void WaveformView::mouseUp (const juce::MouseEvent&) { dragging = false; }

void WaveformView::mouseDoubleClick (const juce::MouseEvent&)
{
    if (mode == Mode::Select && length > 0) { selection = { 0, length }; repaint(); }
}
} // namespace vox

//==============================================================================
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
    clearButton.onClick = [this] { proc.clearCapture(); sourceView.clearSelection(); };
    snapToggle.setButtonText (u8 ("AJUSTAR A LA GRILLA"));
    snapToggle.onClick = [this] { sourceView.setSnap (snapToggle.getToggleState()); };

    {
        juce::String lastCategory;
        int id = 1;
        for (auto& preset : voxfx::getPresets())
        {
            if (u8 (preset.category) != lastCategory)
            {
                lastCategory = u8 (preset.category);
                presetBox.addSectionHeading (lastCategory);
            }
            presetBox.addItem (u8 (preset.name), id++);
        }
    }
    presetBox.onChange = [this] { selectPreset (presetBox.getSelectedItemIndex()); };
    prevButton.onClick = [this] { const int n = presetBox.getNumItems(); presetBox.setSelectedItemIndex ((presetBox.getSelectedItemIndex() + n - 1) % n); };
    nextButton.onClick = [this] { presetBox.setSelectedItemIndex ((presetBox.getSelectedItemIndex() + 1) % presetBox.getNumItems()); };

    intensity.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    intensity.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    intensity.setRange (0.0, 1.0, 0.01);
    intensity.setValue (proc.intensity, juce::dontSendNotification);
    intensity.onValueChange = [this] { proc.intensity = (float) intensity.getValue(); repaint (lcdArea); };

    fullButton.setButtonText ("COMPLETO");
    wetButton.setButtonText ("SOLO EFECTO");
    fullButton.getProperties().set ("segment", true);
    wetButton.getProperties().set ("segment", true);
    fullButton.onClick = [this] { setWetOnly (false); };
    wetButton.onClick = [this] { setWetOnly (true); };

    applyButton.setButtonText ("APLICAR EFECTO");
    applyButton.getProperties().set ("accent", true);
    applyButton.onClick = [this] { applyEffect(); };

    playButton.setButtonText (u8 ("▶  ESCUCHAR"));
    playButton.onClick = [this]
    {
        if (proc.isPreviewing()) proc.stopPreview();
        else if (lastRender.getNumSamples() > 0) proc.startPreview();
    };
    revealButton.setButtonText ("CARPETA");
    revealButton.onClick = [this] { if (lastFile.existsAsFile()) lastFile.revealToUser(); };

    bpmLabel.setJustificationType (juce::Justification::centred);
    bpmLabel.setFont (font (13.0f, true, 0.04f));
    descLabel.setFont (font (13.0f));
    descLabel.setColour (juce::Label::textColourId, vox::colours::textDim);
    descLabel.setJustificationType (juce::Justification::topLeft);
    infoLabel.setFont (font (12.5f));
    infoLabel.setJustificationType (juce::Justification::topLeft);
    dragHint.setText (u8 ("Arrastra la onda a la playlist"), juce::dontSendNotification);
    dragHint.setFont (font (11.5f));
    dragHint.setColour (juce::Label::textColourId, vox::colours::textDim);
    dragHint.setJustificationType (juce::Justification::centredRight);

    sourceView.emptyText = u8 ("Pulsa GRABAR y dale play a la frase en FL Studio (o suelta aquí un audio).\nCuando pares, aparece aquí: arrastra para elegir la parte (doble clic = todo).");
    resultView.emptyText = u8 ("Aquí aparece el audio con el efecto");
    resultView.cornerRadius = 12.0f;
    sourceView.setSource (&proc.getCaptureBuffer(), proc.getCaptureSampleRate());
    lastSampleRate = proc.getCaptureSampleRate();

    for (juce::Component* c : std::initializer_list<juce::Component*> {
             &sourceView, &resultView, &recordButton, &clearButton, &snapToggle, &presetBox, &prevButton, &nextButton,
             &intensity, &fullButton, &wetButton, &applyButton, &playButton, &revealButton, &bpmLabel, &descLabel, &infoLabel, &dragHint })
        addAndMakeVisible (c);

    presetBox.setSelectedItemIndex (juce::jlimit (0, presetBox.getNumItems() - 1, proc.presetIndex), juce::dontSendNotification);
    descLabel.setText (describe (voxfx::getPresets()[(size_t) presetBox.getSelectedItemIndex()].type), juce::dontSendNotification);
    updateRecordButton();
    updateModeButtons();

    setResizable (false, false);
    setSize (900, 630);
    startTimerHz (30);

   #if VOXFX_DEMO_HOOK
    // solo para generar capturas de pantalla
    if (auto demo = juce::SystemStats::getEnvironmentVariable ("VOXFX_DEMO", {}); demo.isNotEmpty())
    {
        loadAudioFile (juce::File (demo));
        sourceView.update (proc.getCaptureLength());
        const int len = proc.getCaptureLength();
        sourceView.setSelection ({ len / 5, len * 3 / 4 });
        presetBox.setSelectedItemIndex (juce::SystemStats::getEnvironmentVariable ("VOXFX_PRESET", "1").getIntValue());
        proc.wetOnly = juce::SystemStats::getEnvironmentVariable ("VOXFX_WET", "0") == "1";
        updateModeButtons();
        applyEffect();
    }
   #endif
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
    proc.loadIntoCapture (audio, reader->sampleRate);
    infoLabel.setText (u8 ("Audio cargado: ") + file.getFileName(), juce::dontSendNotification);
}

VoxFXEditor::~VoxFXEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void VoxFXEditor::selectPreset (int index)
{
    if (index < 0) return;
    const auto& preset = voxfx::getPresets()[(size_t) index];
    proc.presetIndex = index;
    intensity.setValue (preset.defaultIntensity, juce::sendNotificationSync);
    descLabel.setText (describe (preset.type), juce::dontSendNotification);
    updateModeButtons();
}

void VoxFXEditor::setWetOnly (bool wet)
{
    proc.wetOnly = wet;
    updateModeButtons();
    if (hasRendered) applyEffect(); // vuelve a imprimir con la nueva salida
}

void VoxFXEditor::updateModeButtons()
{
    const auto& preset = voxfx::getPresets()[(size_t) juce::jmax (0, presetBox.getSelectedItemIndex())];
    const bool canWet = voxfx::supportsWetOnly (preset.type);
    const bool wet = proc.wetOnly && canWet;
    fullButton.setToggleState (! wet, juce::dontSendNotification);
    wetButton.setToggleState (wet, juce::dontSendNotification);
    wetButton.setEnabled (canWet);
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

void VoxFXEditor::timerCallback()
{
    if (std::abs (proc.getCaptureSampleRate() - lastSampleRate) > 0.5)
    {
        lastSampleRate = proc.getCaptureSampleRate();
        sourceView.setSource (&proc.getCaptureBuffer(), lastSampleRate);
    }
    bpmLabel.setText (juce::String (proc.getBpm(), 1) + " BPM", juce::dontSendNotification);
    sourceView.setBpm (proc.getBpm());
    sourceView.update (proc.getCaptureLength());
    updateRecordButton();
    resultView.setPlayPosition (proc.isPreviewing() ? proc.getPreviewPosition() : -1);
    playButton.setButtonText (proc.isPreviewing() ? u8 ("■  PARAR") : u8 ("▶  ESCUCHAR"));
}

void VoxFXEditor::applyEffect()
{
    const int len = proc.getCaptureLength();
    const double sr = proc.getCaptureSampleRate();
    if (len < (int) (sr * 0.1))
    {
        infoLabel.setText (u8 ("Primero graba una frase."), juce::dontSendNotification);
        return;
    }
    if (proc.getRecordState() != VoxFXProcessor::RecordState::Idle)
        proc.setArmed (false);

    auto sel = sourceView.getSelection().getIntersectionWith ({ 0, len });
    if (sel.getLength() < (int) (sr * 0.05)) sel = { 0, len };

    const auto& capture = proc.getCaptureBuffer();
    juce::AudioBuffer<float> phrase (2, sel.getLength());
    for (int ch = 0; ch < 2; ++ch) phrase.copyFrom (ch, 0, capture, ch, sel.getStart(), sel.getLength());

    const int index = juce::jmax (0, presetBox.getSelectedItemIndex());
    const auto& preset = voxfx::getPresets()[(size_t) index];
    const double bpm = proc.getBpm();
    auto result = voxfx::render (phrase, sr, bpm, preset, (float) intensity.getValue());
    const bool wetOnly = proc.wetOnly && result.hasWetOnly();
    lastRender = std::move (wetOnly ? result.wet : result.audio);
    hasRendered = true;

    // Guardar WAV 24 bits en Música/VOX FX 21
    auto dir = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("VOX FX 21");
    dir.createDirectory();
    const auto name = juce::File::createLegalFileName ("VOXFX " + u8 (preset.name) + (wetOnly ? " (efecto)" : "") + " " + juce::Time::getCurrentTime().formatted ("%H%M%S"));
    lastFile = dir.getNonexistentChildFile (name, ".wav");
    bool saved = false;
    {
        juce::WavAudioFormat wav;
        auto stream = std::make_unique<juce::FileOutputStream> (lastFile);
        if (stream->openedOk())
            if (auto* writer = wav.createWriterFor (stream.get(), sr, (unsigned) lastRender.getNumChannels(), 24, {}, 0))
            {
                stream.release(); // el writer se queda con el stream
                std::unique_ptr<juce::AudioFormatWriter> w (writer);
                saved = w->writeFromAudioSampleBuffer (lastRender, 0, lastRender.getNumSamples());
            }
    }

    proc.setRendered (lastRender);
    resultView.setSource (&lastRender, sr);
    resultView.update (lastRender.getNumSamples());
    resultView.setLeadIn (result.leadInSamples);
    resultView.setDragFile (saved ? lastFile : juce::File());

    juce::String info;
    if (! saved)
        info = u8 ("No pude guardar el archivo en Música/VOX FX 21.");
    else if (result.leadInSamples > 0)
    {
        const double beats = result.leadInSamples / sr * bpm / 60.0;
        info = u8 ("Listo. Pon el clip ") + juce::String (beats, 2) + u8 (" tiempos antes de la frase (la línea FRASE marca dónde entra).");
    }
    else
        info = u8 ("Listo. Ponlo donde empieza la frase original.");
    infoLabel.setText (info, juce::dontSendNotification);
}

void VoxFXEditor::paint (juce::Graphics& g)
{
    using namespace vox::colours;
    g.setGradientFill (juce::ColourGradient (bg1, 0, 0, bg0, 0, (float) getHeight(), false));
    g.fillAll();

    // logo
    g.setFont (font (22.0f, true, 0.12f));
    g.setColour (text);
    g.drawText ("VOX FX", header.getX(), header.getY(), 110, header.getHeight(), juce::Justification::centredLeft);
    g.setColour (red);
    g.drawText ("21", header.getX() + 104, header.getY(), 40, header.getHeight(), juce::Justification::centredLeft);

    // pantalla principal
    drawPanel (g, screenFrame.toFloat(), 26.0f);

    // módulos inferiores
    for (auto card : { cardKnob, cardApply, cardResult })
        drawPanel (g, card.toFloat(), 20.0f);
    drawCardTitle (g, cardKnob, "INTENSIDAD");
    drawCardTitle (g, cardApply, "EFECTO");
    drawCardTitle (g, cardResult, "RESULTADO");

    // display de la intensidad
    const auto lcd = lcdArea.toFloat();
    g.setColour (screen);
    g.fillRoundedRectangle (lcd, 12.0f);
    g.setColour (juce::Colours::white.withAlpha (0.08f));
    g.drawRoundedRectangle (lcd.reduced (0.5f), 12.0f, 1.0f);
    g.setColour (red.withAlpha (0.8f));
    g.setFont (font (10.0f, true, 0.1f));
    g.drawText ("NIVEL", lcdArea.withHeight (24).translated (12, 6), juce::Justification::centredLeft);
    const auto value = juce::String (juce::roundToInt (intensity.getValue() * 100.0));
    g.setFont (font (34.0f, true));
    auto valueArea = lcdArea.withTrimmedTop (22).reduced (12, 0);
    // brillo del número
    g.setColour (red.withAlpha (0.25f));
    g.drawText (value, valueArea.translated (0, 1), juce::Justification::centredLeft);
    g.setColour (coral.brighter (0.3f));
    g.drawText (value, valueArea, juce::Justification::centredLeft);
    g.setColour (red.withAlpha (0.8f));
    g.setFont (font (14.0f, true));
    juce::GlyphArrangement ga;
    ga.addLineOfText (font (34.0f, true), value, 0.0f, 0.0f);
    g.drawText ("%", valueArea.withTrimmedLeft (juce::roundToInt (ga.getBoundingBox (0, -1, true).getWidth()) + 4), juce::Justification::centredLeft);
}

void VoxFXEditor::resized()
{
    auto area = getLocalBounds().reduced (20, 0);
    header = area.removeFromTop (60);

    // preset al centro, BPM a la derecha
    auto pill = juce::Rectangle<int> (420, 34).withCentre (header.getCentre());
    prevButton.setBounds (pill.removeFromLeft (34));
    nextButton.setBounds (pill.removeFromRight (34));
    presetBox.setBounds (pill.reduced (6, 0));
    bpmLabel.setBounds (header.withTrimmedLeft (header.getWidth() - 110).withSizeKeepingCentre (110, 30));

    screenFrame = area.removeFromTop (300);
    auto inner = screenFrame.reduced (12);
    auto controls = inner.removeFromTop (34).withTrimmedLeft (6).withTrimmedTop (2);
    inner.removeFromTop (8);
    sourceView.setBounds (inner);
    recordButton.setBounds (controls.removeFromLeft (150));
    controls.removeFromLeft (8);
    clearButton.setBounds (controls.removeFromLeft (92));
    controls.removeFromLeft (14);
    snapToggle.setBounds (controls.removeFromLeft (190));

    area.removeFromTop (14);
    auto bottom = area.removeFromTop (230);
    cardKnob = bottom.removeFromLeft (250);
    bottom.removeFromLeft (12);
    cardResult = bottom.removeFromRight (330);
    bottom.removeFromRight (12);
    cardApply = bottom;

    auto k = cardKnob.reduced (16).withTrimmedTop (28);
    intensity.setBounds (k.removeFromLeft (130).withSizeKeepingCentre (130, 130));
    lcdArea = k.withSizeKeepingCentre (k.getWidth() - 6, 70);

    auto a = cardApply.reduced (18).withTrimmedTop (28);
    descLabel.setBounds (a.removeFromTop (36));
    auto modeRow = a.removeFromTop (30);
    fullButton.setBounds (modeRow.removeFromLeft (modeRow.getWidth() / 2).reduced (2, 0));
    wetButton.setBounds (modeRow.reduced (2, 0));
    a.removeFromTop (8);
    applyButton.setBounds (a.removeFromTop (44));
    a.removeFromTop (8);
    infoLabel.setBounds (a);

    auto r = cardResult.reduced (16).withTrimmedTop (28);
    resultView.setBounds (r.removeFromTop (130));
    r.removeFromTop (10);
    auto row = r.removeFromTop (32);
    playButton.setBounds (row.removeFromLeft (118));
    row.removeFromLeft (6);
    revealButton.setBounds (row.removeFromLeft (88));
    dragHint.setBounds (cardResult.getX() + 130, cardResult.getY() + 12, cardResult.getWidth() - 148, 22);
}
