// Prueba offline: genera una "voz" sintética, aplica cada preset y guarda WAVs.
#include <juce_audio_formats/juce_audio_formats.h>
#include "../Source/Effects.h"
#include <cmath>
#include <iostream>

int main (int argc, char** argv)
{
    const double sr = 48000.0, bpm = 140.0;
    const int n = (int) (sr * 2.5);
    juce::AudioBuffer<float> voice (2, n);

    // 4 "sílabas" con armónicos, vibrato y una formante simple
    for (int i = 0; i < n; ++i)
    {
        const double t = i / sr;
        const double syl = std::fmod (t, 0.6);
        const double env = syl < 0.45 ? std::sin (juce::MathConstants<double>::pi * syl / 0.45) : 0.0;
        const double f0 = 220.0 * (1.0 + 0.01 * std::sin (2 * juce::MathConstants<double>::pi * 5.5 * t));
        double s = 0.0;
        for (int h = 1; h <= 12; ++h)
        {
            const double fh = f0 * h;
            const double formant = std::exp (-std::pow ((fh - 700.0) / 400.0, 2)) + 0.5 * std::exp (-std::pow ((fh - 1800.0) / 500.0, 2)) + 0.1;
            s += formant / h * std::sin (2 * juce::MathConstants<double>::pi * fh * t);
        }
        const float v = (float) (0.5 * env * s);
        voice.setSample (0, i, v);
        voice.setSample (1, i, v);
    }

    const juce::File outDir (argc > 1 ? juce::String (argv[1]) : juce::File::getCurrentWorkingDirectory().getFullPathName());
    outDir.createDirectory();
    juce::WavAudioFormat wav;
    int failures = 0;

    auto write = [&] (const juce::AudioBuffer<float>& b, const juce::String& name)
    {
        auto f = outDir.getChildFile (juce::File::createLegalFileName (name) + ".wav");
        f.deleteFile();
        std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (f), sr, (unsigned) b.getNumChannels(), 24, {}, 0));
        if (w) w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
    };

    write (voice, "00 original");
    int idx = 1;
    for (auto& p : voxfx::getPresets())
    {
        auto r = voxfx::render (voice, sr, bpm, p, p.defaultIntensity);
        bool bad = false;
        for (int ch = 0; ch < r.audio.getNumChannels(); ++ch)
            for (int i = 0; i < r.audio.getNumSamples(); ++i)
                if (! std::isfinite (r.audio.getSample (ch, i))) bad = true;
        const float peak = r.audio.getMagnitude (0, r.audio.getNumSamples());
        const float rms = r.audio.getRMSLevel (0, 0, r.audio.getNumSamples());
        if (bad || peak > 1.0f || peak < 0.01f) ++failures;
        std::cout << juce::String (p.name).paddedRight (' ', 30) << " len " << juce::String (r.audio.getNumSamples() / sr, 2)
                  << "s  leadIn " << juce::String (r.leadInSamples / sr * bpm / 60.0, 2) << " tiempos  peak "
                  << juce::String (peak, 3) << "  rms " << juce::String (rms, 3) << (bad ? "  NaN!" : "") << "\n";
        if (r.hasWetOnly())
        {
            const float wp = r.wet.getMagnitude (0, r.wet.getNumSamples());
            std::cout << "    solo efecto: peak " << juce::String (wp, 3) << "\n";
            if (wp < 0.005f || wp > 1.0f) ++failures;
            write (r.wet, juce::String (idx).paddedLeft ('0', 2) + "w " + juce::String::fromUTF8 (p.name));
        }
        write (r.audio, juce::String (idx++).paddedLeft ('0', 2) + " " + juce::String::fromUTF8 (p.name));
    }
    // SWELL_CHECK: el reverse swell debe crecer desde el silencio
    for (float len : { 0.25f, 0.5f, 0.9f })
    {
        const voxfx::Preset* sw = nullptr;
        for (auto& p : voxfx::getPresets()) if (p.type == voxfx::EffectType::ReverseSwell) sw = &p;
        auto r = voxfx::render (voice, sr, bpm, *sw, 0.5f, len);
        const int T = r.leadInSamples;
        auto rmsAt = [&] (int a, int b) { return r.audio.getRMSLevel (0, a, juce::jmax (1, b - a)); };
        const float q1 = rmsAt (0, T / 4), q4 = rmsAt (T * 3 / 4, T);
        std::cout << "Reverse Swell LARGO " << len << ": " << juce::String (T / sr * bpm / 60.0, 2) << " tiempos, primer cuarto "
                  << juce::String (q1, 4) << " vs ultimo cuarto " << juce::String (q4, 4) << "\n";
        if (! (q1 < q4 * 0.1f)) ++failures;
    }
    std::cout << (failures == 0 ? "OK" : "FALLAS: " + std::to_string (failures)) << "\n";
    return failures;
}
