#include "PluginProcessor.h"
#include "PluginEditor.h"

VoxFXProcessor::VoxFXProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    capture.setSize (2, (int) (48000.0 * maxCaptureSeconds));
    capture.clear();
}

bool VoxFXProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void VoxFXProcessor::prepareToPlay (double sampleRate, int)
{
    const int needed = (int) (sampleRate * maxCaptureSeconds);
    if (std::abs (sampleRate - captureSampleRate.load()) > 0.5 || capture.getNumSamples() != needed)
    {
        armed.store (false);
        capturing.store (false);
        captureLength.store (0);
        capture.setSize (2, needed);
        capture.clear();
        captureSampleRate.store (sampleRate);
    }
}

void VoxFXProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int numCh = buffer.getNumChannels();

    // Tempo y transporte del DAW (en la app Standalone no hay transporte: graba directo)
    bool playing = true;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm.store (*b);
            playing = pos->getIsPlaying();
        }

    if (armed.load())
    {
        if (playing)
        {
            if (! capturing.load())
            {
                captureLength.store (0);
                capturing.store (true);
            }
            const int w = captureLength.load();
            const int toCopy = juce::jmin (n, capture.getNumSamples() - w);
            if (toCopy > 0 && numCh > 0)
                for (int ch = 0; ch < 2; ++ch)
                    capture.copyFrom (ch, w, buffer, juce::jmin (ch, numCh - 1), 0, toCopy);
            captureLength.store (w + juce::jmax (0, toCopy));
            if (w + toCopy >= capture.getNumSamples())
            {
                armed.store (false);
                capturing.store (false);
            }
        }
        else if (capturing.load())
        {
            // pararon el transporte: la toma terminó
            capturing.store (false);
            armed.store (false);
        }
    }
    else
    {
        capturing.store (false);
    }

    if (previewing.load())
    {
        const juce::SpinLock::ScopedTryLockType lock (renderLock);
        if (lock.isLocked() && rendered.getNumChannels() > 0)
        {
            const int start = previewPos.load();
            const int len = juce::jmin (n, rendered.getNumSamples() - start);
            if (len > 0)
                for (int ch = 0; ch < numCh; ++ch)
                    buffer.addFrom (ch, 0, rendered, juce::jmin (ch, rendered.getNumChannels() - 1), start, len);
            previewPos.store (start + juce::jmax (0, len));
            if (start + len >= rendered.getNumSamples())
                previewing.store (false);
        }
    }
}

void VoxFXProcessor::setArmed (bool shouldArm)
{
    if (shouldArm)
    {
        capturing.store (false);
        captureLength.store (0);
    }
    armed.store (shouldArm);
}

VoxFXProcessor::RecordState VoxFXProcessor::getRecordState() const
{
    if (capturing.load()) return RecordState::Recording;
    if (armed.load()) return RecordState::Waiting;
    return RecordState::Idle;
}

void VoxFXProcessor::clearCapture()
{
    armed.store (false);
    capturing.store (false);
    captureLength.store (0);
}

void VoxFXProcessor::loadIntoCapture (const juce::AudioBuffer<float>& audio, double sourceSampleRate)
{
    clearCapture();
    if (audio.getNumChannels() == 0 || audio.getNumSamples() == 0) return;
    const double ratio = sourceSampleRate / captureSampleRate.load();
    const int outLen = juce::jmin (capture.getNumSamples(), (int) (audio.getNumSamples() / ratio));
    for (int ch = 0; ch < 2; ++ch)
    {
        juce::LagrangeInterpolator interp;
        interp.process (ratio, audio.getReadPointer (juce::jmin (ch, audio.getNumChannels() - 1)),
                        capture.getWritePointer (ch), outLen);
    }
    captureLength.store (outLen);
}

void VoxFXProcessor::setRendered (const juce::AudioBuffer<float>& audio)
{
    previewing.store (false);
    const juce::SpinLock::ScopedLockType lock (renderLock);
    rendered.makeCopyOf (audio);
    previewPos.store (0);
}

void VoxFXProcessor::startPreview()
{
    previewPos.store (0);
    previewing.store (true);
}

void VoxFXProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::ValueTree state ("VOXFX21");
    state.setProperty ("preset", presetIndex, nullptr);
    state.setProperty ("intensity", intensity, nullptr);
    state.setProperty ("wetOnly", wetOnly, nullptr);
    state.setProperty ("length", length, nullptr);
    state.setProperty ("uiScale", uiScale, nullptr);
    state.setProperty ("presetChosen", presetChosen, nullptr);
    juce::MemoryOutputStream stream (destData, false);
    state.writeToStream (stream);
}

void VoxFXProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const auto state = juce::ValueTree::readFromData (data, (size_t) sizeInBytes);
    if (state.isValid())
    {
        presetIndex = (int) state.getProperty ("preset", 0);
        intensity = (float) (double) state.getProperty ("intensity", 0.5);
        wetOnly = (bool) state.getProperty ("wetOnly", false);
        length = (float) (double) state.getProperty ("length", 0.5);
        uiScale = (float) (double) state.getProperty ("uiScale", 1.0);
        presetChosen = (bool) state.getProperty ("presetChosen", false);
    }
}

juce::AudioProcessorEditor* VoxFXProcessor::createEditor()
{
    return new VoxFXEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VoxFXProcessor();
}
