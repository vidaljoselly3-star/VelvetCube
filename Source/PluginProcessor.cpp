#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

using namespace juce;

//==============================================================================
AudioProcessorValueTreeState::ParameterLayout VelvetCubeAudioProcessor::createLayout()
{
    std::vector<std::unique_ptr<RangedAudioParameter>> params;

    auto logRange = [] (float lo, float hi)
    {
        return NormalisableRange<float> (
            lo, hi,
            [] (float s, float e, float v) { return s * std::pow (e / s, v); },
            [] (float s, float e, float v) { return std::log (v / s) / std::log (e / s); },
            [] (float s, float e, float v) { return jlimit (s, e, v); });
    };

    auto numeric = [] (const String& s) { return s.retainCharacters ("0123456789.").getFloatValue(); };

    // Time (ms, escala logaritmica)
    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { "time", 1 }, "Time", logRange (5.0f, 1000.0f), 110.0f,
        AudioParameterFloatAttributes()
            .withLabel ("ms")
            .withStringFromValueFunction ([] (float v, int)
                { return v < 100.0f ? String (v, 1) + " ms" : String (roundToInt (v)) + " ms"; })
            .withValueFromStringFunction ([numeric] (const String& s)
                { return jlimit (5.0f, 1000.0f, numeric (s)); })));

    // Time en modo SYNC (valor de nota)
    StringArray noteNames;
    for (auto* n : VelvetCubePresets::noteNames)
        noteNames.add (n);
    params.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "note", 1 }, "Note", noteNames, 3));

    auto pct = [&] (const char* id, const char* name, float def, bool oscAtTop)
    {
        params.push_back (std::make_unique<AudioParameterFloat> (
            ParameterID { id, 1 }, name, NormalisableRange<float> (0.0f, 100.0f, 0.1f), def,
            AudioParameterFloatAttributes()
                .withLabel ("%")
                .withStringFromValueFunction ([oscAtTop] (float v, int)
                    { return (oscAtTop && v >= 97.0f) ? String ("OSC") : String (roundToInt (v)) + " %"; })
                .withValueFromStringFunction ([numeric] (const String& s)
                    { return s.containsIgnoreCase ("osc") ? 100.0f : jlimit (0.0f, 100.0f, numeric (s)); })));
    };

    pct ("feedback", "Feedback", 15.0f, true);
    pct ("mix",      "Mix",      25.0f, false);
    pct ("age",      "Tape Age", 20.0f, false);
    pct ("wow",      "Wow & Flutter", 10.0f, false);

    // Filtros del bucle de feedback
    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { "lowcut", 1 }, "Low Cut", logRange (20.0f, 1000.0f), 30.0f,
        AudioParameterFloatAttributes()
            .withLabel ("Hz")
            .withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + " Hz"; })
            .withValueFromStringFunction ([numeric] (const String& s)
                { return jlimit (20.0f, 1000.0f, numeric (s)); })));

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { "highcut", 1 }, "High Cut", logRange (1000.0f, 20000.0f), 8000.0f,
        AudioParameterFloatAttributes()
            .withLabel ("Hz")
            .withStringFromValueFunction ([] (float v, int) { return String (v / 1000.0f, 1) + " kHz"; })
            .withValueFromStringFunction ([numeric] (const String& s)
                {
                    float x = numeric (s);
                    if (s.containsIgnoreCase ("k") || x <= 20.0f)
                        x *= 1000.0f;
                    return jlimit (1000.0f, 20000.0f, x);
                })));

    params.push_back (std::make_unique<AudioParameterBool> (ParameterID { "sync", 1 },     "Sync",      false));
    params.push_back (std::make_unique<AudioParameterBool> (ParameterID { "pingpong", 1 }, "Ping Pong", false));
    params.push_back (std::make_unique<AudioParameterBool> (ParameterID { "lofi", 1 },     "Lo-Fi",     false));
    params.push_back (std::make_unique<AudioParameterBool> (ParameterID { "bypass", 1 },   "Bypass",    false));

    return { params.begin(), params.end() };
}

