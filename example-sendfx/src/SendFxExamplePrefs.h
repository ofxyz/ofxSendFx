#pragma once

#include "SendFxModulation.h"
#include "SendFxNoteGenerator.h"

#include "ofxKit.h"

#include <functional>
#include <string>

/// Registers Send FX example settings in ofxKit Preferences and persists them.
class SendFxExamplePrefs {
public:
    struct Bindings {
        SendFxNoteGenerator* noteGen     = nullptr;
        SendFxModulation*    modulation  = nullptr;
        float*               wetMix      = nullptr;
        int*                 midiChannel = nullptr;
        int*                 triggerTrack = nullptr;
        const std::string*   midiStatus  = nullptr;
        std::function<void()> onMidiReconnect;
    };

    void registerWith(ofkitty::Runtime& rt, Bindings bindings);

    /// Apply saved values from appPrefs.json (call after registerWith in setup).
    void loadFromDisk();

    /// Shared ImGui blocks (used by Preferences and the Send FX Chain panel).
    static void drawNoteGeneratorUI(SendFxNoteGenerator& gen,
                                    const std::string*   midiStatus,
                                    bool                 persistOnChange,
                                    SendFxExamplePrefs*  prefs);
    static void drawModulationUI(SendFxModulation& mod,
                                 bool              showLiveMeters,
                                 bool              persistOnChange,
                                 SendFxExamplePrefs* prefs);
    static void drawOutputUI(float& wetMix,
                             int&   midiChannel,
                             int&   triggerTrack,
                             bool   persistOnChange,
                             SendFxExamplePrefs* prefs);

private:
    void drawPrefsNotes();
    void drawPrefsModulation();
    void drawPrefsMidiOutput();
    void persist();
    void writeJson(ofJson& j) const;
    void readJson(const ofJson& j);

    ofkitty::Runtime* m_rt {nullptr};
    Bindings          m_bindings;
};
