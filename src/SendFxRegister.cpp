#include "ofxSendFx.h"
#include "adapters/PassSendFx.h"
#include "adapters/SchroederSendFx.h"
#include "adapters/CrusherSendFx.h"

namespace ofxsendfx {

namespace {

std::unique_ptr<ISendFx> createPass() {
    return std::make_unique<PassSendFx>();
}

std::unique_ptr<ISendFx> createSchroeder() {
    return std::make_unique<SchroederSendFx>();
}

std::unique_ptr<ISendFx> createBitcrush() {
    return std::make_unique<CrusherSendFx>();
}

struct SendFxRegister {
    SendFxRegister() {
        FxFactory::registerCreator("pass", createPass);
        FxFactory::registerCreator("schroeder", createSchroeder);
        FxFactory::registerCreator("bitcrush", createBitcrush);
    }
};

} // namespace

SendFxRegister s_sendFxRegister;

} // namespace ofxsendfx
