#include "ofApp.h"

void ofApp::setup() {
    reverb_.loadEffect("midiverb");
    reverb_.setMix(0.45f);

    osc_.connectTo(delay_);
    delay_.connectTo(reverb_);
    reverb_.connectTo(out_);

    ofSoundStreamSettings ss;
    ss.setOutListener(&out_);
    ss.sampleRate = 44100;
    ss.bufferSize = 512;
    ss.numOutputChannels = 2;
    stream_.setup(ss);
    out_.setOutputStream(stream_);
}