//==============================================================================
VelvetCubeAudioProcessor::VelvetCubeAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  AudioChannelSet::stereo(), true)
                          .withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "VelvetCubeState", createLayout())
{
    pTime   = apvts.getRawParameterValue ("time");
    pNote   = apvts.getRawParameterValue ("note");
    pFb     = apvts.getRawParameterValue ("feedback");
    pMix    = apvts.getRawParameterValue ("mix");
    pAge    = apvts.getRawParameterValue ("age");
    pWow    = apvts.getRawParameterValue ("wow");
    pLow    = apvts.getRawParameterValue ("lowcut");
    pHigh   = apvts.getRawParameterValue ("highcut");
    pSync   = apvts.getRawParameterValue ("sync");
    pPing   = apvts.getRawParameterValue ("pingpong");
    pLofi   = apvts.getRawParameterValue ("lofi");
    pBypass = apvts.getRawParameterValue ("bypass");
}

bool VelvetCubeAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    // Estereo estricto
    return layouts.getMainInputChannelSet()  == AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == AudioChannelSet::stereo();
}

void VelvetCubeAudioProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    const int size = nextPowerOfTwo ((int) (sr * 2.3));
    mask = size - 1;
    maxDelaySamples = (int) (sr * 2.0);

    for (auto& b : delayBuf)
        b.assign ((size_t) size, 0.0f);

    wpos = 0;
    firstBlock = true;
    wowPhase = flutPhase = 0.0;
    noiseSm = noiseTarget = 0.0f;
    noiseCount = 0;
    lofiCount = 0;

    hpState.fill (0.0f); lp1.fill (0.0f); lp2.fill (0.0f); tapeLp.fill (0.0f);
    dcX.fill (0.0f); dcY.fill (0.0f); lofiHeld.fill (0.0f);

    fbSm.reset (sr, 0.03);   fbSm.setCurrentAndTargetValue (0.15f);
    mixSm.reset (sr, 0.03);  mixSm.setCurrentAndTargetValue (pMix->load() / 100.0f);
    bypSm.reset (sr, 0.02);  bypSm.setCurrentAndTargetValue (pBypass->load() > 0.5f ? 1.0f : 0.0f);
}

float VelvetCubeAudioProcessor::readHermite (const std::vector<float>& b, float delaySamples) const noexcept
{
    const double pos = (double) wpos - (double) delaySamples;
    const int i = (int) std::floor (pos);
    const float f = (float) (pos - (double) i);

    auto at = [&] (int k) { return b[(size_t) (k & mask)]; };
    const float y0 = at (i - 1), y1 = at (i), y2 = at (i + 1), y3 = at (i + 2);

    const float c0 = y1;
    const float c1 = 0.5f * (y2 - y0);
    const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
    const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
    return ((c3 * f + c2) * f + c1) * f + c0;
}

