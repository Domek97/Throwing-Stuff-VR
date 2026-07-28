#include "Config.h"

#include "Functions.h"

#include <array>
#include <spdlog/sinks/basic_file_sink.h>

namespace Config {
    bool preventingHits = false;
    bool onlyPlayerHits = false;
    bool chainExplosions = false;
    bool potionChainExplosions = false;
    bool followersGetAngry = false;
    bool breakingIsCrime = false;
    bool throwingDispelsInvis = false;

    namespace {
        bool formsReady = false;
        bool globalsReady = false;

        template <class T>
        T* ResolveRequired(std::string_view editorID, bool& valid) {
            auto* form = RE::TESForm::LookupByEditorID<T>(editorID);
            if (!form) {
                logger::error("Missing required form '{}'", editorID);
                valid = false;
            }
            return form;
        }

        bool ValidateExplosionList(RE::BGSListForm* list) {
            if (!list || list->forms.size() < 23) {
                logger::error(
                    "_SOL_ExplosionsFL requires at least 23 entries; found {}",
                    list ? list->forms.size() : 0);
                return false;
            }

            bool valid = true;
            for (std::size_t index = 0; index <= 22; ++index) {
                auto* entry = list->forms[index];
                if (!entry || !entry->As<RE::BGSExplosion>()) {
                    logger::error(
                        "_SOL_ExplosionsFL[{}] is missing or is not an explosion form",
                        index);
                    valid = false;
                }
            }
            return valid;
        }

        bool ValidateChainableList(RE::BGSListForm* list) {
            constexpr std::array<std::size_t, 4> requiredIndices{ 0, 1, 8, 9 };
            if (!list || list->forms.size() <= requiredIndices.back()) {
                logger::error(
                    "_SOL_ChainableExplosionsFL requires at least 10 entries; found {}",
                    list ? list->forms.size() : 0);
                return false;
            }

            bool valid = true;
            for (const auto index : requiredIndices) {
                auto* entry = list->forms[index];
                if (!entry || !entry->As<RE::BGSExplosion>()) {
                    logger::error(
                        "_SOL_ChainableExplosionsFL[{}] is missing or is not an explosion form",
                        index);
                    valid = false;
                }
            }
            return valid;
        }

        bool ReadGlobal(std::string_view editorID, bool& destination) {
            auto* global = RE::TESForm::LookupByEditorID<RE::TESGlobal>(editorID);
            if (!global) {
                logger::error("Missing required MCM global '{}'", editorID);
                destination = false;
                return false;
            }

            destination = global->value != 0.0F;
            return true;
        }
    }

    void SetupLog() {
        auto logsFolder = SKSE::log::log_directory();
        if (!logsFolder) {
            SKSE::stl::report_and_fail("SKSE log_directory not provided, logs disabled.");
        }

        const auto pluginName = SKSE::PluginDeclaration::GetSingleton()->GetName();
        const auto logFilePath = *logsFolder / std::format("{}.log", pluginName);
        auto sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(logFilePath.string(), true);
        auto pluginLogger = std::make_shared<spdlog::logger>("log", std::move(sink));
        spdlog::set_default_logger(std::move(pluginLogger));

#ifdef _DEBUG
        spdlog::set_level(spdlog::level::trace);
        spdlog::flush_on(spdlog::level::debug);
#else
        spdlog::set_level(spdlog::level::info);
        spdlog::flush_on(spdlog::level::warn);
#endif
    }

    bool InitValues() {
        logger::info("Resolving required gameplay forms");
        formsReady = false;
        bool valid = true;

        Functions::explosionFormList =
            ResolveRequired<RE::BGSListForm>("_SOL_ExplosionsFL", valid);
        Functions::chainableExplosionsFormList =
            ResolveRequired<RE::BGSListForm>("_SOL_ChainableExplosionsFL", valid);
        Functions::marker = ResolveRequired<RE::TESObjectMISC>("_SOL_MarkerBox", valid);
        Functions::OilPool = ResolveRequired<RE::TESObjectACTI>("_SOL_OilPool", valid);
        Functions::BlameSpell = ResolveRequired<RE::SpellItem>("_SOL_BlameSpell", valid);
        Functions::SilverSpell = ResolveRequired<RE::SpellItem>("_SOL_SilverDmgSpell", valid);
        Functions::HeartSpell = ResolveRequired<RE::SpellItem>("_SOL_HeartSpell", valid);
        Functions::GoldCoin = ResolveRequired<RE::TESObjectMISC>("Gold001", valid);
        Functions::ImpulseSm = ResolveRequired<RE::BGSExplosion>("_SOL_ImpulseSm", valid);
        Functions::ImpulseTiny = ResolveRequired<RE::BGSExplosion>("_SOL_ImpulseTiny", valid);

        valid = ValidateExplosionList(Functions::explosionFormList) && valid;
        valid = ValidateChainableList(Functions::chainableExplosionsFormList) && valid;
        formsReady = valid;

        if (!formsReady) {
            logger::critical(
                "Required forms are incomplete; ThrowingStuffVR gameplay processing is disabled");
        }
        return formsReady;
    }

    bool LoadGlobals() {
        logger::info("Loading MCM values from TESGlobal records");
        globalsReady = false;
        bool valid = true;

        valid = ReadGlobal("_SOL_preventingHits", preventingHits) && valid;
        valid = ReadGlobal("_SOL_onlyPlayerHits", onlyPlayerHits) && valid;
        valid = ReadGlobal("_SOL_chainExplosions", chainExplosions) && valid;
        valid = ReadGlobal("_SOL_potionChainExplosions", potionChainExplosions) && valid;
        valid = ReadGlobal("_SOL_followersGetAngry", followersGetAngry) && valid;
        valid = ReadGlobal("_SOL_breakingIsCrime", breakingIsCrime) && valid;
        valid = ReadGlobal("_SOL_breakingDispelsInvis", throwingDispelsInvis) && valid;

        globalsReady = valid;
        if (!globalsReady) {
            logger::critical(
                "MCM globals are incomplete; ThrowingStuffVR gameplay processing is disabled");
        }
        return globalsReady;
    }

    bool IsReady() {
        return formsReady && globalsReady;
    }

    void SetValue(RE::StaticFunctionTag*, int index, int value) {
        const bool enabled = value != 0;
        switch (index) {
        case 1:
            preventingHits = enabled;
            break;
        case 2:
            onlyPlayerHits = enabled;
            break;
        case 3:
            chainExplosions = enabled;
            break;
        case 4:
            potionChainExplosions = enabled;
            break;
        case 5:
            followersGetAngry = enabled;
            break;
        case 6:
            breakingIsCrime = enabled;
            break;
        case 7:
            throwingDispelsInvis = enabled;
            break;
        default:
            logger::warn("_SOL_NativeScript.SetValue ignored invalid index {}", index);
            return;
        }

        logger::debug("MCM setting {} updated to {}", index, enabled);
    }

    bool RegisterFuncs(RE::BSScript::IVirtualMachine* vm) {
        if (!vm) {
            logger::error("Papyrus VM unavailable; _SOL_NativeScript.SetValue was not registered");
            return false;
        }

        vm->RegisterFunction("SetValue", "_SOL_NativeScript", SetValue);
        return true;
    }
}
