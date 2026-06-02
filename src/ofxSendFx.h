#pragma once

#include "ofMain.h"
#include "ofSoundBuffer.h"
#include <memory>
#include <string>
#include <vector>

namespace ofxsendfx {

class ISendFx {
public:
    virtual ~ISendFx() = default;
    virtual void setup(int sampleRate, int numChannels = 2) = 0;
    virtual void reset() = 0;
    virtual int maxBlockFrames() const = 0;
    virtual int preferredSampleRate() const { return 0; }

    virtual void process(const ofSoundBuffer& send, ofSoundBuffer& wet) = 0;

    virtual bool setParam(const std::string& key, const std::string& val) = 0;
    virtual bool getParam(const std::string& key, std::string& out) const = 0;

    virtual int programCount() const { return 0; }
    virtual std::string programName(int index) const;
    virtual bool setProgram(int index);
};

void applySendFx(ofSoundBuffer& master, const ofSoundBuffer& send, ISendFx& fx,
                 float wetMix = 1.0f);

void processSendFxBlocks(ISendFx& fx, const ofSoundBuffer& send, ofSoundBuffer& wet);

using SendFxCreator = std::unique_ptr<ISendFx> (*)();

class FxFactory {
public:
    static std::unique_ptr<ISendFx> create(const std::string& id);
    static void registerCreator(const std::string& id, SendFxCreator creator);
    static std::vector<std::string> registeredIds();
};

class SendFxChain : public ISendFx {
public:
    struct Step {
        std::string typeId;
        bool enabled = true;
        std::unique_ptr<ISendFx> fx;
    };

    void add(std::unique_ptr<ISendFx> fx, const std::string& typeId = "pass");
    void removeAt(size_t index);
    void moveStep(size_t from, size_t toInsert);
    void clear();

    size_t size() const { return steps_.size(); }
    const Step& step(size_t index) const { return steps_.at(index); }
    Step& step(size_t index) { return steps_.at(index); }

    void setup(int sampleRate, int numChannels = 2) override;
    void reset() override;
    int maxBlockFrames() const override;
    int preferredSampleRate() const override;
    void process(const ofSoundBuffer& send, ofSoundBuffer& wet) override;
    bool setParam(const std::string& key, const std::string& val) override;
    bool getParam(const std::string& key, std::string& out) const override;

private:
    std::vector<Step> steps_;
    ofSoundBuffer link_;
    int sampleRate_{44100};
    int numChannels_{2};
};

} // namespace ofxsendfx
