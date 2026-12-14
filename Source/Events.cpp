#pragma once

#include <../Source/RE/TESDestructionStageChangedEvent.h>
#include "../Include/BombHandler.h"
#include "../Include/Functions.h"
#include "../Include/Events.h"
#include "../Include/Config.h"


RE::BSEventNotifyControl ObjectEventSink::ProcessEvent(const RE::TESHitEvent* event, RE::BSTEventSource<RE::TESHitEvent>*) {

    // Don't process anything not patched by this mod
    if (Config::destructibles.find(event->source) == Config::destructibles.end() && Config::destructibles.find(event->target->GetBaseObject()->GetFormID()) == Config::destructibles.end()) {
        return RE::BSEventNotifyControl::kContinue;
    }

    RE::BGSExplosion* sourceExplosion = RE::TESForm::LookupByID<RE::BGSExplosion>(event->source);
    RE::Actor* causePtr = nullptr;
    if (event->cause != nullptr) {
        causePtr = RE::TESForm::LookupByID<RE::Actor>(event->cause->formID);
    }
    RE::TESForm* sourceForm = RE::TESForm::LookupByID(event->source);
    // only process onhit and set explodeCheck for items that are destructible
    if (Functions::hasDestruction(event->target) ||
        event->target->GetBaseObject()->HasKeywordByEditorID("VendorItemSoulGem")) {
        #ifdef _DEBUG
        logger::info("onhit {}", event->target->GetFormID());
        #endif
        // if item with gold value is hit and we are preventing hits, set hitcheck
        if (event->source != NULL &&
            (event->target->GetBaseObject()->GetGoldValue() > -1 ||
             Config::destructibles.at(event->target->GetBaseObject()->GetFormID()) == Functions::ExplosionType::Coinpurse) &&
            (Config::preventingHits ||
             (event->cause != nullptr && !event->cause->IsPlayerRef() && Config::onlyPlayerHits)) &&
            (sourceExplosion == nullptr || sourceExplosion->data.damage > 0)) {
            Functions::hitCheck.insert(event->target->formID);
        }
        // if the player hits with a spell, we want the aoe to explode items too. OnDestructionChanged only
        // triggers on items when directly hit by spells
        if (Functions::explosionAllowed(event->source, event->target, event->cause)) {
            if (event->cause == nullptr) {
                BombHandler::Explode(event->target, BombHandler::chainExplosionCause);
            } else {
                if (Config::throwingDispelsInvis) {
                    Functions::DispelInvisibility(event->cause->As<RE::Actor>(), false);
                }
                BombHandler::chainExplosionCause = causePtr->As<RE::Actor>();
                BombHandler::Explode(event->target, causePtr);
            }
        }
        else {
            event->target->As<RE::TESObjectREFR>()->ClearDestruction();
        }
        // if source explosion doesn't do dmg, onDestructionStageChanged won't be called so don't want to set explodeCheck
        if (!Functions::allowChainExplosion(event->target->formID) && sourceExplosion != nullptr &&
            Functions::isExplosion(event->source) && sourceExplosion->data.damage > 0) {
            Functions::explodeCheck = true;
        }
        // prevent spell aoes from marking hitcheck
        if (event->cause == nullptr && !Functions::isExplosion(event->source)) {
            Functions::hitCheck.erase(event->target->formID);
        }



    // The rest of the method handles when our target is what we threw the object at
    } else if (Config::destructibles.find(sourceForm->GetFormID()) != Config::destructibles.end()) {
        if (sourceForm != nullptr &&
            Config::destructibles.at(sourceForm->GetFormID()) == Functions::ExplosionType::MaterialSilver &&
            // and is not equipped in left or right hand
                    (RE::PlayerCharacter::GetSingleton()->GetEquippedObject(true) == NULL ||
                    RE::PlayerCharacter::GetSingleton()->GetEquippedObject(true)->formID != event->source) &&
                    (RE::PlayerCharacter::GetSingleton()->GetEquippedObject(false) == NULL ||
                    RE::PlayerCharacter::GetSingleton()->GetEquippedObject(false)->formID != event->source)) {
            event->cause->GetMagicCaster(RE::MagicSystem::CastingSource::kInstant)
                ->CastSpellImmediate(Functions::SilverSpell, false, event->target->As<RE::Actor>(), 1.0f, false, 0.0f,
                                        nullptr);
    }
        else if (sourceForm != nullptr &&
                 Config::destructibles.at(sourceForm->GetFormID()) == Functions::ExplosionType::isHeartstone) {
            // todo: maybe have it react if we hit it with a dwemer weapon too?
            event->cause->GetMagicCaster(RE::MagicSystem::CastingSource::kInstant)
                ->CastSpellImmediate(Functions::HeartSpell, false, event->target->As<RE::Actor>(), 1.0f, false, 0.0f,
                                     nullptr);
            if (event->target->As<RE::Actor>()->GetRace()->HasKeywordString("ActorTypeDwarven")) {
                BombHandler::heartstoneHit = true;
            }
        }
    } 
    return RE::BSEventNotifyControl::kContinue;
}

