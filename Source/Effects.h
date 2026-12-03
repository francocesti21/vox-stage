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
    Gate,          // corta la voz en el tempo
    TapeStop,      // la cinta se frena al final
    Reverse,       // frase al revés
    Riser,         // la frase sube de tono + filtro + reverb (corto)
    LongRiser,     // la voz se congela en una reverb y sube durante 1-4 compases
    ReverseSwell,  // reverb invertida que "chupa" hacia la frase
    ReverbThrow,   // reverb grande solo en la última palabra
    DelayThrow,    // delay ping-pong en la última palabra
    TravisSpace,   // doble a una octava abajo + chorus + reverb oscura + delay
    TravisAdlib,   // octava arriba y abajo filtradas + delay y reverb
    OctaveDouble,  // capa a una octava
    Radio          // voz de radio / teléfono
};

struct Preset
{
    const char* name;      // UTF-8
    const char* category;  // UTF-8
    EffectType type;
    double beats;          // división rítmica o largo en tiempos (1.0 = negra)
    float defaultIntensity;
    int variant = 0;       // matiz del efecto (filtrado, largo, octava arriba...)
};

const std::vector<Preset>& getPresets();

// ¿Se puede imprimir solo el efecto? (no aplica cuando el efecto ES la voz transformada)
inline bool supportsWetOnly (EffectType t)
{
    switch (t)
    {
        case EffectType::LongRiser: case EffectType::ReverseSwell: case EffectType::ReverbThrow:
        case EffectType::DelayThrow: case EffectType::TravisSpace: case EffectType::TravisAdlib:
        case EffectType::OctaveDouble: return true;
        default: return false;
    }
}

struct RenderResult
{
    juce::AudioBuffer<float> audio; // voz + efecto
    juce::AudioBuffer<float> wet;   // solo el efecto (vacío si el efecto ES la voz transformada)
    int leadInSamples = 0;          // cuántas muestras empieza ANTES de la frase original
    bool hasWetOnly() const { return wet.getNumSamples() > 0; }
};

// length (0..1): LARGO, de 50 ms a 3 s (ver lengthSeconds)
RenderResult render (const juce::AudioBuffer<float>& phrase, double sampleRate, double bpm,
                     const Preset& preset, float intensity, float length = 0.5f);

// ¿La perilla LARGO hace algo en este efecto?
inline bool supportsLength (EffectType t)
{
    switch (t)
    {
        case EffectType::Riser: case EffectType::ReverseSwell:
        case EffectType::ReverbThrow: case EffectType::DelayThrow: case EffectType::TravisSpace:
        case EffectType::TravisAdlib: return true;
        default: return false;
    }
}

// LARGO: perilla 0..1 <-> segundos (50 ms a 3 s, curva exponencial)
double lengthSeconds (float knob);
float knobForSeconds (double seconds);
// Largo por defecto de cada efecto, en segundos
double defaultSeconds (const Preset& preset);
} // namespace voxfx
