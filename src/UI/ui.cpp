#include "main.hpp"

#include "../config.hpp"

#include "metacore/shared/unity.hpp"
#include "bsml/shared/BSML.hpp"
#include "../utils/CommandExecute/cmd.hpp"

#include "beatsaber-hook/shared/safeptr.hpp"

void DidActivate(HMUI::ViewController* self, bool firstActivation, bool addedToHierarchy, bool screenSystemEnabling) {
    // Only create the elements once per menu
    if (!firstActivation)
        return;

    safe_ptr<UnityEngine::GameObject*, true> container = BSML::Lite::CreateScrollableSettingsContainer(self);

    safe_ptr<BSML::ToggleSetting*, true> systemCrash = AddConfigValueToggle(container, getConfig().SystemCrash);
    systemCrash->set_enabled(false);
    systemCrash->set_interactable(false);

    std::thread([container, systemCrash]() {
        std::string output = runCommand("which su");
        logger.info("Shell Output: {}", output.c_str());

        if (!output.contains("not found")) {
            MetaCore::Engine::ScheduleMainThread([container, systemCrash]() {
                systemCrash->set_enabled(true);

                auto warningText = BSML::Lite::CreateText(container, "WARNING: Your headset can potentially cause issues if the system crash was to happen. By enabling the toggle, you agree to let the mod run a command with administrator privilege to perform the system crash during gameplay if any sort of misses, bad cut, or bomb hits happen.");
                warningText->set_color(UnityEngine::Color(244, 255, 0, 0.8f));
                warningText->set_overflowMode(::TMPro::TextOverflowModes::Overflow);
                warningText->set_enableWordWrapping(true);
                
                auto rectTrans = warningText->get_rectTransform();
                rectTrans->set_sizeDelta(UnityEngine::Vector2(100, rectTrans->get_sizeDelta().y));

                BSML::Lite::CreateUIButton(container, "Grant Root Access", [systemCrash]() {
                    std::thread([systemCrash]() {
                        std::string output = runCommand("su -c id");
                        logger.info("Command Output: {}", output.c_str());

                        if (output.starts_with("uid=0(")) {
                            MetaCore::Engine::ScheduleMainThread([systemCrash]() {
                                systemCrash->set_interactable(true);
                            });
                        }
                    }).detach();
                });
            });
        }
    }).detach();
}