#include "BombHandler.h"

#include "Config.h"
#include "Functions.h"

#include <charconv>
#include <random>

namespace BombHandler {
    namespace {
        int ParsePurseAmount(std::string_view name) {
            const auto open = name.find('(');
            const auto close = name.find(')', open == std::string_view::npos ? 0 : open + 1);
            if (open == std::string_view::npos || close == std::string_view::npos ||
                close <= open + 1) {
                return 0;
            }

            int value = 0;
            const auto first = name.data() + open + 1;
            const auto last = name.data() + close;
            const auto [end, error] = std::from_chars(first, last, value);
            return error == std::errc{} && end == last && value > 0 ? value : 0;
        }

        RE::MagicCaster* GetInstantCaster(RE::Actor* actor) {
            return actor
                       ? actor->GetMagicCaster(RE::MagicSystem::CastingSource::kInstant)
                       : nullptr;
        }
    }

    int CheckObjectKeyword(const RE::TESForm* form) {
        if (!form) {
            return -1;
        }

        const auto* potion = form->As<RE::AlchemyItem>();
        if (Functions::HasKeyword(form, "isBlood") && potion) {
            return 1;
        }

        if (potion) {
            if (potion->data.flags.any(RE::AlchemyItem::AlchemyFlag::kPoison) ||
                Functions::HasKeyword(form, "Poison") ||
                Functions::HasKeyword(form, "IsPoison")) {
                return 11;
            }

            if (!potion->data.flags.any(RE::AlchemyItem::AlchemyFlag::kFoodItem) ||
                Functions::HasKeyword(form, "Potion") ||
                Functions::HasKeyword(form, "isPotion")) {
                return 12;
            }
        }

        if (Functions::isCoinPurse(form)) {
            return 8;
        }
        if (Functions::HasKeyword(form, "Alcohol")) {
            return 0;
        }
        if (Functions::HasKeyword(form, "FireBomb")) {
            return 3;
        }
        if (Functions::HasKeyword(form, "FrostBomb")) {
            return 5;
        }
        if (Functions::HasKeyword(form, "ShockBomb")) {
            return 13;
        }
        if (Functions::HasKeyword(form, "PoisonBomb")) {
            return 10;
        }
        if (Functions::HasKeyword(form, "OilBomb")) {
            return 9;
        }
        if (Functions::HasKeyword(form, "Holybomb")) {
            return 7;
        }
        if (Functions::HasKeyword(form, "MaterialGlass")) {
            return 2;
        }
        if (Functions::HasKeyword(form, "nullWhite")) {
            return 15;
        }

        if (Functions::HasKeyword(form, "VendorItemSoulGem") &&
            !Functions::HasKeyword(form, "ReusableSoulGem")) {
            const auto* soulGem = form->As<RE::TESSoulGem>();
            if (!soulGem) {
                logger::warn(
                    "Form {:08X} has VendorItemSoulGem but is not a TESSoulGem",
                    form->GetFormID());
                return -1;
            }
            return soulGem->GetContainedSoul() != RE::SOUL_LEVEL::kNone ? 16 : 17;
        }

        if (Functions::HasKeyword(form, "WhiteDustBombBig")) {
            return 18;
        }
        if (Functions::HasKeyword(form, "WhiteDustBombSmall")) {
            return 19;
        }
        if (Functions::HasKeyword(form, "BlackDustBombBig")) {
            return 20;
        }
        if (Functions::HasKeyword(form, "BlackDustBombSmall")) {
            return 21;
        }
        if (Functions::HasKeyword(form, "isSoup")) {
            return 22;
        }
        return -1;
    }

    void CastPotion(
        RE::AlchemyItem* potion,
        RE::TESObjectREFR& target,
        RE::Actor* cause) {
        auto* targetActor = target.As<RE::Actor>();
        auto* caster = GetInstantCaster(cause);
        if (!potion || !targetActor || !caster) {
            return;
        }

        caster->CastSpellImmediate(
            potion,
            false,
            targetActor,
            1.0F,
            false,
            0.0F,
            nullptr);

        if (Functions::BlameSpell && cause->IsPlayerRef() && !targetActor->IsPlayerRef() &&
            (!targetActor->IsPlayerTeammate() || Config::followersGetAngry) &&
            potion->hostileCount > 0) {
            caster->CastSpellImmediate(
                Functions::BlameSpell,
                false,
                targetActor,
                1.0F,
                false,
                0.0F,
                nullptr);
        }
    }

    bool DestroyBomb(const RE::TESObjectREFRPtr& objectRef) {
        if (!objectRef || !objectRef->GetBaseObject()) {
            return false;
        }

        auto* player = RE::PlayerCharacter::GetSingleton();
        if (player && Config::breakingIsCrime &&
            !objectRef->IsAnOwner(player, true, false)) {
            player->StealAlarm(
                objectRef.get(),
                objectRef->GetBaseObject(),
                objectRef->extraList.GetCount(),
                0,
                objectRef->GetActorOwner(),
                false);
        }

        objectRef->Disable();
        objectRef->SetDelete(true);
        return true;
    }

