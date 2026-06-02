#pragma once

#include "../ofxSendFx.h"
#include "AcidBoxFx.h"

namespace ofxsendfx {

class SchroederSendFx : public ISendFx {
public:
    void setup(int sampleRate, int numChannels = 2) override {
        sampleRate_ = sampleRate;
        numChannels_ = numChannels;
        reverb_.init(sampleRate);
    }
    void reset() override {
        reverb_ = acidbox::FxReverb{};
        reverb_.init(sampleRate_);
    }
    int maxBlockFrames() const override { return 4096; }

    void process(const ofSoundBuffer& send, ofSoundBuffer& wet) override {
        const size_t frames = send.getNumFrames();
        const int ch = static_cast<int>(send.getNumChannels());
        wet.resize(frames, ch);
        wet.set(0.0f);

        for (size_t i = 0; i < frames; ++i) {
            float l = ch > 0 ? send[i * ch + 0] : 0.f;
            float r = ch > 1 ? send[i * ch + 1] : l;
            float rvbL = l, rvbR = r;
            reverb_.process(&rvbL, &rvbR);
            wet[i * ch + 0] = rvbL - l;
            if (ch > 1) wet[i * ch + 1] = rvbR - r;
        }
    }

    bool setParam(const std::string& key, const std::string& val) override {
        if (key == "time") {
            reverb_.setTime(std::stof(val));
            return true;
        }
        if (key == "level") {
            reverb_.setLevel(std::stof(val));
            return true;
        }
        return false;
    }

    bool getParam(const std::string& key, std::string& out) const override {
        (void)key;
        (void)out;
        return false;
    }

    void setTime(float t) { reverb_.setTime(t); }
    void setLevel(float l) { reverb_.setLevel(l); }

private:
    acidbox::FxReverb reverb_;
    int sampleRate_{44100};
    int numChannels_{2};
};

} // namespace ofxsendfx
