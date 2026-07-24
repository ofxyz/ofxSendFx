#include "SendFxExamplePrefs.h"

#include "ofxTriggerMachineEngine.h"
#include "imgui.h"

#include <algorithm>

namespace {

bool sliderChanged()
{
    return ImGui::IsItemDeactivatedAfterEdit();
}

} // namespace

void SendFxExamplePrefs::loadFromDisk()
{
    if (!m_rt) return;
    try {
        readJson(ofLoadJson(m_rt->dataPath("appPrefs.json")));
    } catch (...) {}
}

void SendFxExamplePrefs::registerWith(ofkitty::Runtime& rt, Bindings bindings)
{
    m_rt       = &rt;
    m_bindings = bindings;

    rt.registerPreferencePage({"Send FX",
                               "Notes",
                               "sendfx.prefs.notes",
                               [this] { drawPrefsNotes(); }});
    rt.registerPreferencePage({"Send FX",
                               "Modulation",
                               "sendfx.prefs.modulation",
                               [this] { drawPrefsModulation(); }});
    rt.registerPreferencePage({"Send FX",
                               "MIDI & Output",
                               "sendfx.prefs.midi",
                               [this] { drawPrefsMidiOutput(); }});

    rt.registerPrefSerializer(
        "sendfx-example",
        [this](ofJson& j) { writeJson(j); },
        [this](const ofJson& j) { readJson(j); });
}

void SendFxExamplePrefs::persist()
{
    if (!m_rt) return;
    ofJson j;
    try {
        j = ofLoadJson(m_rt->dataPath("appPrefs.json"));
    } catch (...) {
        j = ofJson::object();
    }
    writeJson(j);
    try {
        of::filesystem::create_directories(
            of::filesystem::path(m_rt->dataPath("appPrefs.json")).parent_path());
        ofSaveJson(m_rt->dataPath("appPrefs.json"), j);
    } catch (...) {}
}

void SendFxExamplePrefs::writeJson(ofJson& j) const
{
    if (!m_bindings.noteGen || !m_bindings.modulation || !m_bindings.wetMix
        || !m_bindings.midiChannel || !m_bindings.triggerTrack) {
        return;
    }
    auto& g = *m_bindings.noteGen;
    auto& m = *m_bindings.modulation;
    ofJson& o           = j["sendfxExample"];
    o["noteGenerator"]  = static_cast<int>(g.kind);
    o["modSource"]      = static_cast<int>(m.source);
    o["modTarget"]      = static_cast<int>(m.target);
    o["modDepth"]       = m.depth;
    o["modAttackMs"]    = m.attackMs;
    o["modReleaseMs"]   = m.releaseMs;
    o["modThreshold"]   = m.threshold;
    o["modHysteresis"]  = m.hysteresis;
    o["modManual"]      = m.manual;
    o["modLfoHz"]       = m.lfoHz;
    o["wetMix"]         = *m_bindings.wetMix;
    o["midiChannel"]    = *m_bindings.midiChannel;
    o["triggerTrack"]   = *m_bindings.triggerTrack;
}

