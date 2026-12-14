#pragma once
#include <SimpleIni.h>
#include "../Include/Functions.h"
#include <spdlog/sinks/basic_file_sink.h>

// Credit to Shizof for his Config.cpp in SpellWhellVR, which this implementation is based off of


namespace Config {
    CSimpleIniA ini;

    struct ExplosionRecord {
        std::string item;
        std::string itemType;
        std::string category;
    };

    bool preventingHits = false;
    bool onlyPlayerHits = false;
    bool chainExplosions = false;
    bool potionChainExplosions = false;
    bool followersGetAngry = false;
    bool breakingIsCrime = false;
    bool throwingDispelsInvis = false;
    bool globalsInitialized = false;
    
    // populated from throwingstuff_categories.ini
    std::unordered_map<std::string, ExplosionRecord> explosions = {};
    std::unordered_map<std::string, ExplosionRecord> exclusionsDict = {};

    std::unordered_map<RE::FormID, Functions::ExplosionType> destructibles = {};
    std::unordered_map<RE::FormID, Functions::ExplosionType> hitOnlyDestructibles = {}; // items that only trigger if they hit something, like heart stone hitting dwemer

    void SetupLog() {
        auto logsFolder = SKSE::log::log_directory();

        if (!logsFolder) SKSE::stl::report_and_fail("SKSE log_directory not provided, logs disabled.");

        auto pluginName = SKSE::PluginDeclaration::GetSingleton()->GetName();

        auto logFilePath = *logsFolder / std::format("{}.log", pluginName);

        auto fileLoggerPtr = std::make_shared<spdlog::sinks::basic_file_sink_mt>(logFilePath.string(), true);

        auto loggerPtr = std::make_shared<spdlog::logger>("log", std::move(fileLoggerPtr));

        spdlog::set_default_logger(std::move(loggerPtr));

        spdlog::set_level(spdlog::level::trace);

        spdlog::flush_on(spdlog::level::trace);
    }

    // read from INI
    void GetExplosions() {
        std::string runtimeDirectory = std::filesystem::current_path().string();
        std::string iniDirectory = runtimeDirectory + "\\Data\\Throwing Things\\";

        logger::debug("{}", runtimeDirectory.data());

        for (const auto& entry : std::filesystem::directory_iterator(iniDirectory)) {
            if (entry.is_regular_file()) {
                std::ifstream file(entry.path());
                std::string line;
                std::string category;
                bool skipLines = true;

                // Process each line as needed
                while (getline(file, line)) {
                    // skip all of the explanation lines
                    if (skipLines && line.starts_with("; Category")) {
                        skipLines = false;
                    }

                    if (!skipLines) {
                        // Check for new category
                        if (line.starts_with("; Category ")) {
                            line.replace(line.find_first_of("; Category "), 11, "");
                            if (line.contains("[D]")) {
                                line.replace(line.find_first_of("[D]"), 3, "");
                            }
                            category = line.substr(0, line.find('-') - 1);
                        } else if (line != "" && !line.starts_with(";")) {
                            logger::debug("{}", line);
                            ExplosionRecord record;
                            record.category = category;
                            record.item = line.substr(0, line.find_first_of("|"));
                            record.itemType = line.substr(line.find_first_of("|") + 1, line.length() + 1);

                            if (line.at(0) == '-') {
                                std::transform(record.item.begin() + 1, record.item.end(), record.item.begin() + 1,
                                               ::tolower);

                                exclusionsDict.insert({record.item.substr(1) + "|" + record.itemType, record});
                            } else {
                                std::transform(record.item.begin(), record.item.end(), record.item.begin(), ::tolower);

                                explosions.insert({record.item + "|" + record.itemType, record});
                            }
                        }
                    }
                }
            }
        }
    }

    // Initialize forms we need for the entire session
    void InitValues() {
        logger::info("Initializing values.");
        
        Functions::explosionFormList = RE::TESForm::LookupByEditorID<RE::BGSListForm>("_SOL_ExplosionsFL");
        Functions::chainableExplosionsFormList = RE::TESForm::LookupByEditorID<RE::BGSListForm>("_SOL_ChainableExplosionsFL");
        Functions::marker = RE::TESForm::LookupByEditorID<RE::TESObjectMISC>("_SOL_MarkerBox");
        Functions::OilPool = RE::TESForm::LookupByEditorID<RE::TESObjectACTI>("_SOL_OilPool");
        Functions::BlameSpell = RE::TESForm::LookupByEditorID<RE::SpellItem>("_SOL_BlameSpell");
        Functions::SilverSpell = RE::TESForm::LookupByEditorID<RE::SpellItem>("_SOL_SilverDmgSpell");
        Functions::HeartSpell = RE::TESForm::LookupByEditorID<RE::SpellItem>("_SOL_HeartSpell");
        Functions::GoldCoin = RE::TESForm::LookupByEditorID<RE::TESObjectMISC>("Gold001");
        Functions::ImpulseSm = RE::TESForm::LookupByEditorID<RE::BGSExplosion>("_SOL_ImpulseSm");
        Functions::ImpulseTiny = RE::TESForm::LookupByEditorID<RE::BGSExplosion>("_SOL_ImpulseTiny");

        GetExplosions();

        Functions::PatchObjects();

        // default values, to be overwritten in LoadGlobals
        Config::preventingHits = false;
        Config::onlyPlayerHits = true;
        Config::chainExplosions = true;
        Config::potionChainExplosions = false;
        Config::followersGetAngry = false;
        Config::breakingIsCrime = true;
        Config::throwingDispelsInvis = true;

    }

