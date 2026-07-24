#include "SendFxModulation.h"

#include <algorithm>

namespace {

float coeffFromMs(float ms, double sampleRate)
{
    if (ms <= 0.f || sampleRate <= 0.0)
        return 1.f;
    return 1.f - std::exp(-1.f / (static_cast<float>(sampleRate) * ms * 0.001f));
}

} // namespace

const char* SendFxModulation::sourceLabel(Source s)
{
    switch (s) {
    case Source::None: return "None";
    case Source::EnvelopeFollower: return "Envelope follower";
    case Source::LFO: return "LFO";
    case Source::Manual: return "Manual";
    }
    return "?";
}

const char* SendFxModulation::targetLabel(Target t)
{
    switch (t) {
    case Target::Cutoff: return "Cutoff";
    case Target::Resonance: return "Resonance";
    case Target::Drive: return "Drive";
    case Target::WetMix: return "Wet mix";
    }
    return "?";
}

void SendFxModulation::processBlock(const ofSoundBuffer&         send,
                                    double                       sampleRate,
                                    double                       transportSec,
                                    const std::function<void()>& onNoteOn)
{
    const size_t frames = send.getNumFrames();
    const int    ch     = static_cast<int>(send.getNumChannels());
    const float  att    = coeffFromMs(attackMs, sampleRate);
    const float  rel    = coeffFromMs(releaseMs, sampleRate);

    bool prevGate = gateOpen;

    for (size_t i = 0; i < frames; ++i) {
        float peak = 0.f;
        for (int c = 0; c < ch; ++c)
            peak = std::max(peak, std::fabs(send[i * ch + c]));

        const float target = std::min(1.f, peak * 4.f);
        const float k      = target > envelope ? att : rel;
        envelope += (target - envelope) * k;

        const float offThresh = std::max(0.f, threshold - hysteresis);
        gateOpen                = envelope >= threshold;
        const bool gateOff      = envelope <= offThresh;
        if (gateOff)
            gateOpen = false;

        if (gateOpen && !prevGate && onNoteOn)
            onNoteOn();
        prevGate = gateOpen;
    }

    switch (source) {
    case Source::None:
        modValue = 0.f;
        break;
    case Source::EnvelopeFollower:
        modValue = envelope;
        break;
    case Source::LFO: {
        const float phase = static_cast<float>(
            std::fmod(transportSec * static_cast<double>(lfoHz), 1.0));
        modValue = 0.5f + 0.5f * std::sin(phase * 6.2831853f);
        break;
    }
    case Source::Manual:
        modValue = manual;
        break;
    }

    (void)frames;
}

float SendFxModulation::map01(float base01) const
{
    base01 = std::clamp(base01, 0.f, 1.f);
    const float d = std::clamp(depth, 0.f, 1.f);
    return std::clamp(base01 + (modValue - 0.5f) * 2.f * d, 0.f, 1.f);
}
