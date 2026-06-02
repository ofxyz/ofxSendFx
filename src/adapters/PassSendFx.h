#pragma once

#include "../ofxSendFx.h"

namespace ofxsendfx {

class PassSendFx : public ISendFx {
public:
    void setup(int sampleRate, int numChannels = 2) override {
        sampleRate_ = sampleRate;
        numChannels_ = numChannels;
    }
    void reset() override {}
    int maxBlockFrames() const override { return 4096; }
    void process(const ofSoundBuffer& send, ofSoundBuffer& wet) override { wet = send; }
    bool setParam(const std::string& key, const std::string& val) override {
        (void)key;
        (void)val;
        return false;
    }
    bool getParam(const std::string& key, std::string& out) const override {
        (void)key;
        (void)out;
        return false;
    }

private:
    int sampleRate_{44100};
    int numChannels_{2};
};

} // namespace ofxsendfx