    void LoadGlobals() {
        std::string configPath =
            std::filesystem::current_path().string() + "\\Data\\SKSE\\Plugins\\ThrowingStuffVR.ini";

        Config::ini.SetUnicode();

        SI_Error rc = Config::ini.LoadFile(configPath.c_str());
        if (rc < 0) {
            logger::info("couldn't open INI. config path was: {}", configPath);
        } else {
            logger::info("found INI. Loading values.");
            Config::preventingHits = Config::ini.GetBoolValue("Settings", "preventHits");
            Config::onlyPlayerHits = Config::ini.GetBoolValue("Settings", "onlyPlayerHits");
            Config::chainExplosions = Config::ini.GetBoolValue("Settings", "chainExplosions");
            Config::potionChainExplosions = Config::ini.GetBoolValue("Settings", "potionChainExplosions");
            Config::followersGetAngry = Config::ini.GetBoolValue("Settings", "followersGetAngry");
            Config::breakingIsCrime = Config::ini.GetBoolValue("Settings", "breakingIsCrime");
            Config::throwingDispelsInvis = Config::ini.GetBoolValue("Settings", "throwingDispelsInvis");
        }
        
        Config::globalsInitialized = true;

        RE::TESForm::LookupByEditorID<RE::TESGlobal>("_SOL_preventingHits")->value = preventingHits;
        RE::TESForm::LookupByEditorID<RE::TESGlobal>("_SOL_onlyPlayerHits")->value = onlyPlayerHits;
        RE::TESForm::LookupByEditorID<RE::TESGlobal>("_SOL_chainExplosions")->value = chainExplosions;
        RE::TESForm::LookupByEditorID<RE::TESGlobal>("_SOL_potionChainExplosions")->value = potionChainExplosions;
        RE::TESForm::LookupByEditorID<RE::TESGlobal>("_SOL_followersGetAngry")->value = followersGetAngry;
        RE::TESForm::LookupByEditorID<RE::TESGlobal>("_SOL_breakingIsCrime")->value = breakingIsCrime;
        RE::TESForm::LookupByEditorID<RE::TESGlobal>("_SOL_breakingDispelsInvis")->value = throwingDispelsInvis;

        //preventingHits = RE::TESForm::LookupByEditorID<RE::TESGlobal>("_SOL_preventingHits")->value;
        //onlyPlayerHits = RE::TESForm::LookupByEditorID<RE::TESGlobal>("_SOL_onlyPlayerHits")->value;
        //chainExplosions = RE::TESForm::LookupByEditorID<RE::TESGlobal>("_SOL_chainExplosions")->value;
        //potionChainExplosions = RE::TESForm::LookupByEditorID<RE::TESGlobal>("_SOL_potionChainExplosions")->value;
        //followersGetAngry = RE::TESForm::LookupByEditorID<RE::TESGlobal>("_SOL_followersGetAngry")->value;
        //breakingIsCrime = RE::TESForm::LookupByEditorID<RE::TESGlobal>("_SOL_breakingIsCrime")->value;
        //throwingDispelsInvis = RE::TESForm::LookupByEditorID<RE::TESGlobal>("_SOL_breakingDispelsInvis")->value;
    }

    /// This function is used to set ini config parameters from MCM to skse plugin.
    void SetValue(RE::StaticFunctionTag* base, int index, int value) {
        switch (index) { 
        case 1:
            preventingHits = value;
            break;
        case 2:
            onlyPlayerHits = value;
            break;
        case 3:
            chainExplosions = value;
            break;
        case 4:
            potionChainExplosions = value;
            break;
        case 5:
            followersGetAngry = value;
            break;
        case 6:
            breakingIsCrime = value;
            break;
        case 7:
            throwingDispelsInvis = value;
            break;
        }
    }

    bool RegisterFuncs(RE::BSScript::IVirtualMachine *vm) {
        vm->RegisterFunction("SetValue", "_SOL_NativeScript", SetValue);

        return true;
    }
    
}