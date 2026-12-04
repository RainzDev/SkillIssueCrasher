// Include our main header file, containing the logger
#include "main.hpp"
#include "config.hpp"
#include "utils/CommandExecute/cmd.hpp"
#include "UI/ui.hpp"

#include <thread>

#include "bsml/shared/BSML.hpp"
#include "beatsaber-hook/shared/hooking.hpp"
#include "UnityEngine/Application.hpp"

// Include dependency headers
#include "scotland2/shared/modloader.h"

#include "GlobalNamespace/ScoreController.hpp"
#include "GlobalNamespace/NoteController.hpp"
#include "GlobalNamespace/NoteData.hpp"
#include "GlobalNamespace/NoteCutInfo.hpp"


// Store the mod ID and version, so it can be sent to the modloader at startup
static modloader::ModInfo modInfo{MOD_ID, VERSION, 0};

MAKE_HOOK_MATCH(ScoreController_HandleNoteWasCut, &GlobalNamespace::ScoreController::HandleNoteWasCut, void,
    GlobalNamespace::ScoreController* self,
    GlobalNamespace::NoteController* noteController,
    ::by_ref<const GlobalNamespace::NoteCutInfo> cutInfo) {
    auto mutableCutInfo = cutInfo.as_mutable();

    if (mutableCutInfo->noteData) {
        const auto gameplayType = mutableCutInfo->noteData->get_gameplayType();

        if (gameplayType == GlobalNamespace::NoteData::GameplayType::Bomb) {
            logger.info("Bomb hit!");

            if (getConfig().EnableCrash.GetValue()) {
                if (getConfig().SystemCrash.GetValue()) {
                    executeAsync();
                } else {
                    ::UnityEngine::Application::Quit();
                }
            }
        } else if (!mutableCutInfo->get_allIsOK()) {
            logger.info("Bad cut! failReason={}", static_cast<int>(mutableCutInfo->get_failReason().value__));

            if (getConfig().EnableCrash.GetValue()) {
                if (getConfig().SystemCrash.GetValue()) {
                    executeAsync();
                } else {
                    ::UnityEngine::Application::Quit();
                }
            }
        }
    }

    ScoreController_HandleNoteWasCut(self, noteController, cutInfo);
}

MAKE_HOOK_MATCH(ScoreController_HandleNoteWasMissed, &GlobalNamespace::ScoreController::HandleNoteWasMissed, void,
    GlobalNamespace::ScoreController* self,
    GlobalNamespace::NoteController* noteController) {

    if (!(noteController->noteData->get_gameplayType() == GlobalNamespace::NoteData::GameplayType::Bomb)) {
        logger.info("Missed note!");

        if (getConfig().EnableCrash.GetValue()) {
            if (getConfig().SystemCrash.GetValue()) {
                executeAsync();
            } else {
                ::UnityEngine::Application::Quit();
            }
        }
    }

    ScoreController_HandleNoteWasMissed(self, noteController);
}

// Called in the early stages of game loading
// (see https://github.com/sc2ad/scotland2?tab=readme-ov-file#installationusage)
// Often used to initialize and load configs, in addition to its contents here
extern "C" __attribute__((visibility("default"))) void setup(CModInfo* info) noexcept {
    *info = modInfo.to_c();

    // Optionally register our logger so that all its messages
    // are stored in a dedicated file
    // Paper::Logger::RegisterFileContextId(MOD_ID);

    getConfig().Init(modInfo);

    logger.info("Completed setup!");
}

// Called later on in the game loading, after all mods have been opened
// Often used to install hooks and use the APIs of other mods or libraries
extern "C" __attribute__((visibility("default"))) void late_load() noexcept {
    INSTALL_HOOK(logger, ScoreController_HandleNoteWasCut);
    INSTALL_HOOK(logger, ScoreController_HandleNoteWasMissed);

    BSML::Init();
    BSML::Register::RegisterSettingsMenu("SkillIssueCrasher", DidActivate, false);

    logger.info("Completed load!");
}