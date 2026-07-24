#pragma once



#include "ofxSendFx.h"

#include "ofxKit.h"

#include "SendFxModulation.h"

#include "SendFxNoteGenerator.h"

#include "SendFxExamplePrefs.h"

#include "adapters/CrusherSendFx.h"



/// ImGui panel for editing an ofxsendfx::SendFxChain via ofkitty::ChainEditor.

class SendFxChainPanel {

public:

    void setChain(ofxsendfx::SendFxChain* chain) { m_chain = chain; }

    void setModulation(SendFxModulation* mod) { m_modulation = mod; }

    void setNoteGenerator(SendFxNoteGenerator* gen) { m_noteGen = gen; }

    void setExamplePrefs(SendFxExamplePrefs* prefs) { m_prefs = prefs; }

    void setSampleRate(int sr) { m_sampleRate = sr; }

    void setNumChannels(int ch) { m_numChannels = ch; }

    void setWetMix(float* wetMix) { m_wetMix = wetMix; }

    void setMidiStatus(const std::string* status) { m_midiStatus = status; }

    void setMidiChannel(int* ch) { m_midiChannel = ch; }

    void setTriggerTrack(int* track) { m_triggerTrack = track; }



    void draw(const char* title, bool& visible);



private:

    void drawQuickSettings();

    void drawStepParams(size_t index);



    ofxsendfx::SendFxChain* m_chain      = nullptr;

    SendFxModulation*       m_modulation = nullptr;

    SendFxNoteGenerator*    m_noteGen    = nullptr;

    SendFxExamplePrefs*     m_prefs      = nullptr;

    float*                  m_wetMix     = nullptr;

    const std::string*      m_midiStatus = nullptr;

    int*                    m_midiChannel = nullptr;

    int*                    m_triggerTrack = nullptr;

    ofkitty::ChainEditor    m_editor;

    int                     m_sampleRate  {44100};

    int                     m_numChannels {2};

};

