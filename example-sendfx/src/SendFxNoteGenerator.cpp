#include "SendFxNoteGenerator.h"

#include <cmath>

namespace {
constexpr float kNoteFreqs[] = {
    261.63f, 293.66f, 329.63f, 392.00f, 440.00f,
    523.25f, 587.33f, 659.25f,
};
constexpr int kNoteCount = sizeof(kNoteFreqs) / sizeof(kNoteFreqs[0]);
} // namespace

const char* SendFxNoteGenerator::kindLabel(Kind k)
{
    switch (k) {
    case Kind::RandomPentatonic: return "Random pentatonic";
    case Kind::AcidBoxMelody: return "AcidBox melody";
    case Kind::AcidBoxNotePool: return "AcidBox note pool";
    case Kind::MidiInputOnly: return "MIDI input only";
    }
    return "?";
}

float SendFxNoteGenerator::midiToHz(int midi) const
{
    return 440.f * std::pow(2.f, (static_cast<float>(midi) - 69.f) / 12.f);
}

void SendFxNoteGenerator::regenerateAcidBox()
{
    acidNoteSet_ = acidGen_.generateNoteSet();
    acidPattern_ = tb303::Pattern{};
    acidPattern_.numSteps = 16;
    acidGen_.generateMelody(acidPattern_, acidNoteSet_);
    melodyStep_ = 0;
}

void SendFxNoteGenerator::scheduleNext(double transportSec, std::mt19937& rng)
{
    if (kind == Kind::MidiInputOnly) {
        nextNoteTime_ = transportSec + 1e9;
        return;
    }
    std::uniform_real_distribution<double> gapDist(0.18, 0.55);
    nextNoteTime_ = transportSec + gapDist(rng);
}

SendFxNoteGenerator::NoteEvent SendFxNoteGenerator::nextAutoNote(std::mt19937& rng)
{
    NoteEvent ev;
    ev.velocity = 0.75f;

    switch (kind) {
    case Kind::RandomPentatonic: {
        std::uniform_int_distribution<int> noteDist(0, kNoteCount - 1);
        ev.frequencyHz = kNoteFreqs[noteDist(rng)];
        ev.midiNote    = static_cast<int>(69 + 12 * std::log2(ev.frequencyHz / 440.f));
        break;
    }
    case Kind::AcidBoxNotePool: {
        if (acidNoteSet_.empty())
            regenerateAcidBox();
        std::uniform_int_distribution<int> d(0, static_cast<int>(acidNoteSet_.size()) - 1);
        ev.midiNote    = acidNoteSet_[static_cast<size_t>(d(rng))];
        ev.frequencyHz = midiToHz(ev.midiNote);
        break;
    }
    case Kind::AcidBoxMelody: {
        if (acidNoteSet_.empty())
            regenerateAcidBox();
        const int n = acidPattern_.numSteps;
        for (int tries = 0; tries < n; ++tries) {
            const tb303::Step& s = acidPattern_.steps[melodyStep_ % n];
            melodyStep_ = (melodyStep_ + 1) % n;
            if (s.active) {
                ev.midiNote    = s.note;
                ev.frequencyHz = midiToHz(ev.midiNote);
                ev.accent      = s.accent;
                ev.velocity    = s.accent ? 0.92f : 0.72f;
                return ev;
            }
        }
        ev.midiNote    = acidNoteSet_.empty() ? 60 : acidNoteSet_[0];
        ev.frequencyHz = midiToHz(ev.midiNote);
        break;
    }
    case Kind::MidiInputOnly:
    default:
        ev.midiNote    = 60;
        ev.frequencyHz = midiToHz(60);
        break;
    }
    return ev;
}

SendFxNoteGenerator::NoteEvent SendFxNoteGenerator::noteFromMidi(int midiNote, float velocity)
{
    NoteEvent ev;
    ev.midiNote    = midiNote;
    ev.frequencyHz = midiToHz(midiNote);
    ev.velocity    = velocity;
    return ev;
}
