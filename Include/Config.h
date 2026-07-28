#pragma once

namespace Config {
    extern bool preventingHits;
    extern bool onlyPlayerHits;
    extern bool chainExplosions;
    extern bool potionChainExplosions;
    extern bool followersGetAngry;
    extern bool breakingIsCrime;
    extern bool throwingDispelsInvis;
    // extern bool onlyExplodeOnHit;

    void SetupLog();
    bool InitValues();
    bool IsReady();
    void SetValue(RE::StaticFunctionTag* base, int index, int value);
    bool RegisterFuncs(RE::BSScript::IVirtualMachine* vm);
    bool LoadGlobals();
}
