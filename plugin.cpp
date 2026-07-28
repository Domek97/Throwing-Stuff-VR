
#include "Events.h"
#include "Config.h"
#include "Functions.h"

namespace logger = SKSE::log;

SKSEPluginLoad(const SKSE::LoadInterface* skse) {
    logger::info("start init");
    SKSE::Init(skse);
    Config::SetupLog();

    auto* eventSink = ObjectEventSink::GetSingleton();
    auto* eventSourceHolder = RE::ScriptEventSourceHolder::GetSingleton();

    eventSourceHolder->AddEventSink<RE::TESHitEvent>(eventSink);
    eventSourceHolder->AddEventSink<RE::TESDestructionStageChangedEvent>(eventSink);
    
    SKSE::GetMessagingInterface()->RegisterListener([](SKSE::MessagingInterface::Message* message) {
        if (!message) {
            return;
        }

        if (message->type == SKSE::MessagingInterface::kDataLoaded) {
            Functions::ClearEventState();
            Config::InitValues();
            logger::info("Finished resolving data");
        } else if (message->type == SKSE::MessagingInterface::kPostLoadGame ||
                   message->type == SKSE::MessagingInterface::kNewGame) {
            Functions::ClearEventState();
            Config::LoadGlobals();
        }
    });
    SKSE::GetPapyrusInterface()->Register(Config::RegisterFuncs);
    return true;
}
