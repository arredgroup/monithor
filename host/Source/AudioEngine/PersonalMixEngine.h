#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include "../Protocol/ClientSession.h"
#include <vector>
#include <memory>

// Renders one independent stereo mix per connected client.
// Called from the audio thread after all ChannelStrips have been processed.
class PersonalMixEngine
{
public:
    PersonalMixEngine();

    void prepare(int numChannels, int blockSize);

    // Called once per audio callback after all channel strips have processed.
    // processedChannels[i] is the stereo output of channel i.
    // For each session, applies per-channel volume/pan/mute, sums to stereo,
    // then applies the session's EQ and compressor.
    void renderMixes(
        const std::vector<juce::AudioBuffer<float>>& processedChannels,
        const std::vector<std::shared_ptr<ClientSession>>& sessions,
        int numSamples);

    // Returns the rendered stereo mix for a given client (index into sessions).
    const juce::AudioBuffer<float>& getMixForClient(int sessionIndex) const;

private:
    int numChannels = 0;
    int blockSize   = 0;

    // Output buffers: one stereo buffer per client session
    std::vector<juce::AudioBuffer<float>> clientMixes;

    // Simple per-band IIR filter state per client per band
    // (lightweight peaking EQ using JUCE IIR)
    struct EQState
    {
        juce::IIRFilter filtersL[ClientSession::kNumEQBands];
        juce::IIRFilter filtersR[ClientSession::kNumEQBands];
        float lastGains[ClientSession::kNumEQBands] = {};
    };
    std::vector<EQState> eqStates;

    double sampleRate = 48000.0;

    void applyEQ(juce::AudioBuffer<float>& buffer, int clientIdx,
                 const ClientSession& session, int numSamples);
    void applyCompressor(juce::AudioBuffer<float>& buffer,
                         const CompressorState& comp, int numSamples);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PersonalMixEngine)
};
