#include "SendFxChainPanel.h"

#include "PdspSendFxAdapters.h"

#include "adapters/SchroederSendFx.h"

#include "imgui.h"



void SendFxChainPanel::drawQuickSettings()

{

    ImGui::TextDisabled("Notes, modulation, MIDI — Preferences → Send FX");

    ImGui::Spacing();



    if (m_noteGen) {

        SendFxExamplePrefs::drawNoteGeneratorUI(

            *m_noteGen, m_midiStatus, false, m_prefs);

    }

    if (m_modulation) {

        SendFxExamplePrefs::drawModulationUI(

            *m_modulation, true, false, m_prefs);

    }

    if (m_wetMix && m_midiChannel && m_triggerTrack) {

        SendFxExamplePrefs::drawOutputUI(

            *m_wetMix, *m_midiChannel, *m_triggerTrack, false, m_prefs);

    }



    ImGui::Separator();

}



void SendFxChainPanel::drawStepParams(size_t index)

{

    if (!m_chain || index >= m_chain->size()) return;

    auto& step = m_chain->step(index);



    if (step.typeId == "bitcrush") {

        if (auto* crush = dynamic_cast<ofxsendfx::CrusherSendFx*>(step.fx.get())) {

            std::string val;

            float crushAmt = 0.5f;

            if (step.fx->getParam("bitcrush", val)) crushAmt = std::stof(val);

            if (ImGui::SliderFloat("Bit crush", &crushAmt, 0.f, 1.f)) {

                crush->setBitCrush(crushAmt);

                step.fx->setParam("bitcrush", std::to_string(crushAmt));

            }

        }

    } else if (step.typeId == "schroeder") {

        if (auto* rev = dynamic_cast<ofxsendfx::SchroederSendFx*>(step.fx.get())) {

            float time = 0.5f;

            if (ImGui::SliderFloat("Reverb time", &time, 0.f, 1.f)) {

                rev->setTime(time);

            }

        }

    } else if (step.typeId == "pdsp_ms20") {

        if (auto* f = dynamic_cast<ofxsendfx::Ms20SendFx*>(step.fx.get())) {

            float hz = f->cutoffHz();

            float reso = f->reso();

            float drive = 1.5f;

            std::string v;

            if (step.fx->getParam("drive", v)) drive = std::stof(v);

            if (ImGui::SliderFloat("Cutoff Hz", &hz, 80.f, 14000.f, "%.0f")) {

                f->setCutoffHz(hz);

            }

            if (ImGui::SliderFloat("Resonance", &reso, 0.f, 1.f)) {

                f->setReso(reso);

            }

            if (ImGui::SliderFloat("Drive (MS-20 bite)", &drive, 1.f, 4.f)) {

                f->setDrive(drive);

            }

            ImGui::TextDisabled("Korg35 / MS-20 nonlinear Sallen-Key");

        }

    } else if (step.typeId == "pdsp_svf") {

        if (auto* f = dynamic_cast<ofxsendfx::SvFilterSendFx*>(step.fx.get())) {

            float hz = f->cutoffHz();

            float reso = f->reso();

            if (ImGui::SliderFloat("Cutoff Hz", &hz, 80.f, 14000.f, "%.0f")) {

                f->setCutoffHz(hz);

            }

            if (ImGui::SliderFloat("Resonance", &reso, 0.f, 1.f)) {

                f->setReso(reso);

            }

        }

    } else if (step.typeId == "pdsp_va") {

        if (auto* f = dynamic_cast<ofxsendfx::VaFilterSendFx*>(step.fx.get())) {

            float hz = f->cutoffHz();

            float reso = f->reso();

            if (ImGui::SliderFloat("Cutoff Hz", &hz, 80.f, 14000.f, "%.0f")) {

                f->setCutoffHz(hz);

            }

            if (ImGui::SliderFloat("Resonance", &reso, 0.f, 1.f)) {

                f->setReso(reso);

            }

            ImGui::TextDisabled("4-pole Moog ladder LPF");

        }

    } else if (step.typeId == "midiverb") {

        auto& fx = *step.fx;

        // Unit selector (Midiverb / Midifex / Midiverb II)
        std::string unitVal;
        int unit = 0;
        if (fx.getParam("unit", unitVal)) unit = std::stoi(unitVal);
        const char* unitNames[] = { "Midiverb", "Midifex", "Midiverb II" };
        if (ImGui::Combo("Unit", &unit, unitNames, 3)) {
            fx.setParam("unit", std::to_string(unit));
        }

        // Program selector with names
        std::string progVal;
        int prog = 0;
        if (fx.getParam("program", progVal)) prog = std::stoi(progVal);
        const int progCount = fx.programCount();
        if (progCount > 0) {
            auto getter = [](void* data, int idx, const char** out) -> bool {
                static std::string label;
                label = static_cast<ofxsendfx::ISendFx*>(data)->programName(idx);
                *out = label.c_str();
                return true;
            };
            if (ImGui::Combo("Program", &prog, getter, step.fx.get(), progCount)) {
                fx.setProgram(prog);
            }
        }

        // Mix (has getter)
        float mix = 0.35f;
        std::string mixVal;
        if (fx.getParam("mix", mixVal)) mix = std::stof(mixVal);
        if (ImGui::SliderFloat("Mix", &mix, 0.f, 1.f)) {
            fx.setParam("mix", std::to_string(mix));
        }

        // Feedback (has getter)
        float feedback = 0.f;
        std::string fbVal;
        if (fx.getParam("feedback", fbVal)) feedback = std::stof(fbVal);
        if (ImGui::SliderFloat("Feedback", &feedback, 0.f, 1.f)) {
            fx.setParam("feedback", std::to_string(feedback));
        }

        // Damping
        float damping = 0.f;
        if (ImGui::SliderFloat("Damping", &damping, 0.f, 1.f)) {
            fx.setParam("damping", std::to_string(damping));
        }

        // Width
        float width = 1.f;
        if (ImGui::SliderFloat("Width", &width, 0.f, 1.f)) {
            fx.setParam("width", std::to_string(width));
        }

        // Program name hint
        std::string progName;
        if (fx.getParam("program_name", progName) && !progName.empty()) {
            ImGui::TextDisabled("  %s", progName.c_str());
        }

    } else if (!step.typeId.empty() && step.typeId != "pass") {

        ImGui::TextDisabled("No parameters for %s", step.typeId.c_str());

    }

}



