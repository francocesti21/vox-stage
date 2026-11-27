#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>

// Motor de efectos offline: recibe la frase seleccionada y devuelve el audio procesado.
namespace voxfx
{
enum class EffectType
{
    Stutter,       // "yo-yo-yo-yo te quiero": repite el inicio y luego la frase
    StutterBuild,  // repeticiones que se aceleran (1/8 -> 1/16 -> 1/32) antes del drop
    Riser,         // sube de pitch + filtro que se abre + reverb que crece
    ReverseSwell,  // reverb invertida que "chupa" hacia la frase
    Reverse,       // frase al revés
    TapeStop,      // la cinta se frena al final
    Gate,          // corta la voz en el tempo
    EchoThrow,     // delay ping-pong en la última palabra
    Radio          // voz de radio / teléfono
};

struct Preset
{
    const char* name;      // UTF-8
    EffectType type;
    double division;       // en tiempos (1.0 = negra, 0.5 = corchea, 0.25 = semicorchea)
    float defaultIntensity;
};

const std::vector<Preset>& getPresets();

struct RenderResult
{
    juce::AudioBuffer<float> audio;
    int leadInSamples = 0; // cuántas muestras empieza ANTES de la frase original
};

RenderResult render (const juce::AudioBuffer<float>& phrase, double sampleRate, double bpm,
                     const Preset& preset, float intensity);
} // namespace voxfx