//==============================================================================
void VelvetCubeAudioProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer&)
{
    ScopedNoDenormals noDenormals;

    const int n = buffer.getNumSamples();
    for (int ch = 2; ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, n);

    if (buffer.getNumChannels() < 2 || delayBuf[0].empty())
        return;

    float* data[2] = { buffer.getWritePointer (0), buffer.getWritePointer (1) };

    const float peakIn = jmax (buffer.getMagnitude (0, 0, n), buffer.getMagnitude (1, 0, n));

    // ---- Parametros ----
    const bool sync   = pSync->load()  > 0.5f;
    const bool pp     = pPing->load()  > 0.5f;
    const bool lofi   = pLofi->load()  > 0.5f;
    const bool bypass = pBypass->load() > 0.5f;

    double bpm = 120.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto b = pos->getBpm())
                if (*b > 20.0)
                    bpm = *b;

    double delayMs = pTime->load();
    if (sync)
    {
        const int idx = jlimit (0, VelvetCubePresets::numNotes - 1, (int) std::round (pNote->load()));
        delayMs = (double) VelvetCubePresets::noteBeats[idx] * 60000.0 / bpm;
    }
    delayMs = jlimit (5.0, 2000.0, delayMs);
    currentDelayMs.store ((float) delayMs);

    const double targetDelay = delayMs * 0.001 * sr;
    if (firstBlock) { smDelay = targetDelay; firstBlock = false; }

    // Glide del tiempo de retardo: da el pitch-bend tipico de una cinta al mover Time
    const double delayCoef = 1.0 - std::exp (-1.0 / (0.1 * sr));

    const float age  = pAge->load() / 100.0f;
    const float wow  = pWow->load() / 100.0f;
    const float mixV = pMix->load() / 100.0f;
    const float fbRaw = pFb->load() / 100.0f;
    const float fbGain = fbRaw < 0.95f ? fbRaw : 0.95f + (fbRaw - 0.95f) * 2.2f; // hasta 1.06 = oscilacion

    fbSm.setTargetValue (fbGain);
    mixSm.setTargetValue (mixV);
    bypSm.setTargetValue (bypass ? 1.0f : 0.0f);

    auto onePole = [this] (float fc)
    {
        fc = jlimit (10.0f, (float) sr * 0.45f, fc);
        return 1.0f - std::exp (-MathConstants<float>::twoPi * fc / (float) sr);
    };

    const float lcCoef  = onePole (pLow->load());
    const float hcFreq  = lofi ? jmin (pHigh->load(), 6500.0f) : pHigh->load();
    const float hcCoef  = onePole (hcFreq);
    const float ageCoef = onePole (jmap (age, 16000.0f, 3500.0f)); // perdida de agudos por desgaste
    const float drive   = 1.0f + age * 2.5f;
    const float bias    = 0.1f * age;                               // asimetria -> armonicos pares
    const float tanhBias = std::tanh (drive * bias);

    const int holdN = jmax (1, (int) std::round (sr / 11000.0));
    const float noiseCoef = 1.0f - std::exp (-1.0f / (0.25f * (float) sr));
    const double wowInc  = MathConstants<double>::twoPi * 0.6 / sr;
    const double flutInc = MathConstants<double>::twoPi * 7.3 / sr;

    for (int i = 0; i < n; ++i)
    {
        smDelay += (targetDelay - smDelay) * delayCoef;

        wowPhase += wowInc;   if (wowPhase  > MathConstants<double>::twoPi) wowPhase  -= MathConstants<double>::twoPi;
        flutPhase += flutInc; if (flutPhase > MathConstants<double>::twoPi) flutPhase -= MathConstants<double>::twoPi;

        if (--noiseCount <= 0)
        {
            noiseCount = (int) (0.37 * sr);
            noiseTarget = rng.nextFloat() * 2.0f - 1.0f;
        }
        noiseSm += (noiseTarget - noiseSm) * noiseCoef;

        const float g  = fbSm.getNextValue();
        const float mx = mixSm.getNextValue();
        const float by = bypSm.getNextValue();

        bool refreshHold = false;
        if (lofi && ++lofiCount >= holdN) { lofiCount = 0; refreshHold = true; }

        const float in[2] = { data[0][i], data[1][i] };
        float processed[2];

        for (int c = 0; c < 2; ++c)
        {
            // Wow (lento + deriva) y flutter (rapido); canales ligeramente descorrelados
            const float modMs = wow * (2.2f * (float) std::sin (wowPhase + c * 0.9)
                                        + 1.0f * noiseSm * (c == 0 ? 1.0f : -1.0f))
                              + wow * 0.18f * (float) std::sin (flutPhase + c * 1.3);

            const float d = jlimit (4.0f, (float) maxDelaySamples, (float) smDelay + modMs * 0.001f * (float) sr);
            float x = readHermite (delayBuf[(size_t) c], d);

            if (lofi)
            {
                if (refreshHold)
                    lofiHeld[(size_t) c] = std::round (x * 512.0f) / 512.0f;
                x = lofiHeld[(size_t) c];
            }

            // High cut (2 polos) + perdida de agudos por edad de cinta
            lp1[(size_t) c] += hcCoef * (x - lp1[(size_t) c]);
            lp2[(size_t) c] += hcCoef * (lp1[(size_t) c] - lp2[(size_t) c]);
            x = lp2[(size_t) c];
            tapeLp[(size_t) c] += ageCoef * (x - tapeLp[(size_t) c]);
            x = tapeLp[(size_t) c];

            // Low cut
            hpState[(size_t) c] += lcCoef * (x - hpState[(size_t) c]);
            x -= hpState[(size_t) c];

            // Saturacion / compresion de cinta
            x = (std::tanh (drive * (x + bias)) - tanhBias) / drive;

            // Bloqueo de DC
            const float y = x - dcX[(size_t) c] + 0.995f * dcY[(size_t) c];
            dcX[(size_t) c] = x;
            dcY[(size_t) c] = y;

            processed[c] = y;
        }

        // Escritura en la linea de retardo (con cruce L<->R en ping pong)
        const float inGain = 1.0f - by;
        float wL, wR;
        if (pp)
        {
            const float mono = 0.5f * (in[0] + in[1]) * inGain;
            wL = mono + processed[1] * g;
            wR = processed[0] * g;
        }
        else
        {
            wL = in[0] * inGain + processed[0] * g;
            wR = in[1] * inGain + processed[1] * g;
        }

        delayBuf[0][(size_t) wpos] = jlimit (-8.0f, 8.0f, wL);
        delayBuf[1][(size_t) wpos] = jlimit (-8.0f, 8.0f, wR);
        wpos = (wpos + 1) & mask;

        // Mezcla dry/wet (potencia constante) y crossfade de bypass
        const float dryG = std::cos (mx * MathConstants<float>::halfPi);
        const float wetG = std::sin (mx * MathConstants<float>::halfPi);

        for (int c = 0; c < 2; ++c)
        {
            const float eff = in[c] * dryG + processed[c] * wetG;
            float out = eff + (in[c] - eff) * by;
            if (! std::isfinite (out)) out = 0.0f;
            data[c][i] = out;
        }
    }

    const float peakOut = jmax (buffer.getMagnitude (0, 0, n), buffer.getMagnitude (1, 0, n));
    inLevel.store  (jmax (peakIn,  inLevel.load()  * 0.85f));
    outLevel.store (jmax (peakOut, outLevel.load() * 0.85f));
}