void SendFxChainPanel::draw(const char* title, bool& visible)

{

    if (!ImGui::Begin(title, &visible)) {

        ImGui::End();

        return;

    }



    if (!m_chain) {

        ImGui::TextDisabled("No SendFxChain attached.");

        ImGui::End();

        return;

    }



    drawQuickSettings();



    m_editor.setPayloadTag("SENDFX_CHAIN");

    m_editor.setShowDragHandle(false);

    m_editor.setSectionTitle("Send effects");

    m_editor.setFooterHint("Serial order — first effect receives the send bus. Try pdsp_ms20 for the new MS-20 filter.");

    m_editor.setStepCount(static_cast<int>(m_chain->size()));

    m_editor.setStepLabel([this](int i) {

        return m_chain->step(static_cast<size_t>(i)).typeId;

    });

    m_editor.setIsEnabled([this](int i) {

        return m_chain->step(static_cast<size_t>(i)).enabled;

    });

    m_editor.setSetEnabled([this](int i, bool on) {

        m_chain->step(static_cast<size_t>(i)).enabled = on;

    });

    m_editor.setDrawStepBody([this](int i) {

        drawStepParams(static_cast<size_t>(i));

    });

    m_editor.setOnMove([this](int from, int to) {

        m_chain->moveStep(static_cast<size_t>(from), static_cast<size_t>(to));

    });

    m_editor.setOnRemove([this](int i) {

        m_chain->removeAt(static_cast<size_t>(i));

    });



    const auto ids = ofxsendfx::FxFactory::registeredIds();

    std::vector<std::string> addTypes = { "(add effect)" };

    for (const auto& id : ids) addTypes.push_back(id);

    m_editor.setAddTypes(std::move(addTypes));

    m_editor.setOnAdd([this, ids](int typeIndex) {

        if (typeIndex <= 0 || typeIndex > static_cast<int>(ids.size())) return;

        auto fx = ofxsendfx::FxFactory::create(ids[static_cast<size_t>(typeIndex - 1)]);

        if (!fx) return;

        fx->setup(m_sampleRate, m_numChannels);

        m_chain->add(std::move(fx), ids[static_cast<size_t>(typeIndex - 1)]);

    });



    m_editor.draw();

    ImGui::End();

}