RE::BSEventNotifyControl ObjectEventSink::ProcessEvent(const RE::TESDestructionStageChangedEvent* event,
                                                       RE::BSTEventSource<RE::TESDestructionStageChangedEvent>*) {
    
    // Don't process anything not patched by this mod
    if (Config::destructibles.find(event->target->GetBaseObject()->GetFormID()) == Config::destructibles.end()) {
        return RE::BSEventNotifyControl::kContinue;
    }
#ifdef _DEBUG
    logger::info("destructionstagechanged {}", event->target->GetFormID());
#endif
    if (!Functions::hitCheck.contains((event->target->formID)) || Functions::explodeCheck) {
#ifdef _DEBUG
        logger::info("DESTRUCTION!!");
#endif
        BombHandler::chainExplosionCause = RE::PlayerCharacter::GetSingleton()->As<RE::Actor>();
        if (Config::throwingDispelsInvis &&
            RE::PlayerCharacter::GetSingleton()->AsMagicTarget()->GetVRActiveEffectList() != nullptr) {
            Functions::DispelInvisibility(RE::PlayerCharacter::GetSingleton()->As<RE::Actor>(), false);
        }
        if (Config::hitOnlyDestructibles.find(event->target->GetBaseObject()->GetFormID()) ==
            Config::hitOnlyDestructibles.end()) {
            BombHandler::Explode(event->target, RE::PlayerCharacter::GetSingleton()->As<RE::Actor>());
        } else {
        
        }

    }
#ifdef _DEBUG
    else {
        logger::info("prevented destruction - explodecheck {} hitcheck {}", Functions::explodeCheck,
                     Functions::hitCheck.contains(event->target->formID));
    }
#endif
    Functions::explodeCheck = false;
    Functions::hitCheck.erase(event->target->formID);

    if (Config::destructibles.at(event->target->GetBaseObject()->GetFormID()) == Functions::ExplosionType::isHeartstone) {
        if (BombHandler::heartstoneHit) {
            BombHandler::DestroyBomb(event->target);
            BombHandler::heartstoneHit = false;
        } else {
            event->target->ClearDestruction();
        }
    }
    return RE::BSEventNotifyControl::kContinue;
}

// If we don't have this event, objects placed by mods don't register destruction until they're added to inventory and then dropped
RE::BSEventNotifyControl ObjectEventSink::ProcessEvent(const RE::TESCellFullyLoadedEvent* event,
                                                       RE::BSTEventSource<RE::TESCellFullyLoadedEvent>*) {
    if (!Config::globalsInitialized) {
        Config::LoadGlobals();
    }
    auto* tes = RE::TES::GetSingleton();

    if (tes) {
        tes->ForEachReference([](RE::TESObjectREFR* ref) {
            // don't process items not patched by this mod
            if (!ref || Config::destructibles.find(ref->GetBaseObject()->formID) == Config::destructibles.end()) {
                return RE::BSContainer::ForEachResult::kContinue;
            }
            
            auto* item = ref->GetBaseObject()->As<RE::TESBoundObject>();
            if (item != nullptr) {                
                RE::BGSDestructibleObjectForm* destructible = item->As<RE::BGSDestructibleObjectForm>();
                if (destructible) {
                    ref->SetObjectReference(item);
                    
                }
            }
            return RE::BSContainer::ForEachResult::kContinue;
        });
    }

    return RE::BSEventNotifyControl::kContinue;
}
