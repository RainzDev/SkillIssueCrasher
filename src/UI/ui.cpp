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

    AddConfigValueToggle(container, getConfig().EnableCrash);

    safe_ptr<BSML::ToggleSetting*, true> systemCrash = AddConfigValueToggle(container, getConfig().SystemCrash);
    systemCrash->get_gameObject()->SetActive(false);
    systemCrash->set_interactable(false);

    std::thread([container, systemCrash]() {
        std::string output = runCommand("which su");
        logger.info("Shell Output: {}", output);

        if (!output.empty()) {
            MetaCore::Engine::ScheduleMainThread([container, systemCrash]() {
                systemCrash->get_gameObject()->SetActive(true);

                auto warningText = BSML::Lite::CreateText(container, "WARNING: Enabling this toggle will grant administrator privileges to execute a command that intentionally crashes your headset during gameplay whenever a Miss, Bad Cut, or Bomb Hit occurs.\n\nBy enabling this feature, you acknowledge and accept the potential risks associated with its use, including possible software malfunctions, data loss, system instability, or permanent damage to your headset.\n\nThe developer assumes no responsibility or liability for any potential damage, malfunctions, or other issues that may occur to your headset as a result of using this feature. Enable this option at your own risk.");
                warningText->set_color(UnityEngine::Color(244, 255, 0, 0.8f));
                warningText->set_overflowMode(::TMPro::TextOverflowModes::Overflow);
                warningText->set_enableWordWrapping(true);
                
                auto rectTrans = warningText->get_rectTransform();
                rectTrans->set_sizeDelta(UnityEngine::Vector2(100, rectTrans->get_sizeDelta().y));

                BSML::Lite::CreateUIButton(container, "Grant Root Access", [systemCrash]() {
                    std::thread([systemCrash]() {
                        std::string output = runCommand("su -c id");
                        logger.info("Command Output: {}", output);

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