    int Explode(const RE::TESObjectREFRPtr& objectRef, RE::Actor* cause) {
        if (!objectRef || !Functions::marker || !Functions::explosionFormList) {
            logger::warn("Explosion aborted: target, marker, or explosion list is unavailable");
            return -1;
        }

        auto* base = objectRef->GetBaseObject();
        auto* node = objectRef->Get3D();
        if (!base || !node) {
            logger::debug(
                "Explosion aborted for {:08X}: target base object or 3D is unavailable",
                objectRef->GetFormID());
            return -1;
        }

        const int explosionType = CheckObjectKeyword(base);
        if (explosionType < 0 ||
            static_cast<std::size_t>(explosionType) >= Functions::explosionFormList->forms.size()) {
            logger::debug(
                "Explosion aborted for {:08X}: object classification failed",
                objectRef->GetFormID());
            return -1;
        }

        auto* selected = Functions::explosionFormList->forms[explosionType];
        auto* explosionObject = selected ? selected->As<RE::TESBoundObject>() : nullptr;
        if (!explosionObject || !selected->As<RE::BGSExplosion>()) {
            logger::error(
                "Explosion aborted: _SOL_ExplosionsFL[{}] is missing or has the wrong type",
                explosionType);
            return -1;
        }

        RE::AlchemyItem* potion = nullptr;
        if (explosionType == 11 || explosionType == 12) {
            potion = base->As<RE::AlchemyItem>();
            if (!potion) {
                logger::warn(
                    "Explosion aborted for {:08X}: potion classification has no AlchemyItem",
                    objectRef->GetFormID());
                return -1;
            }
        }

        auto markerRef = objectRef->PlaceObjectAtMe(Functions::marker, false);
        if (!markerRef) {
            logger::warn(
                "Explosion aborted for {:08X}: marker placement failed",
                objectRef->GetFormID());
            return -1;
        }
        markerRef->MoveToNode(objectRef.get(), node);

        auto explosionRef = markerRef->PlaceObjectAtMe(explosionObject, false);
        if (!explosionRef) {
            logger::warn(
                "Explosion aborted for {:08X}: explosion placement failed",
                objectRef->GetFormID());
            markerRef->Disable();
            markerRef->SetDelete(true);
            return -1;
        }

        if (potion) {
            auto* tes = RE::TES::GetSingleton();
            if (!tes) {
                logger::warn("Potion area processing skipped: TES singleton unavailable");
            } else {
                tes->ForEachReferenceInRange(
                    markerRef.get(),
                    200.0F,
                    [&](RE::TESObjectREFR& reference) {
                        CastPotion(potion, reference, cause);
                        return RE::BSContainer::ForEachResult::kContinue;
                    });
            }
        }

        switch (explosionType) {
        case 0: {
            auto* tes = RE::TES::GetSingleton();
            auto* caster = GetInstantCaster(cause);
            if (tes && cause && caster && Functions::BlameSpell) {
                tes->ForEachReferenceInRange(
                    markerRef.get(),
                    200.0F,
                    [&](RE::TESObjectREFR& reference) {
                        auto* targetActor = reference.As<RE::Actor>();
                        if (targetActor && cause->IsPlayerRef() &&
                            !targetActor->IsPlayerRef() &&
                            (!targetActor->IsPlayerTeammate() ||
                             Config::followersGetAngry)) {
                            caster->CastSpellImmediate(
                                Functions::BlameSpell,
                                false,
                                targetActor,
                                1.0F,
                                false,
                                0.0F,
                                nullptr);
                        }
                        return RE::BSContainer::ForEachResult::kContinue;
                    });
            }
            break;
        }
        case 8: {
            if (!Functions::GoldCoin || !Functions::ImpulseSm) {
                logger::warn("Coin-purse extras skipped: required coin or impulse form missing");
                break;
            }

            int amount = 0;
            if (Functions::HasKeyword(base, "onmoPurse")) {
                const auto* displayName = objectRef->GetDisplayFullName();
                amount = ParsePurseAmount(displayName ? displayName : "");
            } else {
                static thread_local std::mt19937 generator{ std::random_device{}() };
                if (Functions::HasKeyword(base, "PurseLarge")) {
                    amount = std::uniform_int_distribution<int>{ 20, 60 }(generator);
                } else if (Functions::HasKeyword(base, "PurseMedium")) {
                    amount = std::uniform_int_distribution<int>{ 10, 40 }(generator);
                } else if (Functions::HasKeyword(base, "PurseSmall")) {
                    amount = std::uniform_int_distribution<int>{ 5, 20 }(generator);
                }
            }

            for (int index = 0; index < amount; ++index) {
                objectRef->PlaceObjectAtMe(Functions::GoldCoin, true);
            }
            objectRef->PlaceObjectAtMe(Functions::ImpulseSm, false);
            break;
        }
        case 9:
            if (Functions::OilPool) {
                markerRef->PlaceObjectAtMe(Functions::OilPool, true);
            }
            break;
        default:
            break;
        }

        if (explosionType != 4 && explosionType != 14) {
            DestroyBomb(objectRef);
            if (explosionType != 8 && Functions::ImpulseTiny) {
                markerRef->PlaceObjectAtMe(Functions::ImpulseTiny, false);
            }
        }

        markerRef->Disable();
        markerRef->SetDelete(true);
        return explosionType;
    }
}