//==============================================================================
void VelvetCubeAudioProcessor::applyPreset (int index)
{
    if (index < 0 || index >= (int) VelvetCubePresets::presets.size())
        return;

    const auto& p = VelvetCubePresets::presets[(size_t) index];

    auto set = [this] (const char* id, float realValue)
    {
        if (auto* prm = apvts.getParameter (id))
            prm->setValueNotifyingHost (prm->convertTo0to1 (realValue));
    };

    set ("time",     p.timeMs);
    set ("note",     (float) p.note);
    set ("feedback", p.feedback);
    set ("mix",      p.mix);
    set ("age",      p.tapeAge);
    set ("wow",      p.wowFlutter);
    set ("lowcut",   p.lowCutHz);
    set ("highcut",  p.highCutHz);
    set ("sync",     p.sync ? 1.0f : 0.0f);
    set ("pingpong", p.pingPong ? 1.0f : 0.0f);
    set ("lofi",     p.loFi ? 1.0f : 0.0f);

    currentPreset.store (index);
}

//==============================================================================
void VelvetCubeAudioProcessor::getStateInformation (MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("presetIndex", currentPreset.load(), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void VelvetCubeAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto state = ValueTree::fromXml (*xml);
            currentPreset.store ((int) state.getProperty ("presetIndex", 0));
            apvts.replaceState (state);
        }
}

AudioProcessorEditor* VelvetCubeAudioProcessor::createEditor()
{
    return new VelvetCubeAudioProcessorEditor (*this);
}

AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VelvetCubeAudioProcessor();
}
