#pragma once

#include "ofMain.h"
#include "ofxSoundObjects.h"
#include "FxObject.h"
#include "SoundObjects/DigitalDelay.h"
#include "SoundObjects/SineWaveGenerator.h"

class ofApp : public ofBaseApp {
public:
    void setup() override;

private:
    SineWaveGenerator osc_;
    DigitalDelay delay_;
    ofxsendfx::FxObject reverb_;
    ofxSoundOutput out_;
    ofSoundStream stream_;
};
