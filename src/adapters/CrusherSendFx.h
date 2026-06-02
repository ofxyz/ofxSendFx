#pragma once

#include "../ofxSendFx.h"
#include "AcidBoxFx.h"

namespace ofxsendfx {

class CrusherSendFx : public ISendFx {
public:
    void setup(int sampleRate, int numChannels = 2) override {
        sampleRate_ = sampleRate;
        numChannels_ = numChannels;
        crusher_.init(sampleRate);
    }
    void reset() override {
        crusher_ = acidbox::FxFilterCrusher{};
        crusher_.init(sampleRate_);
        crusher_.setCutoff(1.0f);
        crusher_.setResonance(0.0f);
        crusher_.setBitCrusher(bitCrush_);
    }
    int maxBlockFrames() const override { return 4096; }

    void process(const ofSoundBuffer& send, ofSoundBuffer& wet) override {
        const size_t frames = send.getNumFrames();
        const int ch = static_cast<int>(send.getNumChannels());
        wet.resize(frames, ch);

        for (size_t i = 0; i < frames; ++i) {
            float l = ch > 0 ? send[i * ch + 0] : 0.f;
            float r = ch > 1 ? send[i * ch + 1] : l;
            float outL = l, outR = r;
            crusher_.process(&outL, &outR);
            wet[i * ch + 0] = outL;
            if (ch > 1) wet[i * ch + 1] = outR;
        }
    }

    bool setParam(const std::string& key, const std::string& val) override {
        if (key == "bitcrush" || key == "crush") {
            bitCrush_ = std::stof(val);
            crusher_.setBitCrusher(bitCrush_);
            return true;
        }
        if (key == "cutoff") {
            crusher_.setCutoff(std::stof(val));
            return true;
        }
        if (key == "resonance" || key == "reso") {
            crusher_.setResonance(std::stof(val));
            return true;
        }
        return false;
    }

    bool getParam(const std::string& key, std::string& out) const override {
        if (key == "bitcrush" || key == "crush") {
            out = std::to_string(bitCrush_);
            return true;
        }
        return false;
    }

    void setBitCrush(float v) {
        bitCrush_ = v;
        crusher_.setBitCrusher(v);
    }

private:
    acidbox::FxFilterCrusher crusher_;
    float bitCrush_{0.5f};
    int sampleRate_{44100};
    int numChannels_{2};
};

} // namespace ofxsendfx
