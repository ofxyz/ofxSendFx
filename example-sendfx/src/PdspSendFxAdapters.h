#pragma once

#include "ofxSendFx.h"

#include "DSP/pdspCore.h"
#include "DSP/core/ExternalInput.h"
#include "DSP/core/Processor.h"
#include "DSP/filters/Korg35Filter.h"
#include "DSP/filters/SVF2.h"
#include "DSP/filters/MultiLadder4.h"

namespace ofxsendfx {

/// Stereo send FX wrapping a pair of PDSP filter units (L/R).
template <typename FilterL,
          typename FilterR,
          pdsp::Patchable& (FilterL::*outL)(),
          pdsp::Patchable& (FilterR::*outR)()>
class PdspStereoFilterSendFx : public ISendFx {
public:
    void setup(int sampleRate, int numChannels = 2) override
    {
        sampleRate_  = sampleRate;
        numChannels_ = numChannels;
        const int maxBlock = maxBlockFrames();

        pdsp::prepareAllToPlay(maxBlock, static_cast<double>(sampleRate));

        if (!patched_) {
            inL_ >> filterL_;
            inR_ >> filterR_;
            cutoffCtrl_ >> filterL_.in_freq();
            cutoffCtrl_ >> filterR_.in_freq();
            resoCtrl_ >> filterL_.in_reso();
            resoCtrl_ >> filterR_.in_reso();
            (filterL_.*outL)() >> proc_.channels[0];
            (filterR_.*outR)() >> proc_.channels[1];
            patched_ = true;
        }

        cutoffCtrl_.set(cutoffHz_);
        resoCtrl_.set(resoVal_);
        reset();
    }

    void reset() override
    {
        cutoffHz_ = 2400.f;
        resoVal_  = 0.35f;
        cutoffCtrl_.set(cutoffHz_);
        resoCtrl_.set(resoVal_);
    }

    int maxBlockFrames() const override { return 4096; }

    void process(const ofSoundBuffer& send, ofSoundBuffer& wet) override
    {
        const int    n   = static_cast<int>(send.getNumFrames());
        const int    ch  = std::max(1, static_cast<int>(send.getNumChannels()));
        float* const src = const_cast<float*>(send.getBuffer().data());

        wet.resize(static_cast<size_t>(n), static_cast<size_t>(ch));

        cutoffCtrl_.set(cutoffHz_);
        resoCtrl_.set(resoVal_);

        inL_.copyInterleavedInput(src, 0, ch, n);
        inR_.copyInterleavedInput(src, ch > 1 ? 1 : 0, ch, n);
        proc_.process(n);
        proc_.processAndCopyInterleaved(wet.getBuffer().data(), ch, n);
    }

    bool setParam(const std::string& key, const std::string& val) override
    {
        try {
            if (key == "cutoff" || key == "freq") {
                cutoffHz_ = std::stof(val);
                cutoffCtrl_.set(cutoffHz_);
                return true;
            }
            if (key == "reso" || key == "resonance") {
                resoVal_ = std::stof(val);
                resoCtrl_.set(resoVal_);
                return true;
            }
        } catch (...) {
            return false;
        }
        return false;
    }

    bool getParam(const std::string& key, std::string& out) const override
    {
        if (key == "cutoff" || key == "freq") {
            out = std::to_string(cutoffHz_);
            return true;
        }
        if (key == "reso" || key == "resonance") {
            out = std::to_string(resoVal_);
            return true;
        }
        return false;
    }

    void setCutoffHz(float hz)
    {
        cutoffHz_ = hz;
        cutoffCtrl_.set(cutoffHz_);
    }
    void setReso(float r)
    {
        resoVal_ = r;
        resoCtrl_.set(resoVal_);
    }
    float cutoffHz() const { return cutoffHz_; }
    float reso() const { return resoVal_; }

protected:
    pdsp::ExternalInput inL_, inR_;
    FilterL             filterL_;
    FilterR             filterR_;
    pdsp::PatchNode     cutoffCtrl_, resoCtrl_;
    pdsp::Processor     proc_{2};
    float               cutoffHz_{2400.f};
    float               resoVal_{0.35f};

private:
    int  sampleRate_{44100};
    int  numChannels_{2};
    bool patched_{false};
};

class Ms20SendFx : public PdspStereoFilterSendFx<pdsp::Korg35Filter,
                                                pdsp::Korg35Filter,
                                                &pdsp::Korg35Filter::out_signal,
                                                &pdsp::Korg35Filter::out_signal> {
    using Base = PdspStereoFilterSendFx<pdsp::Korg35Filter,
                                        pdsp::Korg35Filter,
                                        &pdsp::Korg35Filter::out_signal,
                                        &pdsp::Korg35Filter::out_signal>;

public:
    void setup(int sampleRate, int numChannels = 2) override
    {
        Base::setup(sampleRate, numChannels);
        if (!drivePatched_) {
            driveCtrl_ >> filterL_.in_drive();
            driveCtrl_ >> filterR_.in_drive();
            drivePatched_ = true;
        }
        driveCtrl_.set(driveAmt_);
    }

    void process(const ofSoundBuffer& send, ofSoundBuffer& wet) override
    {
        driveCtrl_.set(driveAmt_);
        Base::process(send, wet);
    }

    bool setParam(const std::string& key, const std::string& val) override
    {
        try {
            if (key == "drive") {
                driveAmt_ = std::stof(val);
                driveCtrl_.set(driveAmt_);
                return true;
            }
        } catch (...) {
        }
        return Base::setParam(key, val);
    }

    bool getParam(const std::string& key, std::string& out) const override
    {
        if (key == "drive") {
            out = std::to_string(driveAmt_);
            return true;
        }
        return Base::getParam(key, out);
    }

    void setDrive(float d)
    {
        driveAmt_ = d;
        driveCtrl_.set(driveAmt_);
    }

private:
    pdsp::PatchNode driveCtrl_;
    float           driveAmt_{1.5f};
    bool            drivePatched_{false};
};

using SvFilterSendFx = PdspStereoFilterSendFx<pdsp::SVF2,
                                              pdsp::SVF2,
                                              &pdsp::SVF2::out_lpf,
                                              &pdsp::SVF2::out_lpf>;

using VaFilterSendFx = PdspStereoFilterSendFx<pdsp::MultiLadder4,
                                              pdsp::MultiLadder4,
                                              &pdsp::MultiLadder4::out_lpf4,
                                              &pdsp::MultiLadder4::out_lpf4>;

} // namespace ofxsendfx
