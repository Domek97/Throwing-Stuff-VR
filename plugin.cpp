
#include "../Include/Events.h"
#include "../Include/Config.h"

namespace logger = SKSE::log;

SKSEPluginLoad(const SKSE::LoadInterface* skse) {
    logger::info("start init");
    SKSE::Init(skse);
    Config::SetupLog();

    auto* eventSink = ObjectEventSink::GetSingleton();
    auto* eventSourceHolder = RE::ScriptEventSourceHolder::GetSingleton();

    eventSourceHolder->AddEventSink<RE::TESHitEvent>(eventSink);
    eventSourceHolder->AddEventSink<RE::TESDestructionStageChangedEvent>(eventSink);
    eventSourceHolder->AddEventSink<RE::TESCellFullyLoadedEvent>(eventSink);

    SKSE::GetMessagingInterface()->RegisterListener([](SKSE::MessagingInterface::Message* message) {
#ifdef _DEBUG
        if (GetKeyState(VK_RCONTROL) & 0x800) {
            constexpr auto text1 =
                L"Request for debugger detected. If you wish to attach one and press Ok, do so now if not please press "
                L"Cancel.";
            constexpr auto text2 =
                L"Debugger still not detected. If you wish to continue without one please press Cancel.";
            constexpr auto caption = L"Debugger Required";

            int input = 0;

            do {
                input = MessageBox(NULL, !input ? text1 : text2, caption, MB_OKCANCEL);
            } while (!IsDebuggerPresent() && input != IDCANCEL);
        }
    #endif
        if(message->type == SKSE::MessagingInterface::kDataLoaded) {
            Config::InitValues();
            logger::info("finish init");
        } else if (message->type == SKSE::MessagingInterface::kNewGame|| message->type ==
                   SKSE::MessagingInterface::kPostLoadGame) {
            // TODO: LoadGlobals is not called on new game so chainexplosions stays as 0 until updated
            Config::LoadGlobals();
        }
    });
    SKSE::GetPapyrusInterface()->Register(Config::RegisterFuncs);
    return true;
}