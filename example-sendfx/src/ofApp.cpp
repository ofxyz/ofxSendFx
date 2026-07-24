#include "ofApp.h"

#include <ofxKit.h>

#include <algorithm>
#include <cmath>

void ofApp::setup() {
    ofSetWindowTitle("ofxSendFx — filters, modulation, MIDI");
    ofSetFrameRate(60);

    auto& rt = ofkitty::runtime();
    rt.setAppName("SendFx Example");
    rt.setDataSubdir("sendfx");
    rt.setPassthruCentralNode(false);
    rt.disableBuiltInWindows();
    rt.enableBuiltInWindow("Preferences");

    m_triggerEngine.onTrigger = [this](const triggermachine::TriggerEvent& e) {
        m_lastTriggerName_ = triggermachine::Engine::trackName(e.track, m_triggerEngine.numTracks);
        m_triggerFlashMs.store(180, std::memory_order_relaxed);
    };

    if (auto fx = ofxsendfx::FxFactory::create("pdsp_ms20")) {
        m_chain.add(std::move(fx), "pdsp_ms20");
    } else {
        m_chain.add(ofxsendfx::FxFactory::create("pass"), "pass");
    }
    m_chain.setup(44100, 2);

    m_examplePrefs.registerWith(rt,
                                {&m_noteGen,
                                 &m_modulation,
                                 &m_wetMix_,
                                 &m_midiChannel_,
                                 &m_triggerTrack_,
                                 &m_lastMidiStatus_,
                                 [this] { reconnectMidi(); }});
    m_examplePrefs.loadFromDisk();

    if (m_noteGen.kind == SendFxNoteGenerator::Kind::AcidBoxMelody
        || m_noteGen.kind == SendFxNoteGenerator::Kind::AcidBoxNotePool) {
        m_noteGen.regenerateAcidBox();
    }

    m_chainPanel.setChain(&m_chain);
    m_chainPanel.setModulation(&m_modulation);
    m_chainPanel.setNoteGenerator(&m_noteGen);
    m_chainPanel.setExamplePrefs(&m_examplePrefs);
    m_chainPanel.setMidiStatus(&m_lastMidiStatus_);
    m_chainPanel.setMidiChannel(&m_midiChannel_);
    m_chainPanel.setTriggerTrack(&m_triggerTrack_);
    m_chainPanel.setWetMix(&m_wetMix_);
    m_chainPanel.setSampleRate(44100);
    m_chainPanel.setNumChannels(2);

    rt.registerWindow({
        "Send FX Chain",
        "View",
        true,
        false,
        [this](bool& visible) {
            m_chainPanel.draw("Send FX Chain###sendfx.chain", visible);
        },
    });
    rt.addDefaultLayoutRightDock("Send FX Chain###sendfx.chain");

    m_midiKit.registerWith(rt);
    m_midiKit.setReconnectCallback([this] { reconnectMidi(); });

    rt.setAudioRestartCallback([this] { setupAudioStream(); });

    setupAudioStream();
    reconnectMidi();

    const double t0 = m_transportTime.load(std::memory_order_relaxed);
    m_noteGen.scheduleNext(t0, m_rng_);
    beginNote(m_noteGen.nextAutoNote(m_rng_));
}

void ofApp::exit() {
    endActiveNote();
    m_midiIn.closePort();
    m_midiIn.removeListener(this);
    m_midiOut.closePort();
}

