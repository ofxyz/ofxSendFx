#pragma once

#include "ofx303PatternGen.h"

#include <random>
#include <string>
#include <vector>

/// Drives test-note pitch/timing for example-sendfx (internal audio + optional MIDI out).
class SendFxNoteGenerator {
public:
    enum class Kind {
        RandomPentatonic = 0,
        AcidBoxMelody,
        AcidBoxNotePool,
        MidiInputOnly,
    };

    struct NoteEvent {
        int   midiNote{60};
        float frequencyHz{440.f};
        float velocity{0.75f};
        bool  accent{false};
    };

    Kind kind{Kind::RandomPentatonic};

    void setSampleRate(float sr) { sampleRate_ = sr; }

    /// Schedule the next automatic note (ignored when kind == MidiInputOnly).
    void scheduleNext(double transportSec, std::mt19937& rng);

    /// Build the next note for auto-play or manual regen.
    NoteEvent nextAutoNote(std::mt19937& rng);

    /// Called when MIDI note-on is received (MidiInputOnly or layered from panel).
    NoteEvent noteFromMidi(int midiNote, float velocity);

    /// Regenerate AcidBox note set / melody pattern.
    void regenerateAcidBox();

    static const char* kindLabel(Kind k);
    static int         kindCount() { return 4; }

    const tb303::Pattern& acidPattern() const { return acidPattern_; }
    const std::vector<int>& acidNoteSet() const { return acidNoteSet_; }

    double nextNoteTime() const { return nextNoteTime_; }

private:
    float midiToHz(int midi) const;

    float              sampleRate_{44100.f};
    double             nextNoteTime_{0.0};
    int                melodyStep_{0};
    tb303::Pattern     acidPattern_;
    std::vector<int>   acidNoteSet_;
    tb303::PatternGenerator acidGen_;
};
