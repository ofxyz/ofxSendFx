#include "ofxSendFx.h"
#include "PdspSendFxAdapters.h"

namespace ofxsendfx {

namespace {

std::unique_ptr<ISendFx> createMs20() { return std::make_unique<Ms20SendFx>(); }
std::unique_ptr<ISendFx> createSvFilter() { return std::make_unique<SvFilterSendFx>(); }
std::unique_ptr<ISendFx> createVaFilter() { return std::make_unique<VaFilterSendFx>(); }

struct PdspSendFxRegister {
    PdspSendFxRegister()
    {
        FxFactory::registerCreator("pdsp_ms20", createMs20);
        FxFactory::registerCreator("pdsp_svf", createSvFilter);
        FxFactory::registerCreator("pdsp_va", createVaFilter);
    }
};

} // namespace

PdspSendFxRegister s_pdspSendFxRegister;

} // namespace ofxsendfx