void SendFxExamplePrefs::readJson(const ofJson& j)
{
    if (!j.contains("sendfxExample") || !j["sendfxExample"].is_object())
        return;
    if (!m_bindings.noteGen || !m_bindings.modulation || !m_bindings.wetMix
        || !m_bindings.midiChannel || !m_bindings.triggerTrack) {
        return;
    }

    const auto& s = j["sendfxExample"];
    auto&       g = *m_bindings.noteGen;
    auto&       m = *m_bindings.modulation;

    if (s.contains("noteGenerator")) {
        const int k = std::clamp(s["noteGenerator"].get<int>(), 0,
                                 SendFxNoteGenerator::kindCount() - 1);
        g.kind = static_cast<SendFxNoteGenerator::Kind>(k);
    }
    if (s.contains("modSource"))
        m.source = static_cast<SendFxModulation::Source>(s["modSource"].get<int>());
    if (s.contains("modTarget"))
        m.target = static_cast<SendFxModulation::Target>(s["modTarget"].get<int>());
    if (s.contains("modDepth")) m.depth = s["modDepth"].get<float>();
    if (s.contains("modAttackMs")) m.attackMs = s["modAttackMs"].get<float>();
    if (s.contains("modReleaseMs")) m.releaseMs = s["modReleaseMs"].get<float>();
    if (s.contains("modThreshold")) m.threshold = s["modThreshold"].get<float>();
    if (s.contains("modHysteresis")) m.hysteresis = s["modHysteresis"].get<float>();
    if (s.contains("modManual")) m.manual = s["modManual"].get<float>();
    if (s.contains("modLfoHz")) m.lfoHz = s["modLfoHz"].get<float>();
    if (s.contains("wetMix")) *m_bindings.wetMix = s["wetMix"].get<float>();
    if (s.contains("midiChannel")) *m_bindings.midiChannel = s["midiChannel"].get<int>();
    if (s.contains("triggerTrack")) *m_bindings.triggerTrack = s["triggerTrack"].get<int>();

    if (g.kind == SendFxNoteGenerator::Kind::AcidBoxMelody
        || g.kind == SendFxNoteGenerator::Kind::AcidBoxNotePool) {
        g.regenerateAcidBox();
    }
}

void SendFxExamplePrefs::drawNoteGeneratorUI(SendFxNoteGenerator& gen,
                                             const std::string*   midiStatus,
                                             bool                 persistOnChange,
                                             SendFxExamplePrefs*  prefs)
{
    int kind = static_cast<int>(gen.kind);
    if (ImGui::Combo("Note generator", &kind,
                     "Random pentatonic\0AcidBox melody\0AcidBox note pool\0MIDI input only\0")) {
        const auto newKind = static_cast<SendFxNoteGenerator::Kind>(kind);
        if (newKind != gen.kind) {
            gen.kind = newKind;
            if (newKind == SendFxNoteGenerator::Kind::AcidBoxMelody
                || newKind == SendFxNoteGenerator::Kind::AcidBoxNotePool) {
                gen.regenerateAcidBox();
            }
            if (persistOnChange && prefs) prefs->persist();
        }
    }

    if (gen.kind == SendFxNoteGenerator::Kind::AcidBoxMelody
        || gen.kind == SendFxNoteGenerator::Kind::AcidBoxNotePool) {
        if (ImGui::Button("Regenerate AcidBox notes")) {
            gen.regenerateAcidBox();
            if (persistOnChange && prefs) prefs->persist();
        }
        const auto& pool = gen.acidNoteSet();
        if (!pool.empty()) {
            std::string poolText;
            for (size_t i = 0; i < pool.size(); ++i) {
                if (i) poolText += ", ";
                poolText += std::to_string(pool[i]);
            }
            ImGui::TextDisabled("MIDI note pool (%d): %s",
                                static_cast<int>(pool.size()),
                                poolText.c_str());
        }
    }

    if (midiStatus && !midiStatus->empty()) {
        ImGui::TextWrapped("%s", midiStatus->c_str());
    }
}

