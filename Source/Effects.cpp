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

// LARGO: 0 -> x0.25, 0.5 -> x1, 1 -> x4
double stretch (float length) { return std::pow (4.0, 2.0 * juce::jlimit (0.0f, 1.0f, length) - 1.0); }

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

Buffer riser (const Buffer& in, double sr, float intensity, double k)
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

    const int tail = (int) (1.5 * k * sr);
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

Buffer reverseSwell (const Buffer& in, double sr, double bpm, double beats, float intensity, int& leadIn)
{
    const int n = in.getNumSamples(), nc = in.getNumChannels();
    const int T = beatsToSamples (beats, sr, bpm);

    // reverb más larga cuanto más largo el swell, para que la cola cubra todo T
    const float room = (float) juce::jlimit (0.86, 0.975, 0.86 + 0.03 * beats);
    Buffer rev (nc, n + T);
    rev.clear();
    for (int ch = 0; ch < nc; ++ch) rev.copyFrom (ch, 0, in, ch, 0, n);
    rev.reverse (0, n);

    Buffer wet = reverbWet (rev, sr, room, 0.3f);
    wet.reverse (0, n + T);

    // entra desde el silencio: curva progresiva (más lenta al principio)
    for (int ch = 0; ch < nc; ++ch)
    {
        auto* d = wet.getWritePointer (ch);
        for (int i = 0; i < T; ++i)
        {
            const float q = (float) i / (float) T;
            d[i] *= q * q * q;
        }
    }
    // al entrar la frase la cola baja para no ensuciar
    const int r = juce::jmin (beatsToSamples (1.0, sr, bpm), n);
    wet.applyGainRamp (T, r, 1.0f, 0.2f);
    if (n - r > 0) wet.applyGain (T + r, n - r, 0.2f);
    staticFilter (wet, sr, true, 250.0);

    // el pico del swell queda a un nivel parejo, sea corto o largo
    const float peak = wet.getMagnitude (0, T);
    const float target = 0.35f + 0.4f * intensity;
    const float g = peak > 1.0e-5f ? target / peak : 1.0f;

    Buffer out (nc, n + T);
    out.clear();
    for (int ch = 0; ch < nc; ++ch)
    {
        out.addFrom (ch, 0, wet, ch, 0, n + T, g);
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

// Envío al efecto: cubre toda la selección (elige justo la palabra que quieres lanzar)
std::vector<float> throwSend (const Buffer& in, int totalLen, double sr)
{
    const int n = in.getNumSamples(), nc = in.getNumChannels();
    std::vector<float> send ((size_t) totalLen, 0.0f);
    const int s0 = 0;
    const int ramp = juce::jmax (1, (int) (0.005 * sr));
    for (int i = s0; i < n; ++i)
    {
        float v = 0.0f;
        for (int ch = 0; ch < nc; ++ch) v += in.getSample (ch, i);
        send[(size_t) i] = v / (float) nc * juce::jmin (1.0f, (float) (i - s0) / (float) ramp);
    }
    return send;
}

Buffer withDry (const Buffer& in, int totalLen, int offset = 0)
{
    Buffer out (in.getNumChannels(), totalLen);
    out.clear();
    for (int ch = 0; ch < in.getNumChannels(); ++ch)
        out.copyFrom (ch, offset, in, ch, 0, juce::jmin (in.getNumSamples(), totalLen - offset));
    return out;
}

void pingPong (Buffer& wet, const std::vector<float>& send, int D, float fb)
{
    const int m = wet.getNumSamples();
    if (wet.getNumChannels() >= 2)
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
}

Buffer delayThrow (const Buffer& in, double sr, double bpm, double div, float intensity, bool filtered, double k)
{
    const int n = in.getNumSamples(), nc = in.getNumChannels();
    const int D = beatsToSamples (div, sr, bpm);
    const float fb = (float) juce::jlimit (0.2, 0.9, (0.35 + 0.4 * intensity) * (0.85 + 0.15 * k));
    const int tail = juce::jmin (beatsToSamples (8.0 * k, sr, bpm), (int) (20.0 * sr));
    const int m = n + tail;

    const auto send = throwSend (in, m, sr);
    Buffer wet (nc, m);
    wet.clear();
    pingPong (wet, send, D, fb);
    staticFilter (wet, sr, true, filtered ? 700.0 : 300.0);
    staticFilter (wet, sr, false, filtered ? 2500.0 : 5000.0);
    if (filtered)
        for (int ch = 0; ch < nc; ++ch)
        {
            auto* d = wet.getWritePointer (ch);
            for (int i = 0; i < m; ++i) d[i] = std::tanh (d[i] * 2.5f) * 0.6f;
        }

    Buffer out = withDry (in, m);
    for (int ch = 0; ch < nc; ++ch) out.addFrom (ch, 0, wet, ch, 0, m, 0.55f);
    fadeOutTail (out, (int) (0.5 * sr));
    return out;
}

Buffer reverbThrow (const Buffer& in, double sr, double bpm, float intensity, bool longTail, double k)
{
    const int n = in.getNumSamples(), nc = in.getNumChannels();
    const int tail = juce::jmin (beatsToSamples ((longTail ? 12.0 : 6.0) * k, sr, bpm), (int) (24.0 * sr));
    const int m = n + tail;

    const auto send = throwSend (in, m, sr);
    Buffer sendBuf (nc, m);
    for (int ch = 0; ch < nc; ++ch)
        juce::FloatVectorOperations::copy (sendBuf.getWritePointer (ch), send.data(), m);

    const int pre = 0; // sin pre-delay: la reverb entra junto con la palabra
    Buffer delayed (nc, m);
    delayed.clear();
    for (int ch = 0; ch < nc; ++ch) delayed.copyFrom (ch, pre, sendBuf, ch, 0, m - pre);

    const float room = (float) juce::jlimit (0.8, 0.98, (longTail ? 0.97 : 0.9) + 0.02 * (k - 1.0));
    Buffer wet = reverbWet (delayed, sr, room, 0.35f);
    staticFilter (wet, sr, true, 350.0);
    staticFilter (wet, sr, false, 7000.0);

    Buffer out = withDry (in, m);
    for (int ch = 0; ch < nc; ++ch) out.addFrom (ch, 0, wet, ch, 0, m, 0.18f + 0.3f * intensity);
    fadeOutTail (out, juce::jmin (tail, (int) ((longTail ? 2.0 : 1.0) * k * sr)));
    return out;
}

// Pitch shifter de dos cabezales (mantiene la duración)
Buffer pitchShift (const Buffer& in, double sr, double semis)
{
    const int n = in.getNumSamples();
    const double ratio = std::pow (2.0, semis / 12.0);
    const double W = 0.06 * sr;
    Buffer out (in.getNumChannels(), n);
    out.clear();
    for (int ch = 0; ch < in.getNumChannels(); ++ch)
    {
        const auto* src = in.getReadPointer (ch);
        auto* dst = out.getWritePointer (ch);
        double phase = 0.0;
        for (int i = 0; i < n; ++i)
        {
            float s = 0.0f;
            for (int k = 0; k < 2; ++k)
            {
                double f = phase + 0.5 * k;
                f -= std::floor (f);
                const double d = f * W;
                const float g = (float) std::pow (std::sin (juce::MathConstants<double>::pi * f), 2.0);
                s += g * readLinear (src, n, i + W * 0.5 - d);
            }
            dst[i] = s;
            phase += (1.0 - ratio) / W;
            phase -= std::floor (phase);
        }
    }
    return out;
}

Buffer longRiser (const Buffer& in, double sr, double bpm, double beats, float intensity)
{
    const int n = in.getNumSamples(), nc = in.getNumChannels();
    const int T = beatsToSamples (beats, sr, bpm);
    const int L = n + T;
    const double S = 7.0 + 5.0 * intensity;
    const int srcLen = (int) (L * std::pow (2.0, S / 12.0)) + (int) sr;

    // congelar la voz dentro de una reverb
    Buffer pad (juce::jmax (2, nc), srcLen);
    pad.clear();
    for (int ch = 0; ch < pad.getNumChannels(); ++ch)
        pad.copyFrom (ch, 0, in, juce::jmin (ch, nc - 1), 0, n);
    juce::Reverb r;
    juce::Reverb::Parameters p;
    p.roomSize = 0.95f; p.damping = 0.5f; p.wetLevel = 0.6f; p.dryLevel = 0.0f; p.width = 1.0f; p.freezeMode = 0.0f;
    r.setParameters (p);
    r.setSampleRate (sr);
    const int freezeAt = juce::jmax (1, n - (int) (0.15 * sr));
    r.processStereo (pad.getWritePointer (0), pad.getWritePointer (1), freezeAt);
    p.freezeMode = 1.0f;
    r.setParameters (p);
    r.processStereo (pad.getWritePointer (0) + freezeAt, pad.getWritePointer (1) + freezeAt, srcLen - freezeAt);

    // sube de tono a lo largo de todo el riser
    std::vector<double> positions;
    positions.reserve ((size_t) L);
    double x = 0.0;
    for (int t = 0; t < L; ++t)
    {
        positions.push_back (x);
        const double q = (double) t / L;
        x += std::pow (2.0, S * q * q / 12.0);
    }
    Buffer swell = resampleAt (pad, positions);
    for (int i = 0; i < L; ++i)
    {
        const float q = (float) i / (float) L;
        const float g = 0.45f + 0.55f * q * q; // el efecto se oye desde el inicio y crece
        for (int ch = 0; ch < swell.getNumChannels(); ++ch) swell.getWritePointer (ch)[i] *= g;
    }
    const double top = 600.0 + 2400.0 * intensity;
    filterSweep (swell, sr, true, [top] (double q) { return 100.0 * std::pow (top / 100.0, q * q); });

    // capa de ruido que crece (el "whoosh")
    juce::Random rnd (21);
    Buffer noise (swell.getNumChannels(), L);
    for (int ch = 0; ch < noise.getNumChannels(); ++ch)
        for (int i = 0; i < L; ++i)
        {
            const float q = (float) i / (float) L;
            noise.setSample (ch, i, (rnd.nextFloat() * 2.0f - 1.0f) * q * q * q * 0.12f * intensity);
        }
    filterSweep (noise, sr, true, [] (double q) { return 400.0 * std::pow (20.0, q); });
    for (int ch = 0; ch < swell.getNumChannels(); ++ch) swell.addFrom (ch, 0, noise, ch, 0, L);

    Buffer out = withDry (in, L);
    for (int ch = 0; ch < nc; ++ch) out.addFrom (ch, 0, swell, ch, 0, L, 0.5f);
    return out;
}

Buffer travis (const Buffer& in, double sr, double bpm, float intensity, bool adlib, double k)
{
    const int n = in.getNumSamples(), nc = in.getNumChannels();
    const int tail = juce::jmin (beatsToSamples (6.0 * k, sr, bpm), (int) (20.0 * sr));
    const int m = n + tail;

    Buffer layers (nc, m);
    layers.clear();
    Buffer down = pitchShift (in, sr, -12.0);
    staticFilter (down, sr, false, 3000.0);
    for (int ch = 0; ch < nc; ++ch) layers.addFrom (ch, 0, down, ch, 0, n, adlib ? 0.55f : 0.45f);

    if (adlib)
    {
        Buffer up = pitchShift (in, sr, 12.0);
        for (int ch = 0; ch < nc; ++ch) layers.addFrom (ch, 0, up, ch, 0, n, 0.35f);
        staticFilter (layers, sr, true, 300.0);
        staticFilter (layers, sr, false, 4500.0);
    }
    else if (nc >= 2)
    {
        // doble con chorus: copias apenas desafinadas, una a cada lado
        Buffer l = pitchShift (in, sr, 0.15), r = pitchShift (in, sr, -0.15);
        const int d = (int) (0.018 * sr);
        layers.addFrom (0, d, l, 0, 0, n, 0.35f);
        layers.addFrom (1, d, r, 1, 0, n, 0.35f);
    }

    // envío a reverb oscura y delay ping-pong (voz + capas)
    Buffer send = withDry (in, m);
    for (int ch = 0; ch < nc; ++ch) send.addFrom (ch, 0, layers, ch, 0, m);
    Buffer verb = reverbWet (send, sr, adlib ? 0.93f : 0.9f, 0.7f);
    staticFilter (verb, sr, true, 250.0);
    staticFilter (verb, sr, false, 4000.0);

    std::vector<float> mono ((size_t) m, 0.0f);
    for (int i = 0; i < m; ++i)
    {
        float v = 0.0f;
        for (int ch = 0; ch < nc; ++ch) v += send.getSample (ch, i);
        mono[(size_t) i] = v / (float) nc;
    }
    Buffer echo (nc, m);
    echo.clear();
    pingPong (echo, mono, beatsToSamples (adlib ? 0.75 : 1.0, sr, bpm), adlib ? 0.5f : 0.35f);
    staticFilter (echo, sr, true, 400.0);
    staticFilter (echo, sr, false, 4000.0);

    const float amt = 0.4f + 0.6f * intensity;
    Buffer out = withDry (in, m);
    for (int ch = 0; ch < nc; ++ch)
    {
        out.addFrom (ch, 0, layers, ch, 0, m, amt);
        out.addFrom (ch, 0, verb, ch, 0, m, 0.25f * amt);
        out.addFrom (ch, 0, echo, ch, 0, m, 0.2f * amt);
    }
    fadeOutTail (out, (int) (1.0 * sr));
    return out;
}

Buffer octaveDouble (const Buffer& in, double sr, float intensity, bool up)
{
    Buffer layer = pitchShift (in, sr, up ? 12.0 : -12.0);
    staticFilter (layer, sr, up, up ? 250.0 : 3500.0); // agudas: quita graves; graves: quita agudos
    Buffer out;
    out.makeCopyOf (in);
    for (int ch = 0; ch < out.getNumChannels(); ++ch)
        out.addFrom (ch, 0, layer, ch, 0, out.getNumSamples(), 0.25f + 0.6f * intensity);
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
    using T = EffectType;
    static const char* cut   = "STUTTER Y CORTES";
    static const char* rise  = "RISERS";
    static const char* thr   = "THROWS";
    static const char* style = "ESTILO Y CAPAS";
    static const std::vector<Preset> presets {
        { "Stutter 1/8",                    cut,   T::Stutter,      0.5,  0.5f },
        { "Stutter 1/16",                   cut,   T::Stutter,      0.25, 0.6f },
        { "Stutter Build (acelerado)",      cut,   T::StutterBuild, 0.5,  0.7f },
        { "Gate 1/16",                      cut,   T::Gate,         0.25, 0.9f },
        { "Gate 1/8",                       cut,   T::Gate,         0.5,  0.9f },
        { "Tape Stop",                      cut,   T::TapeStop,     1.0,  0.5f },
        { "Reverso",                        cut,   T::Reverse,      1.0,  0.5f },

        { "Riser corto",                    rise,  T::Riser,        1.0,  0.6f },
        { "Riser largo 1 comp\xc3\xa1s",    rise,  T::LongRiser,    4.0,  0.6f },
        { "Riser largo 2 compases",         rise,  T::LongRiser,    8.0,  0.7f },
        { "Riser largo 4 compases",         rise,  T::LongRiser,    16.0, 0.8f },
        { "Reverse Swell",                  rise,  T::ReverseSwell, 1.0,  0.5f },

        { "Reverb Throw corto",             thr,   T::ReverbThrow,  1.0,  0.5f, 0 },
        { "Reverb Throw largo",             thr,   T::ReverbThrow,  1.0,  0.6f, 1 },
        { "Delay Throw 1/8 punteado",       thr,   T::DelayThrow,   0.75, 0.6f, 0 },
        { "Delay Throw 1/4",                thr,   T::DelayThrow,   1.0,  0.6f, 0 },
        { "Delay Throw 1/2",                thr,   T::DelayThrow,   2.0,  0.5f, 0 },
        { "Delay Throw filtrado",           thr,   T::DelayThrow,   0.75, 0.6f, 1 },

        { "Estilo Travis: Space",           style, T::TravisSpace,  1.0,  0.5f },
        { "Estilo Travis: Adlib",           style, T::TravisAdlib,  1.0,  0.5f },
        { "Octava abajo (doble)",           style, T::OctaveDouble, 1.0,  0.5f, 0 },
        { "Octava arriba (doble)",          style, T::OctaveDouble, 1.0,  0.4f, 1 },
        { "Radio / Tel\xc3\xa9" "fono",     style, T::Radio,        1.0,  0.5f },
    };
    return presets;
}

RenderResult render (const juce::AudioBuffer<float>& phrase, double sr, double bpm,
                     const Preset& preset, float intensity, float length)
{
    RenderResult result;
    const double k = stretch (length);
    if (phrase.getNumSamples() < 64 || phrase.getNumChannels() == 0)
    {
        result.audio.makeCopyOf (phrase);
        return result;
    }

    intensity = juce::jlimit (0.0f, 1.0f, intensity);
    if (bpm <= 0.0) bpm = 120.0;
    int lead = 0;
    bool separable = false; // ¿el resultado es "voz original + efecto"?

    using T = EffectType;
    switch (preset.type)
    {
        case T::Stutter:      result.audio = stutter (phrase, sr, bpm, preset.beats, intensity, lead); break;
        case T::StutterBuild: result.audio = stutterBuild (phrase, sr, bpm, preset.beats, intensity); break;
        case T::Gate:         result.audio = gate (phrase, sr, bpm, preset.beats, intensity); break;
        case T::TapeStop:     result.audio = tapeStop (phrase, intensity); break;
        case T::Reverse:      result.audio = reverse (phrase); break;
        case T::Riser:        result.audio = riser (phrase, sr, intensity, k); break;
        case T::LongRiser:    result.audio = longRiser (phrase, sr, bpm, lengthInBeats (preset, length), intensity); separable = true; break;
        case T::ReverseSwell: result.audio = reverseSwell (phrase, sr, bpm, lengthInBeats (preset, length), intensity, lead); separable = true; break;
        case T::ReverbThrow:  result.audio = reverbThrow (phrase, sr, bpm, intensity, preset.variant == 1, k); separable = true; break;
        case T::DelayThrow:   result.audio = delayThrow (phrase, sr, bpm, preset.beats, intensity, preset.variant == 1, k); separable = true; break;
        case T::TravisSpace:  result.audio = travis (phrase, sr, bpm, intensity, false, k); separable = true; break;
        case T::TravisAdlib:  result.audio = travis (phrase, sr, bpm, intensity, true, k); separable = true; break;
        case T::OctaveDouble: result.audio = octaveDouble (phrase, sr, intensity, preset.variant == 1); separable = true; break;
        case T::Radio:        result.audio = radio (phrase, sr, intensity); break;
    }

    // Solo efecto = resultado menos la voz original en su misma posición
    if (separable)
    {
        result.wet.makeCopyOf (result.audio);
        const int len = juce::jmin (phrase.getNumSamples(), result.wet.getNumSamples() - lead);
        for (int ch = 0; ch < result.wet.getNumChannels(); ++ch)
            result.wet.addFrom (ch, lead, phrase, juce::jmin (ch, phrase.getNumChannels() - 1), 0, len, -1.0f);
    }

    const int edge = (int) (0.002 * sr);
    fadeEdges (result.audio, edge);
    const float peak = result.audio.getMagnitude (0, result.audio.getNumSamples());
    if (peak > 0.98f) result.audio.applyGain (0.98f / peak);
    if (result.hasWetOnly())
    {
        fadeEdges (result.wet, edge);
        preventClipping (result.wet);
    }
    result.leadInSamples = lead;
    return result;
}
} // namespace voxfx

namespace voxfx
{
double lengthInBeats (const Preset& p, float length)
{
    const double k = stretch (length);
    switch (p.type)
    {
        case EffectType::ReverseSwell: return 2.0 * k;                         // 0.5 a 8 tiempos
        case EffectType::LongRiser:    return juce::jmax (1.0, p.beats * k);   // según el preset
        case EffectType::ReverbThrow:  return (p.variant == 1 ? 12.0 : 6.0) * k;
        case EffectType::DelayThrow:   return 8.0 * k;
        case EffectType::TravisSpace:
        case EffectType::TravisAdlib:  return 6.0 * k;
        default: return 0.0;
    }
}
} // namespace voxfx
