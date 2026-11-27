#include "Effects.h"
#include <cmath>
#include <algorithm>

namespace voxfx
{
namespace
{
using Buffer = juce::AudioBuffer<float>;

int beatsToSamples (double beats, double sr, double bpm)
{
    return juce::jmax (1, (int) std::round (beats * 60.0 / juce::jmax (20.0, bpm) * sr));
}

float readLinear (const float* d, int n, double pos)
{
    if (pos < 0.0) return 0.0f;
    const auto i = (int) pos;
    if (i >= n - 1) return i < n ? d[i] : 0.0f;
    const auto f = (float) (pos - i);
    return d[i] + f * (d[i + 1] - d[i]);
}

void fadeEdges (Buffer& b, int fade)
{
    const int n = b.getNumSamples();
    fade = juce::jmin (fade, n / 2);
    if (fade <= 0) return;
    b.applyGainRamp (0, fade, 0.0f, 1.0f);
    b.applyGainRamp (n - fade, fade, 1.0f, 0.0f);
}

void fadeOutTail (Buffer& b, int len)
{
    const int n = b.getNumSamples();
    len = juce::jmin (len, n);
    if (len > 0) b.applyGainRamp (n - len, len, 1.0f, 0.0f);
}

void preventClipping (Buffer& b)
{
    const auto peak = b.getMagnitude (0, b.getNumSamples());
    if (peak > 0.98f) b.applyGain (0.98f / peak);
}

float rms (const Buffer& b)
{
    double sum = 0.0;
    for (int ch = 0; ch < b.getNumChannels(); ++ch)
    {
        const auto r = b.getRMSLevel (ch, 0, b.getNumSamples());
        sum += (double) r * r;
    }
    return (float) std::sqrt (sum / juce::jmax (1, b.getNumChannels()));
}

Buffer resampleAt (const Buffer& in, const std::vector<double>& positions)
{
    const int n = in.getNumSamples();
    Buffer out (in.getNumChannels(), juce::jmax (1, (int) positions.size()));
    out.clear();
    for (int ch = 0; ch < in.getNumChannels(); ++ch)
    {
        const auto* src = in.getReadPointer (ch);
        auto* dst = out.getWritePointer (ch);
        for (size_t i = 0; i < positions.size(); ++i)
            dst[i] = readLinear (src, n, positions[i]);
    }
    return out;
}

// Filtro que se mueve en el tiempo (cutoffAt recibe el progreso 0..1 y devuelve Hz)
template <typename Fn>
void filterSweep (Buffer& b, double sr, bool highpass, Fn cutoffAt, double q = 0.707)
{
    const int n = b.getNumSamples();
    constexpr int block = 32;
    for (int ch = 0; ch < b.getNumChannels(); ++ch)
    {
        juce::IIRFilter f;
        auto* d = b.getWritePointer (ch);
        for (int s = 0; s < n; s += block)
        {
            const int len = juce::jmin (block, n - s);
            const double p = (double) s / juce::jmax (1, n - 1);
            const double fc = juce::jlimit (20.0, sr * 0.45, (double) cutoffAt (p));
            f.setCoefficients (highpass ? juce::IIRCoefficients::makeHighPass (sr, fc, q)
                                        : juce::IIRCoefficients::makeLowPass (sr, fc, q));
            f.processSamples (d + s, len);
        }
    }
}

void staticFilter (Buffer& b, double sr, bool highpass, double fc, double q = 0.707)
{
    filterSweep (b, sr, highpass, [fc] (double) { return fc; }, q);
}

Buffer reverbWet (const Buffer& in, double sr, float room, float damping)
{
    Buffer out;
    out.makeCopyOf (in);
    juce::Reverb r;
    juce::Reverb::Parameters p;
    p.roomSize = room;
    p.damping = damping;
    p.wetLevel = 0.6f;
    p.dryLevel = 0.0f;
    p.width = 1.0f;
    p.freezeMode = 0.0f;
    r.setParameters (p);
    r.setSampleRate (sr); // después de setParameters: arranca sin rampa
    if (out.getNumChannels() >= 2)
        r.processStereo (out.getWritePointer (0), out.getWritePointer (1), out.getNumSamples());
    else
        r.processMono (out.getWritePointer (0), out.getNumSamples());
    return out;
}

//==============================================================================
Buffer stutter (const Buffer& in, double sr, double bpm, double div, float intensity, int& leadIn)
{
    const int n = in.getNumSamples(), nc = in.getNumChannels();
    const int slice = juce::jmin (n, beatsToSamples (div, sr, bpm));
    const int repeats = 2 + (int) std::round (intensity * 6.0f);
    const int fade = juce::jmin (slice / 4, (int) (0.003 * sr));

    Buffer piece (nc, slice);
    for (int ch = 0; ch < nc; ++ch) piece.copyFrom (ch, 0, in, ch, 0, slice);
    fadeEdges (piece, fade);

    Buffer out (nc, repeats * slice + n);
    out.clear();
    for (int r = 0; r < repeats; ++r)
    {
        const float g = 0.75f + 0.25f * (float) r / (float) juce::jmax (1, repeats - 1);
        for (int ch = 0; ch < nc; ++ch) out.addFrom (ch, r * slice, piece, ch, 0, slice, g);
    }
    for (int ch = 0; ch < nc; ++ch) out.addFrom (ch, repeats * slice, in, ch, 0, n);

    leadIn = repeats * slice;
    return out;
}

Buffer stutterBuild (const Buffer& in, double sr, double bpm, double div, float intensity)
{
    const int n = in.getNumSamples(), nc = in.getNumChannels();
    Buffer out (nc, n);
    out.clear();

    int pos = 0;
    while (pos < n)
    {
        const double p = (double) pos / n;
        const double d = p < 0.5 ? div : (p < 0.75 ? div * 0.5 : div * 0.25);
        const int slice = juce::jmin (n, beatsToSamples (d, sr, bpm));
        const int len = juce::jmin (slice, n - pos);
        const int fade = juce::jmin (len / 4, (int) (0.003 * sr));
        for (int ch = 0; ch < nc; ++ch) out.copyFrom (ch, pos, in, ch, 0, len);
        if (fade > 0)
        {
            out.applyGainRamp (pos, fade, 0.0f, 1.0f);
            out.applyGainRamp (pos + len - fade, fade, 1.0f, 0.0f);
        }
        pos += len;
    }

    out.applyGainRamp (0, n, 0.55f, 1.0f);
    const double top = 300.0 + 2500.0 * intensity;
    filterSweep (out, sr, true, [top] (double p) { return 60.0 * std::pow (top / 60.0, p * p); });
    return out;
}

Buffer riser (const Buffer& in, double sr, float intensity)
{
    const int n = in.getNumSamples(), nc = in.getNumChannels();
    const double semis = 3.0 + 9.0 * intensity;

    std::vector<double> positions;
    positions.reserve ((size_t) n);
    double x = 0.0;
    while (x < n - 1)
    {
        positions.push_back (x);
        const double p = x / n;
        x += std::pow (2.0, semis * p * p / 12.0);
    }

    Buffer dry = resampleAt (in, positions);
    const int m = dry.getNumSamples();
    dry.applyGainRamp (0, m, 0.6f, 1.0f);
    const double top = 400.0 + 2600.0 * intensity;
    filterSweep (dry, sr, true, [top] (double p) { return 80.0 * std::pow (top / 80.0, p * p); });

    const int tail = (int) (1.5 * sr);
    Buffer out (nc, m + tail);
    out.clear();
    for (int ch = 0; ch < nc; ++ch) out.copyFrom (ch, 0, dry, ch, 0, m);

    Buffer wet = reverbWet (out, sr, 0.85f, 0.4f);
    const float wetMax = 0.3f + 0.5f * intensity;
    wet.applyGainRamp (0, m, 0.05f, wetMax);
    wet.applyGain (m, tail, wetMax);
    for (int ch = 0; ch < nc; ++ch) out.addFrom (ch, 0, wet, ch, 0, m + tail);

    fadeOutTail (out, (int) (0.6 * sr));
    return out;
}

Buffer reverseSwell (const Buffer& in, double sr, double bpm, double div, float intensity, int& leadIn)
{
    const int n = in.getNumSamples(), nc = in.getNumChannels();
    const int T = beatsToSamples (div * (0.5 + intensity), sr, bpm);

    Buffer rev (nc, n + T);
    rev.clear();
    for (int ch = 0; ch < nc; ++ch) rev.copyFrom (ch, 0, in, ch, 0, n);
    rev.reverse (0, n);

    Buffer wet = reverbWet (rev, sr, 0.9f, 0.3f);
    wet.reverse (0, n + T);

    // la cola invertida sube hasta la frase; después baja para no ensuciar
    const int r = juce::jmin (beatsToSamples (1.0, sr, bpm), n);
    wet.applyGainRamp (T, r, 1.0f, 0.2f);
    if (n - r > 0) wet.applyGain (T + r, n - r, 0.2f);
    staticFilter (wet, sr, true, 250.0);

    Buffer out (nc, n + T);
    out.clear();
    for (int ch = 0; ch < nc; ++ch)
    {
        out.addFrom (ch, 0, wet, ch, 0, n + T, 0.45f);
        out.addFrom (ch, T, in, ch, 0, n);
    }
    leadIn = T;
    return out;
}

Buffer reverse (const Buffer& in)
{
    Buffer out;
    out.makeCopyOf (in);
    out.reverse (0, out.getNumSamples());
    return out;
}

Buffer tapeStop (const Buffer& in, float intensity)
{
    const int n = in.getNumSamples();
    const double frac = 0.2 + 0.6 * intensity;
    const double s0 = n * (1.0 - frac);
    const double L = juce::jmax (1.0, (n - 1) - s0);

    std::vector<double> positions;
    std::vector<float> gains;
    positions.reserve ((size_t) n * 2);
    gains.reserve ((size_t) n * 2);
    double x = 0.0;
    double rate = 1.0;
    while (x < n - 1 && positions.size() < (size_t) n * 4)
    {
        positions.push_back (x);
        gains.push_back ((float) juce::jmin (1.0, rate * 4.0)); // se apaga al frenarse
        rate = 1.0;
        if (x > s0)
        {
            const double q = (x - s0) / L;
            rate = std::sqrt (juce::jmax (0.0, 1.0 - q)); // desaceleración constante
            if (rate < 0.004) break;
        }
        x += juce::jmax (rate, 0.004);
    }
    Buffer out = resampleAt (in, positions);
    for (int ch = 0; ch < out.getNumChannels(); ++ch)
    {
        auto* d = out.getWritePointer (ch);
        for (size_t i = 0; i < gains.size(); ++i) d[i] *= gains[i];
    }
    return out;
}

Buffer gate (const Buffer& in, double sr, double bpm, double div, float intensity)
{
    Buffer out;
    out.makeCopyOf (in);
    const int n = out.getNumSamples();
    const int step = juce::jmax (8, beatsToSamples (div, sr, bpm));
    const int open = step / 2;
    const int smooth = juce::jmax (1, juce::jmin (open / 2, (int) (0.002 * sr)));
    const float closed = 1.0f - intensity;

    for (int i = 0; i < n; ++i)
    {
        const int ph = i % step;
        float g = ph < open ? 1.0f : closed;
        if (ph < smooth)
            g = closed + (1.0f - closed) * (float) ph / (float) smooth;
        else if (ph >= open && ph < open + smooth)
            g = 1.0f - (1.0f - closed) * (float) (ph - open) / (float) smooth;
        for (int ch = 0; ch < out.getNumChannels(); ++ch)
            out.getWritePointer (ch)[i] *= g;
    }
    return out;
}

Buffer echoThrow (const Buffer& in, double sr, double bpm, double div, float intensity)
{
    const int n = in.getNumSamples(), nc = in.getNumChannels();
    const int D = beatsToSamples (div, sr, bpm);
    const float fb = 0.35f + 0.4f * intensity;
    const int tail = juce::jmin (beatsToSamples (8.0, sr, bpm), (int) (10.0 * sr));
    const int m = n + tail;

    // el envío se abre en el último 40% (la última palabra)
    std::vector<float> send ((size_t) m, 0.0f);
    const int s0 = (int) (n * 0.6);
    for (int i = s0; i < n; ++i)
    {
        float v = 0.0f;
        for (int ch = 0; ch < nc; ++ch) v += in.getSample (ch, i);
        send[(size_t) i] = v / (float) nc * (float) (i - s0) / (float) juce::jmax (1, n - s0);
    }

    Buffer wet (nc, m);
    wet.clear();
    if (nc >= 2)
    {
        auto* L = wet.getWritePointer (0);
        auto* R = wet.getWritePointer (1);
        for (int i = D; i < m; ++i)
        {
            L[i] = send[(size_t) (i - D)] + fb * R[i - D];
            R[i] = fb * L[i - D];
        }
    }
    else
    {
        auto* W = wet.getWritePointer (0);
        for (int i = D; i < m; ++i) W[i] = send[(size_t) (i - D)] + fb * W[i - D];
    }
    staticFilter (wet, sr, true, 300.0);
    staticFilter (wet, sr, false, 5000.0);

    Buffer out (nc, m);
    out.clear();
    for (int ch = 0; ch < nc; ++ch)
    {
        out.copyFrom (ch, 0, in, ch, 0, n);
        out.addFrom (ch, 0, wet, ch, 0, m, 0.8f);
    }
    fadeOutTail (out, (int) (0.5 * sr));
    return out;
}

Buffer radio (const Buffer& in, double sr, float intensity)
{
    Buffer out;
    out.makeCopyOf (in);
    staticFilter (out, sr, true, 450.0, 0.9);
    staticFilter (out, sr, true, 450.0, 0.9);
    staticFilter (out, sr, false, 2800.0, 0.9);
    staticFilter (out, sr, false, 2800.0, 0.9);
    const float drive = 1.0f + 5.0f * intensity;
    for (int ch = 0; ch < out.getNumChannels(); ++ch)
    {
        auto* d = out.getWritePointer (ch);
        for (int i = 0; i < out.getNumSamples(); ++i) d[i] = std::tanh (d[i] * drive);
    }
    const float rIn = rms (in), rOut = rms (out);
    if (rOut > 1.0e-6f) out.applyGain (rIn / rOut);
    return out;
}
} // namespace

//==============================================================================
const std::vector<Preset>& getPresets()
{
    static const std::vector<Preset> presets {
        { "Stutter 1/8",                 EffectType::Stutter,      0.5,  0.5f },
        { "Stutter 1/16",                EffectType::Stutter,      0.25, 0.6f },
        { "Stutter Build (acelerado)",   EffectType::StutterBuild, 0.5,  0.7f },
        { "Riser suave",                 EffectType::Riser,        1.0,  0.35f },
        { "Riser al drop",               EffectType::Riser,        1.0,  1.0f },
        { "Reverse Swell",               EffectType::ReverseSwell, 1.0,  0.5f },
        { "Reverso",                     EffectType::Reverse,      1.0,  0.5f },
        { "Tape Stop",                   EffectType::TapeStop,     1.0,  0.5f },
        { "Gate 1/16",                   EffectType::Gate,         0.25, 0.9f },
        { "Gate 1/8",                    EffectType::Gate,         0.5,  0.9f },
        { "Echo Throw 1/8 punteado",     EffectType::EchoThrow,    0.75, 0.6f },
        { "Echo Throw 1/4",              EffectType::EchoThrow,    1.0,  0.6f },
        { "Radio / Tel\xc3\xa9" "fono",  EffectType::Radio,        1.0,  0.5f },
    };
    return presets;
}

RenderResult render (const juce::AudioBuffer<float>& phrase, double sr, double bpm,
                     const Preset& preset, float intensity)
{
    RenderResult result;
    if (phrase.getNumSamples() < 64 || phrase.getNumChannels() == 0)
    {
        result.audio.makeCopyOf (phrase);
        return result;
    }

    intensity = juce::jlimit (0.0f, 1.0f, intensity);
    if (bpm <= 0.0) bpm = 120.0;
    int lead = 0;

    switch (preset.type)
    {
        case EffectType::Stutter:      result.audio = stutter (phrase, sr, bpm, preset.division, intensity, lead); break;
        case EffectType::StutterBuild: result.audio = stutterBuild (phrase, sr, bpm, preset.division, intensity); break;
        case EffectType::Riser:        result.audio = riser (phrase, sr, intensity); break;
        case EffectType::ReverseSwell: result.audio = reverseSwell (phrase, sr, bpm, preset.division, intensity, lead); break;
        case EffectType::Reverse:      result.audio = reverse (phrase); break;
        case EffectType::TapeStop:     result.audio = tapeStop (phrase, intensity); break;
        case EffectType::Gate:         result.audio = gate (phrase, sr, bpm, preset.division, intensity); break;
        case EffectType::EchoThrow:    result.audio = echoThrow (phrase, sr, bpm, preset.division, intensity); break;
        case EffectType::Radio:        result.audio = radio (phrase, sr, intensity); break;
    }

    fadeEdges (result.audio, (int) (0.002 * sr));
    preventClipping (result.audio);
    result.leadInSamples = lead;
    return result;
}
} // namespace voxfx
