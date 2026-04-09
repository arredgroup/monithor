#include "PersonalMixEngine.h"
#include <cmath>

PersonalMixEngine::PersonalMixEngine() = default;

void PersonalMixEngine::prepare(int numCh, int bs)
{
    numChannels = numCh;
    blockSize   = bs;
}

void PersonalMixEngine::renderMixes(
    const std::vector<juce::AudioBuffer<float>>& processedChannels,
    const std::vector<std::shared_ptr<ClientSession>>& sessions,
    int numSamples)
{
    // Resize client mix buffers and EQ state if session count changed
    while ((int)clientMixes.size() < (int)sessions.size())
    {
        clientMixes.emplace_back(2, blockSize);
        eqStates.emplace_back();
    }

    for (int si = 0; si < (int)sessions.size(); ++si)
    {
        auto& session = *sessions[si];
        auto& mix     = clientMixes[si];
        mix.clear();

        // Sum all channels into this client's stereo mix
        for (int ch = 0; ch < (int)processedChannels.size(); ++ch)
        {
            if (session.isChannelMuted(ch)) continue;

            float volume = session.getChannelVolume(ch);
            float pan    = session.getChannelPan(ch);   // -1 left, +1 right

            // Constant-power panning
            float gainL = volume * std::cos((pan + 1.0f) * juce::MathConstants<float>::pi / 4.0f);
            float gainR = volume * std::sin((pan + 1.0f) * juce::MathConstants<float>::pi / 4.0f);

            const auto& src = processedChannels[ch];
            if (src.getNumSamples() < numSamples) continue;

            mix.addFrom(0, 0, src, 0, 0, numSamples, gainL);
            mix.addFrom(1, 0, src, 1, 0, numSamples, gainR);
        }

        // Apply EQ
        applyEQ(mix, si, session, numSamples);

        // Apply compressor if enabled
        CompressorState comp = session.getCompressor();
        if (comp.enabled)
            applyCompressor(mix, comp, numSamples);
    }
}

const juce::AudioBuffer<float>& PersonalMixEngine::getMixForClient(int idx) const
{
    return clientMixes[idx];
}

void PersonalMixEngine::applyEQ(juce::AudioBuffer<float>& buffer, int clientIdx,
                                 const ClientSession& session, int numSamples)
{
    auto& state = eqStates[clientIdx];

    for (int b = 0; b < ClientSession::kNumEQBands; ++b)
    {
        float gainDb = session.getEQBand(b);
        // Only update filter coefficients if gain changed
        if (std::abs(gainDb - state.lastGains[b]) > 0.01f)
        {
            float freq = ClientSession::kEQFrequencies[b];
            auto coeff = juce::IIRCoefficients::makePeakFilter(sampleRate, freq, 0.7f, gainDb);
            state.filtersL[b].setCoefficients(coeff);
            state.filtersR[b].setCoefficients(coeff);
            state.lastGains[b] = gainDb;
        }

        auto* L = buffer.getWritePointer(0);
        auto* R = buffer.getWritePointer(1);
        state.filtersL[b].processSamples(L, numSamples);
        state.filtersR[b].processSamples(R, numSamples);
    }
}

void PersonalMixEngine::applyCompressor(juce::AudioBuffer<float>& buffer,
                                         const CompressorState& comp, int numSamples)
{
    // Simple feed-forward RMS compressor
    float thresholdLinear = std::pow(10.0f, comp.threshold / 20.0f);
    float ratio           = comp.ratio;
    float attackCoeff     = std::exp(-1.0f / (sampleRate * comp.attack  / 1000.0f));
    float releaseCoeff    = std::exp(-1.0f / (sampleRate * comp.release / 1000.0f));

    static float envelope = 0.0f;

    for (int n = 0; n < numSamples; ++n)
    {
        float L   = buffer.getSample(0, n);
        float R   = buffer.getSample(1, n);
        float rms = std::sqrt((L * L + R * R) * 0.5f);

        float coeff  = (rms > envelope) ? attackCoeff : releaseCoeff;
        envelope     = coeff * envelope + (1.0f - coeff) * rms;

        float gainReduction = 1.0f;
        if (envelope > thresholdLinear)
            gainReduction = thresholdLinear / envelope *
                            std::pow(envelope / thresholdLinear, 1.0f / ratio);

        buffer.setSample(0, n, L * gainReduction);
        buffer.setSample(1, n, R * gainReduction);
    }
}
