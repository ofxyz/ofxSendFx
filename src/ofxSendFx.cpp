#include "ofxSendFx.h"
#include <algorithm>
#include <map>

namespace ofxsendfx {

namespace {

std::map<std::string, SendFxCreator>& creators() {
    static std::map<std::string, SendFxCreator> c;
    return c;
}

ofSoundBuffer& wetScratch() {
    static ofSoundBuffer buf;
    return buf;
}

void ensureBufferMatch(ofSoundBuffer& buf, const ofSoundBuffer& ref, int numChannels) {
    const size_t frames = ref.getNumFrames();
    if (buf.getNumFrames() != frames ||
        buf.getNumChannels() != static_cast<size_t>(numChannels)) {
        buf.allocate(frames, static_cast<size_t>(numChannels));
    }
}

void processSendFxBlocksImpl(ISendFx& fx, const ofSoundBuffer& send, ofSoundBuffer& wet) {
    const int maxBlock = std::max(1, fx.maxBlockFrames());
    const size_t totalFrames = send.getNumFrames();
    const int ch = static_cast<int>(send.getNumChannels());
    ensureBufferMatch(wet, send, ch);

    static ofSoundBuffer chunkSend;
    static ofSoundBuffer chunkWet;
    size_t offset = 0;
    while (offset < totalFrames) {
        const size_t n = std::min(static_cast<size_t>(maxBlock), totalFrames - offset);
        chunkSend.allocate(n, static_cast<size_t>(ch));
        chunkWet.allocate(n, static_cast<size_t>(ch));
        for (size_t i = 0; i < n; ++i) {
            for (int c = 0; c < ch; ++c) {
                chunkSend[i * ch + c] = send[(offset + i) * ch + c];
            }
        }
        fx.process(chunkSend, chunkWet);
        for (size_t i = 0; i < n; ++i) {
            for (int c = 0; c < ch; ++c) {
                wet[(offset + i) * ch + c] = chunkWet[i * ch + c];
            }
        }
        offset += n;
    }
}

} // namespace

void processSendFxBlocks(ISendFx& fx, const ofSoundBuffer& send, ofSoundBuffer& wet) {
    processSendFxBlocksImpl(fx, send, wet);
}

std::string ISendFx::programName(int index) const {
    (void)index;
    return {};
}

bool ISendFx::setProgram(int index) {
    return setParam("program", std::to_string(index));
}

void applySendFx(ofSoundBuffer& master, const ofSoundBuffer& send, ISendFx& fx,
                 float wetMix) {
    if (send.getNumFrames() == 0) return;
    auto& wet = wetScratch();
    processSendFxBlocks(fx, send, wet);

    const size_t frames = std::min(master.getNumFrames(), wet.getNumFrames());
    const int mCh = static_cast<int>(master.getNumChannels());
    const int wCh = static_cast<int>(wet.getNumChannels());
    const int ch = std::min(mCh, wCh);

    for (size_t i = 0; i < frames; ++i) {
        for (int c = 0; c < ch; ++c) {
            master[i * mCh + c] += wet[i * wCh + c] * wetMix;
        }
    }
}

void FxFactory::registerCreator(const std::string& id, SendFxCreator creator) {
    creators()[id] = creator;
}

std::unique_ptr<ISendFx> FxFactory::create(const std::string& id) {
    auto it = creators().find(id);
    if (it != creators().end() && it->second) {
        return it->second();
    }
    ofLogWarning("ofxSendFx") << "Unknown send FX id: " << id;
    return nullptr;
}

std::vector<std::string> FxFactory::registeredIds() {
    std::vector<std::string> ids;
    ids.reserve(creators().size());
    for (const auto& kv : creators()) {
        ids.push_back(kv.first);
    }
    std::sort(ids.begin(), ids.end());
    return ids;
}

void SendFxChain::add(std::unique_ptr<ISendFx> fx, const std::string& typeId) {
    if (!fx) return;
    Step s;
    s.typeId = typeId;
    s.fx     = std::move(fx);
    steps_.push_back(std::move(s));
}

void SendFxChain::removeAt(size_t index) {
    if (index < steps_.size())
        steps_.erase(steps_.begin() + static_cast<std::ptrdiff_t>(index));
}

void SendFxChain::moveStep(size_t from, size_t toInsert) {
    if (from >= steps_.size()) return;
    toInsert = std::min(toInsert, steps_.size());
    Step tmp = std::move(steps_[from]);
    steps_.erase(steps_.begin() + static_cast<std::ptrdiff_t>(from));
    if (toInsert > from) --toInsert;
    steps_.insert(steps_.begin() + static_cast<std::ptrdiff_t>(toInsert), std::move(tmp));
}

void SendFxChain::clear() {
    steps_.clear();
}

void SendFxChain::setup(int sampleRate, int numChannels) {
    sampleRate_ = sampleRate;
    numChannels_ = numChannels;
    for (auto& s : steps_) {
        if (s.fx) s.fx->setup(sampleRate, numChannels);
    }
}

void SendFxChain::reset() {
    for (auto& s : steps_) {
        if (s.fx) s.fx->reset();
    }
}

int SendFxChain::maxBlockFrames() const {
    int m = 4096;
    for (const auto& s : steps_) {
        if (s.fx && s.enabled)
            m = std::min(m, s.fx->maxBlockFrames());
    }
    return std::max(1, m);
}

int SendFxChain::preferredSampleRate() const {
    for (const auto& s : steps_) {
        if (!s.fx || !s.enabled) continue;
        const int sr = s.fx->preferredSampleRate();
        if (sr > 0) return sr;
    }
    return 0;
}

void SendFxChain::process(const ofSoundBuffer& send, ofSoundBuffer& wet) {
    ensureBufferMatch(link_, send, numChannels_);
    bool pingLink = false;
    bool any = false;

    for (const auto& s : steps_) {
        if (!s.enabled || !s.fx) continue;
        if (!any) {
            s.fx->process(send, wet);
            any = true;
        } else if (!pingLink) {
            s.fx->process(wet, link_);
            pingLink = true;
        } else {
            s.fx->process(link_, wet);
            pingLink = false;
        }
    }

    if (!any)
        wet = send;
    else if (pingLink)
        wet = link_;
}

bool SendFxChain::setParam(const std::string& key, const std::string& val) {
    bool ok = false;
    for (auto& s : steps_) {
        if (s.fx) ok = s.fx->setParam(key, val) || ok;
    }
    return ok;
}

bool SendFxChain::getParam(const std::string& key, std::string& out) const {
    for (const auto& s : steps_) {
        if (s.fx && s.fx->getParam(key, out)) return true;
    }
    return false;
}

} // namespace ofxsendfx
