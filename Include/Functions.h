#pragma once
#include <unordered_set>
#include <RGBColor.h>
namespace logger = SKSE::log;

namespace Functions {

    extern bool isDelete;
    extern std::unordered_set<RE::FormID> hitCheck;  // used when preventing hits
    extern bool explodeCheck;
    // extern int objectHitId;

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

enum ExplosionType {
        Alcohol = 0,
        isBlood = 1,
        MaterialGlass = 2,
        FireBomb = 3,
        FrostBomb = 5,
        isHeartstone = 6,
        Holybomb = 7,
        Coinpurse = 8,
        OilBomb = 9,
        PoisonBomb = 10,
        IsPoison = 11,
        isPotion = 12,
        ShockBomb = 13,
        MaterialSilver = 14,
        nullWhite = 15,
        Soul = 16,
        WhiteDustBombBig = 18,
        WhiteDustBombSmall = 19,
        BlackDustBombBig = 20,
        BlackDustBombSmall = 21,
        isSoup = 22
    };

    inline constexpr std::pair<ExplosionType, const char*> categories[] = {{Alcohol, "Alcohol"},
                                                                           {FireBomb, "FireBomb"},
                                                                           {FrostBomb, "FrostBomb"},
                                                                           {isHeartstone, "isHeartstone"},
                                                                           {ShockBomb, "ShockBomb"},
                                                                           {PoisonBomb, "PoisonBomb"},
                                                                           {Coinpurse, "Coinpurse"},
                                                                           {OilBomb, "OilBomb"},
                                                                           {MaterialGlass, "MaterialGlass"},
                                                                           {nullWhite, "nullWhite"},
                                                                           {WhiteDustBombBig, "WhiteDustBombBig"},
                                                                           {WhiteDustBombSmall, "WhiteDustBombSmall"},
                                                                           {BlackDustBombBig, "BlackDustBombBig"},
                                                                           {isSoup, "isSoup"},
                                                                           {MaterialSilver, "MaterialSilver"},
                                                                           {isHeartstone, "isHeartstone"},
                                                                           {isBlood, "isBlood"},
    };

    //inline constexpr std::pair<ExplosionType, const char*> undestructibleCategories[] = {
    //    {isHeartstone, "isHeartstone"}};

    bool allowChainExplosion(RE::FormID a_formId);
    bool isExplosion(RE::FormID a_formId);
    bool hasDestruction(RE::TESObjectREFRPtr a_target);
    void DispelInvisibility(RE::Actor* a_actor, bool a_force);
    bool explosionAllowed(RE::FormID source, RE::TESObjectREFRPtr target, RE::TESObjectREFRPtr cause);
    void PatchObjects();
    bool PatchCategory(std::string itemName, RE::TESBoundObject* item, RE::BGSDestructibleObjectForm* destructible,
                       std::string category, Functions::ExplosionType categoryId, std::string itemType);
    void AddDestruction(RE::BGSDestructibleObjectForm* destructible);
    void ApplyPotion(RE::AlchemyItem* a_potion, RE::TESObjectREFR* a_target, RE::Actor* a_cause);
    }