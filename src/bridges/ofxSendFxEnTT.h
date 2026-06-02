#pragma once

// Optional bridge: hold std::unique_ptr<ISendFx> on an EnTT component (ofxEnTTKit apps).
#include "../ofxSendFx.h"
#include <memory>

namespace ofxsendfx {

struct SendFxBusComponent {
    std::unique_ptr<ISendFx> effect;
    std::string effectId{"midiverb"};
};

} // namespace ofxsendfx
