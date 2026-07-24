#pragma once

#include "ofSoundBuffer.h"

#include <cmath>
#include <functional>
#include <string>

/// Modulation source for send-FX parameters (envelope follower can fire note triggers).
struct SendFxModulation {
    enum class Source {
        None = 0,
        EnvelopeFollower,
        LFO,
        Manual,
    };

    enum class Target {
        Cutoff = 0,
        Resonance,
        Drive,
        WetMix,
    };

    Source source{Source::EnvelopeFollower};
    Target target{Target::Cutoff};

    float depth{0.65f};       ///< 0..1 modulation amount
    float attackMs{4.f};
    float releaseMs{120.f};
    float threshold{0.015f};  ///< gate threshold (linear) for note-on
    float hysteresis{0.008f};
    float manual{0.5f};
    float lfoHz{0.25f};

    float envelope{0.f};      ///< last follower level 0..1
    float modValue{0.f};      ///< last mod output 0..1
    bool  gateOpen{false};

    static const char* sourceLabel(Source s);
    static const char* targetLabel(Target t);

    /// Analyze `send`, update modValue/envelope; call `onNoteOn` on rising gate edges.
    void processBlock(const ofSoundBuffer& send,
                      double              sampleRate,
                      double              transportSec,
                      const std::function<void()>& onNoteOn);

    /// Map modValue (0..1) to a parameter in 0..1 (base + depth * mod).
    float map01(float base01) const;
};
