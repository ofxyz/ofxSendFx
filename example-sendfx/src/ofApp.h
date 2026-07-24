#pragma once

#include "ofMain.h"
#include "ofxSendFx.h"
#include "ofxMidi.h"
#include "ofxMidiKit.h"
#include "SendFxChainPanel.h"
#include "SendFxModulation.h"
#include "SendFxNoteGenerator.h"
#include "SendFxExamplePrefs.h"
#include "ofxTriggerMachineEngine.h"

#include <atomic>
#include <random>

class ofApp : public ofBaseApp, public ofxMidiListener {
public:
    void setup() override;
    void draw() override;
    void exit() override;
    void audioOut(ofSoundBuffer& buffer) override;

    void newMidiMessage(ofxMidiMessage& msg) override;

private:
    void setupAudioStream();
    void reconnectMidi();
    void beginNote(const SendFxNoteGenerator::NoteEvent& ev);
    void endActiveNote();
    void applyModulationToChain();

    ofxsendfx::SendFxChain   m_chain;
    SendFxChainPanel         m_chainPanel;
    SendFxModulation         m_modulation;
    SendFxNoteGenerator      m_noteGen;
    triggermachine::Engine   m_triggerEngine;
    ofxMidiKit               m_midiKit;
    SendFxExamplePrefs       m_examplePrefs;
    ofxMidiIn                m_midiIn;
    ofxMidiOut               m_midiOut;

    ofSoundStream            m_stream;
    ofSoundBuffer            m_send_;
    float                    m_wetMix_{0.5f};
    int                      m_midiChannel_{1};
    int                      m_triggerTrack_{6};

    std::atomic<double>      m_transportTime{0.0};
    float                    m_notePhase_{0.f};
    float                    m_noteFreq_{440.f};
    float                    m_noteAmp_{0.f};
    int                      m_activeMidiNote_{-1};
    std::mt19937             m_rng_{std::random_device{}()};

    std::atomic<int>         m_triggerFlashMs{0};
    std::string              m_lastTriggerName_;
    std::string              m_lastMidiStatus_;
};
