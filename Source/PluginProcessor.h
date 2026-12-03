#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>

// El plugin deja pasar el audio sin tocarlo. Cuando "Grabar" está activo,
// guarda lo que suena mientras corre el transporte de FL (hasta 60 s).
class VoxFXProcessor : public juce::AudioProcessor
{
public:
    enum class RecordState { Idle, Waiting, Recording };
    static constexpr double maxCaptureSeconds = 60.0;

    VoxFXProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Captura
    void setArmed (bool shouldArm);
    RecordState getRecordState() const;
    void clearCapture();
    void loadIntoCapture (const juce::AudioBuffer<float>& audio, double sourceSampleRate); // audio soltado sobre el plugin
    int getCaptureLength() const { return captureLength.load(); }
    const juce::AudioBuffer<float>& getCaptureBuffer() const { return capture; }
    double getCaptureSampleRate() const { return captureSampleRate.load(); }
    double getBpm() const { return bpm.load(); }

    // Escucha previa del resultado
    void setRendered (const juce::AudioBuffer<float>& audio);
    void startPreview();
    void stopPreview() { previewing.store (false); }
    bool isPreviewing() const { return previewing.load(); }
    int getPreviewPosition() const { return previewPos.load(); }

    // Estado de la interfaz (se guarda con el proyecto)
    int presetIndex = 0;
    float intensity = 0.5f;
    bool wetOnly = false;
    float length = 0.5f;   // perilla LARGO
    float uiScale = 1.0f;  // tamaño de la ventana
    bool presetChosen = false; // el botón dice PRESETS hasta que eliges uno

private:
    juce::AudioBuffer<float> capture;
    std::atomic<int> captureLength { 0 };
    std::atomic<bool> armed { false }, capturing { false };
    std::atomic<double> bpm { 120.0 }, captureSampleRate { 48000.0 };

    juce::AudioBuffer<float> rendered;
    juce::SpinLock renderLock;
    std::atomic<bool> previewing { false };
    std::atomic<int> previewPos { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VoxFXProcessor)
};