void SendFxExamplePrefs::drawModulationUI(SendFxModulation& mod,
                                          bool              showLiveMeters,
                                          bool              persistOnChange,
                                          SendFxExamplePrefs* prefs)
{
    int src = static_cast<int>(mod.source);
    if (ImGui::Combo("Modulation source", &src, "None\0Envelope follower\0LFO\0Manual\0")) {
        mod.source = static_cast<SendFxModulation::Source>(src);
        if (persistOnChange && prefs) prefs->persist();
    }
    int tgt = static_cast<int>(mod.target);
    if (ImGui::Combo("Modulation target", &tgt, "Cutoff\0Resonance\0Drive\0Wet mix\0")) {
        mod.target = static_cast<SendFxModulation::Target>(tgt);
        if (persistOnChange && prefs) prefs->persist();
    }

    if (ImGui::SliderFloat("Depth", &mod.depth, 0.f, 1.f) && sliderChanged()) {
        if (persistOnChange && prefs) prefs->persist();
    }

    if (mod.source == SendFxModulation::Source::EnvelopeFollower) {
        if (ImGui::SliderFloat("Attack ms", &mod.attackMs, 0.5f, 80.f) && sliderChanged()) {
            if (persistOnChange && prefs) prefs->persist();
        }
        if (ImGui::SliderFloat("Release ms", &mod.releaseMs, 10.f, 500.f) && sliderChanged()) {
            if (persistOnChange && prefs) prefs->persist();
        }
        if (ImGui::SliderFloat("Gate threshold", &mod.threshold, 0.001f, 0.2f, "%.3f")
            && sliderChanged()) {
            if (persistOnChange && prefs) prefs->persist();
        }
        if (ImGui::SliderFloat("Gate hysteresis", &mod.hysteresis, 0.f, 0.05f, "%.3f")
            && sliderChanged()) {
            if (persistOnChange && prefs) prefs->persist();
        }
        if (showLiveMeters) {
            ImGui::TextDisabled("Live envelope: %.3f  gate: %s",
                                mod.envelope,
                                mod.gateOpen ? "on" : "off");
        }
    } else if (mod.source == SendFxModulation::Source::LFO) {
        if (ImGui::SliderFloat("LFO Hz", &mod.lfoHz, 0.05f, 8.f) && sliderChanged()) {
            if (persistOnChange && prefs) prefs->persist();
        }
    } else if (mod.source == SendFxModulation::Source::Manual) {
        if (ImGui::SliderFloat("Manual", &mod.manual, 0.f, 1.f) && sliderChanged()) {
            if (persistOnChange && prefs) prefs->persist();
        }
    }
}

void SendFxExamplePrefs::drawOutputUI(float& wetMix,
                                      int&   midiChannel,
                                      int&   triggerTrack,
                                      bool   persistOnChange,
                                      SendFxExamplePrefs* prefs)
{
    if (ImGui::SliderFloat("Wet mix", &wetMix, 0.f, 1.f) && sliderChanged()) {
        if (persistOnChange && prefs) prefs->persist();
    }

    if (ImGui::SliderInt("MIDI out channel", &midiChannel, 1, 16) && sliderChanged()) {
        if (persistOnChange && prefs) prefs->persist();
    }

    const int maxTrack = triggermachine::DEFAULT_TRACKS - 1;
    if (ImGui::SliderInt("TriggerMachine track (on note)", &triggerTrack, 0, maxTrack)
        && sliderChanged()) {
        if (persistOnChange && prefs) prefs->persist();
    }
    ImGui::TextDisabled("Track %d = %s on envelope gate",
                        triggerTrack,
                        triggermachine::Engine::trackName(triggerTrack));
}

void SendFxExamplePrefs::drawPrefsNotes()
{
    if (!m_bindings.noteGen) return;
    ImGui::TextWrapped(
        "Controls which pitches feed the internal send bus. Generated notes are also sent on MIDI Out when a port is open.");
    ImGui::Spacing();
    drawNoteGeneratorUI(*m_bindings.noteGen, m_bindings.midiStatus, true, this);
}

void SendFxExamplePrefs::drawPrefsModulation()
{
    if (!m_bindings.modulation) return;
    ImGui::TextWrapped(
        "Modulates the active send-FX chain. Envelope follower can fire a TriggerMachine pad when the send bus crosses the gate threshold.");
    ImGui::Spacing();
    drawModulationUI(*m_bindings.modulation, true, true, this);
}

void SendFxExamplePrefs::drawPrefsMidiOutput()
{
    ImGui::TextWrapped(
        "MIDI port routing uses Preferences → openFrameworks → MIDI (slot 1). "
        "Set input and output ports there, then click Apply & Reconnect MIDI.");
    ImGui::Spacing();

    if (m_bindings.midiStatus && !m_bindings.midiStatus->empty()) {
        ImGui::TextWrapped("Status: %s", m_bindings.midiStatus->c_str());
    }

    if (m_bindings.onMidiReconnect
        && ImGui::Button("Apply & Reconnect MIDI (sendfx ports)")) {
        m_bindings.onMidiReconnect();
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    if (m_bindings.wetMix && m_bindings.midiChannel && m_bindings.triggerTrack) {
        drawOutputUI(*m_bindings.wetMix,
                     *m_bindings.midiChannel,
                     *m_bindings.triggerTrack,
                     true,
                     this);
    }
}
