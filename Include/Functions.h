#pragma once

#include <string_view>

namespace logger = SKSE::log;

namespace Functions {
    extern RE::BGSListForm* explosionFormList;
    extern RE::BGSListForm* chainableExplosionsFormList;
    extern RE::TESObjectMISC* marker;
    extern RE::TESObjectMISC* GoldCoin;
    extern RE::TESObjectACTI* OilPool;
    extern RE::BGSExplosion* ImpulseSm;
    extern RE::BGSExplosion* ImpulseTiny;

    extern RE::SpellItem* BlameSpell;
    extern RE::SpellItem* SilverSpell;
    extern RE::SpellItem* HeartSpell;

    bool HasKeyword(const RE::TESForm* form, std::string_view editorID);
    bool allowChainExplosion(RE::FormID sourceFormID);
    bool isExplosion(RE::FormID formID);
    bool isCoinPurse(const RE::TESForm* form);
    bool hasDestruction(const RE::TESObjectREFRPtr& target);
    void DispelInvisibility(RE::Actor* actor, bool force);
    bool explosionAllowed(
        RE::FormID source,
        const RE::TESObjectREFRPtr& target,
        const RE::TESObjectREFRPtr& cause);

    void TrackPreventedHit(RE::FormID targetID);
    bool ConsumePreventedHit(RE::FormID targetID);
    void ForgetPreventedHit(RE::FormID targetID);

    void MarkForcedExplosion(RE::FormID targetID);
    bool ConsumeForcedExplosion(RE::FormID targetID);

    void MarkHeartstoneHit(RE::FormID targetID);
    bool ConsumeHeartstoneHit(RE::FormID targetID);

    void SetChainExplosionCause(RE::Actor* actor);
    RE::Actor* ResolveChainExplosionCause();
    void ClearEventState();
}
