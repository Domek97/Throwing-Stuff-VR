#include "Events.h"

#include "BombHandler.h"
#include "Config.h"
#include "Functions.h"

namespace {
    RE::MagicCaster* GetInstantCaster(RE::Actor* actor) {
        return actor
                   ? actor->GetMagicCaster(RE::MagicSystem::CastingSource::kInstant)
                   : nullptr;
    }

    bool IsUnequippedProjectileSource(RE::FormID source) {
        auto* player = RE::PlayerCharacter::GetSingleton();
        if (!player) {
            return true;
        }

        const auto* left = player->GetEquippedObject(true);
        const auto* right = player->GetEquippedObject(false);
        return (!left || left->GetFormID() != source) &&
               (!right || right->GetFormID() != source);
    }
}

RE::BSEventNotifyControl ObjectEventSink::ProcessEvent(
    const RE::TESHitEvent* event,
    RE::BSTEventSource<RE::TESHitEvent>*) {
    if (!event || !Config::IsReady() || !event->target) {
        return RE::BSEventNotifyControl::kContinue;
    }

    auto* targetBase = event->target->GetBaseObject();
    if (!targetBase) {
        logger::debug("Ignoring hit event with no target base object");
        return RE::BSEventNotifyControl::kContinue;
    }

    const auto targetID = event->target->GetFormID();
    auto* sourceForm = event->source ? RE::TESForm::LookupByID(event->source) : nullptr;
    auto* sourceExplosion = sourceForm ? sourceForm->As<RE::BGSExplosion>() : nullptr;
    const bool sourceIsExplosion = Functions::isExplosion(event->source);
    auto* causeActor = event->cause ? event->cause->As<RE::Actor>() : nullptr;

    if (Functions::hasDestruction(event->target) ||
        Functions::HasKeyword(targetBase, "VendorItemSoulGem")) {
#ifdef _DEBUG
        logger::info("onhit {:08X}", targetID);
#endif

        const bool shouldPrevent =
            event->source != 0 &&
            (targetBase->GetGoldValue() > -1 || Functions::isCoinPurse(targetBase)) &&
            (Config::preventingHits ||
             (event->cause && !event->cause->IsPlayerRef() && Config::onlyPlayerHits)) &&
            (!sourceExplosion || sourceExplosion->data.damage > 0.0F);

        if (shouldPrevent) {
            Functions::TrackPreventedHit(targetID);
        }
#ifdef _DEBUG
        else {
            logger::info(
                "hitcheck not set. sourceID {:08X}, targetID {:08X}",
                event->source,
                targetID);
        }
#endif

        if (Functions::explosionAllowed(event->source, event->target, event->cause)) {
            auto* explosionCause =
                causeActor ? causeActor : Functions::ResolveChainExplosionCause();
            if (causeActor) {
                Functions::SetChainExplosionCause(causeActor);
                if (Config::throwingDispelsInvis) {
                    Functions::DispelInvisibility(causeActor, false);
                }
            }
            BombHandler::Explode(event->target, explosionCause);
        }

        if (sourceExplosion && sourceIsExplosion &&
            !Functions::allowChainExplosion(event->source) &&
            sourceExplosion->data.damage > 0.0F) {
            Functions::MarkForcedExplosion(targetID);
        }

        if (!event->cause && !sourceIsExplosion) {
            Functions::ForgetPreventedHit(targetID);
        }
        return RE::BSEventNotifyControl::kContinue;
    }

    auto* targetActor = event->target->As<RE::Actor>();
    auto* caster = GetInstantCaster(causeActor);
    if (!sourceForm || !targetActor || !caster) {
        return RE::BSEventNotifyControl::kContinue;
    }

    const bool silverSource =
        Functions::HasKeyword(sourceForm, "WeaponMaterialSilver") ||
        Functions::HasKeyword(sourceForm, "MaterialSilver") ||
        Functions::HasKeyword(sourceForm, "MaterialHoly");
    if (silverSource && Functions::SilverSpell &&
        IsUnequippedProjectileSource(event->source)) {
        caster->CastSpellImmediate(
            Functions::SilverSpell,
            false,
            targetActor,
            1.0F,
            false,
            0.0F,
            nullptr);
        return RE::BSEventNotifyControl::kContinue;
    }

    if (Functions::HeartSpell && Functions::HasKeyword(sourceForm, "isHeartstone")) {
        caster->CastSpellImmediate(
            Functions::HeartSpell,
            false,
            targetActor,
            1.0F,
            false,
            0.0F,
            nullptr);

        auto* race = targetActor->GetRace();
        if (race && race->HasKeywordString("ActorTypeDwarven")) {
            Functions::MarkHeartstoneHit(targetID);
        }
    }

    return RE::BSEventNotifyControl::kContinue;
}

RE::BSEventNotifyControl ObjectEventSink::ProcessEvent(
    const RE::TESDestructionStageChangedEvent* event,
    RE::BSTEventSource<RE::TESDestructionStageChangedEvent>*) {
    if (!event || !Config::IsReady() || !event->target ||
        !event->target->GetBaseObject()) {
        return RE::BSEventNotifyControl::kContinue;
    }

    const auto targetID = event->target->GetFormID();
#ifdef _DEBUG
    logger::info("destructionstagechanged {:08X}", targetID);
#endif

    const bool prevented = Functions::ConsumePreventedHit(targetID);
    const bool forced = Functions::ConsumeForcedExplosion(targetID);
    if (!prevented || forced) {
        auto* player = RE::PlayerCharacter::GetSingleton();
        auto* playerActor = player ? player->As<RE::Actor>() : nullptr;
        Functions::SetChainExplosionCause(playerActor);
        if (playerActor && Config::throwingDispelsInvis) {
            Functions::DispelInvisibility(playerActor, false);
        }
        BombHandler::Explode(event->target, playerActor);
    }
#ifdef _DEBUG
    else {
        logger::info(
            "prevented destruction - forced {} hitcheck {}",
            forced,
            prevented);
    }
#endif

    if (Functions::ConsumeHeartstoneHit(targetID) &&
        Functions::HasKeyword(event->target->GetBaseObject(), "isHeartstone")) {
        BombHandler::DestroyBomb(event->target);
    }

    return RE::BSEventNotifyControl::kContinue;
}