void ofApp::reconnectMidi() {
    m_midiIn.closePort();
    m_midiIn.removeListener(this);
    m_midiOut.closePort();

    const auto& cfg = m_midiKit.prefs();
    const std::string portIn  = ecs::midi_port_config_component::slotPortIn(cfg, 0);
    const std::string portOut = ecs::midi_port_config_component::slotPortOut(cfg, 0);

    if (!portIn.empty()) {
        m_midiIn.addListener(this);
        if (!m_midiIn.openPort(portIn)) {
            ofLogWarning("example-sendfx") << "Could not open MIDI in: " << portIn;
            m_midiIn.removeListener(this);
        } else {
            m_lastMidiStatus_ = "MIDI in: " + portIn;
        }
    } else {
        m_lastMidiStatus_ = "MIDI in: (closed)";
    }

    if (!portOut.empty()) {
        if (m_midiOut.openPort(portOut)) {
            m_lastMidiStatus_ += " | out: " + portOut + " (open)";
            ofLogNotice("example-sendfx") << "MIDI out open: " << portOut;
        } else {
            m_lastMidiStatus_ += " | out: FAILED " + portOut;
            ofLogWarning("example-sendfx") << "Could not open MIDI out: " << portOut;
        }
    } else {
        const auto ports = m_midiOut.getOutPortList();
        if (!ports.empty() && m_midiOut.openPort(0)) {
            m_lastMidiStatus_ += " | out: " + ports[0] + " (auto, open)";
            ofLogNotice("example-sendfx") << "MIDI out auto-opened: " << ports[0];
        } else {
            m_lastMidiStatus_ += " | out: (closed — pick a port in Preferences > MIDI)";
        }
    }
}

void ofApp::setupAudioStream() {
    m_stream.stop();

    ofSoundStreamSettings ss;
    ss.setOutListener(this);
    ss.sampleRate = ofkitty::runtime().audioSampleRate();
    ss.bufferSize = ofkitty::runtime().audioBufferSize();
    ss.numOutputChannels = 2;

    const std::string& outDev = ofkitty::runtime().audioOutputDevice();
    if (!outDev.empty()) {
        for (const auto& d : m_stream.getMatchingDevices(outDev, 0, 2)) {
            ss.setOutDevice(d);
            break;
        }
    }

    m_chain.setup(ss.sampleRate, ss.numOutputChannels);
    m_chainPanel.setSampleRate(ss.sampleRate);
    m_chainPanel.setNumChannels(ss.numOutputChannels);
    m_noteGen.setSampleRate(static_cast<float>(ss.sampleRate));

    m_stream.setup(ss);
}

void ofApp::beginNote(const SendFxNoteGenerator::NoteEvent& ev) {
    endActiveNote();

    m_noteFreq_  = ev.frequencyHz;
    m_noteAmp_   = 0.18f * ev.velocity;
    m_notePhase_ = 0.f;

    if (m_midiOut.isOpen()) {
        const int vel = std::max(1, std::min(127, static_cast<int>(ev.velocity * 127.f)));
        m_midiOut.sendNoteOn(m_midiChannel_, ev.midiNote, vel);
        m_activeMidiNote_ = ev.midiNote;
    }
}

void ofApp::endActiveNote() {
    if (m_activeMidiNote_ >= 0 && m_midiOut.isOpen()) {
        m_midiOut.sendNoteOff(m_midiChannel_, m_activeMidiNote_, 0);
        m_activeMidiNote_ = -1;
    }
}

void ofApp::newMidiMessage(ofxMidiMessage& msg) {
    if (msg.status != MIDI_NOTE_ON && msg.status != MIDI_NOTE_OFF)
        return;

    const int note = msg.pitch;
    if (msg.status == MIDI_NOTE_OFF || (msg.status == MIDI_NOTE_ON && msg.velocity == 0)) {
        if (note == m_activeMidiNote_) {
            endActiveNote();
            m_noteAmp_ = 0.f;
        }
        return;
    }

    if (msg.status != MIDI_NOTE_ON)
        return;

    const float vel = static_cast<float>(msg.velocity) / 127.f;
    beginNote(m_noteGen.noteFromMidi(note, vel));
}

