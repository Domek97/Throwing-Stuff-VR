#pragma once

#include "../Include/BombHandler.h"
#include "../Include/Functions.h"
#include "../Include/Config.h"

namespace BombHandler {
    bool heartstoneHit = false;
    RE::Actor* chainExplosionCause;

    void DestroyBomb(RE::TESObjectREFRPtr a_objectRef) {
        a_objectRef->Disable();
        a_objectRef->SetDelete(true);
        // blame player for harming others' belongings
        if (!a_objectRef->IsAnOwner(RE::PlayerCharacter::GetSingleton(), true, true) && Config::breakingIsCrime) {
            RE::PlayerCharacter::GetSingleton()->StealAlarm(a_objectRef.get(), a_objectRef->GetBaseObject(),
                                                            a_objectRef.get()->extraList.GetCount(), 0,
                                                            a_objectRef->GetActorOwner(), false);
        }
    }

    // a_objectRef: the object exploding
    // a_cause: the actor who caused the object to explode
    int Explode(RE::TESObjectREFRPtr a_objectRef, RE::Actor* a_cause) {
        std::random_device rd;
        std::mt19937 gen(rd());
        int i = 0;
        int amount = 0;

        RE::TESObjectREFRPtr bomb = a_objectRef->PlaceObjectAtMe(Functions::marker, false);
        bomb.get()->MoveToNode(a_objectRef.get(), a_objectRef->Get3D());

        int expType = -1;
        if (Config::destructibles.find(a_objectRef.get()->GetBaseObject()->GetFormID()) != Config::destructibles.end()) {
            expType = Config::destructibles.at(a_objectRef.get()->GetBaseObject()->GetFormID());
        }
        if (expType != -1) {
            RE::TESBoundObject* explosionBoundObject =
            Functions::explosionFormList->forms[expType]->As<RE::TESBoundObject>();

            if (expType == 11 or expType == 12) {
                RE::AlchemyItem* formPotion =
                    RE::TESForm::LookupByID<RE::AlchemyItem>(a_objectRef.get()->GetBaseObject()->GetFormID());
                // color.r, color.g, color.b
                RE::TES::GetSingleton()->ForEachReferenceInRange(bomb.get(), 200.0, [&](RE::TESObjectREFR* a_ref)
                {
                    Functions::ApplyPotion(formPotion, a_ref, a_cause);
                    return RE::BSContainer::ForEachResult::kContinue;
                });
            }
            RE::TESObjectREFRPtr explosionRef = bomb->PlaceObjectAtMe(explosionBoundObject, false);
            
            // TODO: Unfortunately it seems there's an issue with the mesh used for potions that prevents tinting it from doing anything
            // TODO: I need an effect for potions that can actually be tinted before visiting this behavior
            //explosionRef->Load3D(false);
            //if (explosionRef->Is3DLoaded()) {
            //    explosionRef->Get3D()->TintScenegraph(RE::NiColorA(1.0f, 0.0f, 0.0f, 1.0f));
            //}

            // process extra functions for particular explosions
            RE::TESModel* modelPath = a_objectRef->GetBaseObject()->As<RE::TESModel>();
            float angle = 0;
            RE::NiPoint3 origin;

            switch (expType) {
                case 0:  // alcohol
                    RE::TES::GetSingleton()->ForEachReferenceInRange(bomb.get(), 200.0, [&](RE::TESObjectREFR* a_ref) {
                            RE::Actor* targetActor = a_ref->As<RE::Actor>();
                            if (targetActor != nullptr && a_cause->IsPlayerRef() && !targetActor->IsPlayerRef() &&
                                (!targetActor->IsPlayerTeammate() || Config::followersGetAngry)) {
                                a_cause->GetMagicCaster(RE::MagicSystem::CastingSource::kInstant)
                                    ->CastSpellImmediate(Functions::BlameSpell, false, targetActor, 1.0f, false,0.0f, nullptr);
                            }
                            return RE::BSContainer::ForEachResult::kContinue;
                        });
                    break;
                case 8:  // coin
                    if (a_objectRef->GetBaseObject()->GetFormEditorID() == "onmoCoinPurse") {
                        std::string name = a_objectRef->GetDisplayFullName();
                        amount = atoi(name.substr(name.find_first_of("(") + 1, (name.find_first_of(")") - name.find_first_of("("))).c_str());
                    } else if (std::string(modelPath->GetModel()).contains("coinbaglarge")) {
                        std::uniform_int_distribution<> distrib(20, 60);
                        amount = distrib(gen);
                    } else if (std::string(modelPath->GetModel()).contains("coinbagmed")) {
                        std::uniform_int_distribution<> distrib(10, 40);
                        amount = distrib(gen);
                    } else if (std::string(modelPath->GetModel()).contains("coinbagsmall")) {
                        std::uniform_int_distribution<> distrib(5, 20);
                        amount = distrib(gen);
                    } else {
                        // default to medium coin bag if the item doesn't match any
                        std::uniform_int_distribution<> distrib(10, 40);
                        amount = distrib(gen);
                    }
                    origin = a_objectRef->GetPosition();

                    while (i < amount) {
                        angle = 6.28318530718 * static_cast<float>(i) / static_cast<float>(amount);

                        float offsetX = std::cos(angle) * 9;
                        float offsetY = std::sin(angle) * 9;

                        RE::TESObjectREFRPtr coin = a_objectRef->PlaceObjectAtMe(Functions::GoldCoin, true);

                        if (coin) {
                            RE::NiPoint3 position = origin;
                            position.x += offsetX;
                            position.y += offsetY;

                            coin->SetPosition(position);

                            RE::NiPoint3 rotation = coin->GetAngle();
                            rotation.z = angle;

                            coin->SetAngle(rotation);
                        }

                        i++;
                    }
                    a_objectRef->PlaceObjectAtMe(Functions::ImpulseSm, false);
                    break;
                case 9:  // dwarven oil
                    bomb->PlaceObjectAtMe(Functions::OilPool, true);
                    // Papyrus - _SOL_OilPoolScript: MoveToNearestNavMesh()
                    break;
            }
            if (expType != 4 && expType != 14) {
                DestroyBomb(a_objectRef);
                if (expType != 8) { // coin already has impulse, doesn't need this one
                    bomb->PlaceObjectAtMe(Functions::ImpulseTiny, false);
                }
            }
        }
        return expType;
    }
}