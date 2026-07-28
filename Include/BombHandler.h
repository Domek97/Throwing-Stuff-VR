#pragma once

namespace BombHandler {
    int CheckObjectKeyword(const RE::TESForm* form);

    void CastPotion(RE::AlchemyItem* potion, RE::TESObjectREFR& target, RE::Actor* cause);
    bool DestroyBomb(const RE::TESObjectREFRPtr& objectRef);

    // Returns the selected explosion-list index, or -1 when setup fails.
    int Explode(const RE::TESObjectREFRPtr& objectRef, RE::Actor* cause);
}