void ofApp::applyModulationToChain() {
    if (m_modulation.source == SendFxModulation::Source::None)
        return;

    const float mod01 = m_modulation.map01(0.5f);

    if (m_modulation.target == SendFxModulation::Target::WetMix) {
        m_wetMix_ = mod01;
        return;
    }

    for (size_t i = 0; i < m_chain.size(); ++i) {
        auto& step = m_chain.step(i);
        if (!step.fx || !step.enabled) continue;

        switch (m_modulation.target) {
        case SendFxModulation::Target::Cutoff: {
            const float hz = 120.f + mod01 * mod01 * (12000.f - 120.f);
            step.fx->setParam("cutoff", std::to_string(hz));
            break;
        }
        case SendFxModulation::Target::Resonance:
            step.fx->setParam("reso", std::to_string(mod01));
            break;
        case SendFxModulation::Target::Drive:
            step.fx->setParam("drive", std::to_string(1.f + mod01 * 3.f));
            break;
        default:
            break;
        }
    }
}

void ofApp::draw() {
    ofBackground(30);

    const double t = m_transportTime.load(std::memory_order_relaxed);
    const int    mins = static_cast<int>(t / 60.0) % 60;
    const int    secs = static_cast<int>(t) % 60;
    const int    ms   = static_cast<int>(std::fmod(t, 1.0) * 1000.0);

    ofSetColor(220, 220, 230);
    ofDrawBitmapStringHighlight(
        ofVAArgsToString("%02d:%02d.%03d", mins, secs, ms), 16, 28);
    ofSetColor(140, 140, 155);
    ofDrawBitmapStringHighlight(
        std::string(SendFxNoteGenerator::kindLabel(m_noteGen.kind)) + " -> send -> FX", 16, 48);

    if (!m_lastMidiStatus_.empty()) {
        ofSetColor(120, 130, 150);
        ofDrawBitmapStringHighlight(m_lastMidiStatus_, 16, 68);
    }

    int flash = m_triggerFlashMs.load(std::memory_order_relaxed);
    if (flash > 0) {
        m_triggerFlashMs.store(flash - static_cast<int>(1000.f / 60.f),
                               std::memory_order_relaxed);
        ofSetColor(120, 220, 140);
        ofDrawBitmapStringHighlight(
            "TriggerMachine: " + m_lastTriggerName_, 16, 88);
    }
}

void ofApp::audioOut(ofSoundBuffer& buffer) {
    const size_t frames = buffer.getNumFrames();
    const double sr     = buffer.getSampleRate();
    m_send_.allocate(frames, 2);
    buffer.set(0.f);

    double t = m_transportTime.load(std::memory_order_relaxed);

    for (size_t i = 0; i < frames; ++i) {
        const double frameTime = t + static_cast<double>(i) / sr;

        if (m_noteAmp_ > 0.f) {
            m_notePhase_ += m_noteFreq_ / static_cast<float>(sr);
            if (m_notePhase_ > 1.f)
                m_notePhase_ -= 1.f;
            const float env = m_noteAmp_;
            const float s   = std::sin(m_notePhase_ * 6.2831853f) * env;
            m_send_[i * 2 + 0] = s;
            m_send_[i * 2 + 1] = s;
            m_noteAmp_ *= 0.9992f;
            if (m_noteAmp_ < 0.001f) {
                m_noteAmp_ = 0.f;
                endActiveNote();
            }
        }

        if (m_noteGen.kind != SendFxNoteGenerator::Kind::MidiInputOnly
            && frameTime >= m_noteGen.nextNoteTime()) {
            m_noteGen.scheduleNext(frameTime, m_rng_);
            beginNote(m_noteGen.nextAutoNote(m_rng_));
        }
    }

    t += static_cast<double>(frames) / sr;
    m_transportTime.store(t, std::memory_order_relaxed);

    m_modulation.processBlock(m_send_, sr, t, [this] {
        const int tr = std::max(0, std::min(m_triggerEngine.numTracks - 1, m_triggerTrack_));
        m_triggerEngine.trigger(tr, 0.72f, false, -1, -1);
    });

    applyModulationToChain();

    ofxsendfx::applySendFx(buffer, m_send_, m_chain, m_wetMix_);

    ofkitty::runtime().mixTestSignal(buffer);
}
