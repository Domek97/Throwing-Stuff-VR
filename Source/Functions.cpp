#pragma once
#include "../Include/Functions.h"
#include "../Include/Config.h"
#include <unordered_set>


namespace logger = SKSE::log;

namespace Functions {
    

    bool isDelete = false;
    std::unordered_set<RE::FormID> hitCheck;  // used when preventing hits
    bool explodeCheck = false; // used when preventing chain explosions

    RE::BGSListForm* explosionFormList;
    RE::BGSListForm* chainableExplosionsFormList;
    RE::TESObjectMISC* marker;
    RE::TESObjectMISC* GoldCoin;
    RE::TESObjectACTI* OilPool;
    RE::SpellItem* BlameSpell;
    RE::SpellItem* SilverSpell;
    RE::SpellItem* HeartSpell;
    RE::BGSExplosion* ImpulseSm;
    RE::BGSExplosion* ImpulseTiny;

    // if chaining explosions option is true, 
    // allow chain explosion if we are also allowing potion chains, or 
    // if we're not allowing potion chains and formId is not alcohol, blood, potion or poison
    bool allowChainExplosion(RE::FormID a_formId) {
        return (Config::chainExplosions &&
                (Config::potionChainExplosions ||
                 (!Config::potionChainExplosions &&
                                       a_formId != chainableExplosionsFormList->forms[0]->GetFormID() &&
                a_formId != chainableExplosionsFormList->forms[1]->GetFormID() &&
                a_formId != chainableExplosionsFormList->forms[8]->GetFormID() &&
                a_formId != chainableExplosionsFormList->forms[9]->GetFormID())));
    }

    bool isExplosion(RE::FormID a_formId) { 
        for (RE::TESForm* form : chainableExplosionsFormList->forms) {
            if (form->GetFormID() == a_formId) {
                return true;
            } 
        }
        return false;
    }
    
    bool hasDestruction(RE::TESObjectREFRPtr a_target) {
        RE::TESObjectMISC* targetMisc;
        RE::AlchemyItem* targetAlchemy;
        RE::IngredientItem* targetIngredient;
        RE::TESFlora* targetFlora;
        RE::TESSoulGem* targetSG;

        switch (a_target->GetBaseObject()->GetFormType()) {
            case RE::FormType::AlchemyItem:
                targetAlchemy = a_target->GetBaseObject()->As<RE::AlchemyItem>();
                return targetAlchemy->BGSDestructibleObjectForm::data != nullptr;
                break;
            case RE::FormType::Misc:
                targetMisc = a_target->GetBaseObject()->As<RE::TESObjectMISC>();
                return targetMisc->BGSDestructibleObjectForm::data != nullptr;
                break;
            case RE::FormType::Ingredient:
                targetIngredient = a_target->GetBaseObject()->As<RE::IngredientItem>();
                return targetIngredient->BGSDestructibleObjectForm::data != nullptr;
                break;
            case RE::FormType::Flora:
                targetFlora = a_target->GetBaseObject()->As<RE::TESFlora>();
                return targetFlora->BGSDestructibleObjectForm::data != nullptr;
            case RE::FormType::SoulGem:
                targetSG = a_target->GetBaseObject()->As<RE::TESSoulGem>();
                return targetSG->BGSDestructibleObjectForm::data != nullptr;
            default:
                return false;
                break;
        }
    }

    void DispelInvisibility(RE::Actor* a_actor, bool a_force) {
        std::vector<RE::ActiveEffect*> queued;
        a_actor->AsMagicTarget()->VisitActiveEffects([&](RE::ActiveEffect* effect) {
            const auto setting = effect ? effect->GetBaseObject() : nullptr;
            if (setting && setting->HasArchetype(RE::EffectArchetypes::ArchetypeID::kInvisibility)) {
                queued.push_back(effect);
            }
            return RE::BSContainer::ForEachResult::kContinue;
        });
        for (const auto& effect : queued) {
            effect->Dispel(a_force);
        }
    }

    
    bool explosionAllowed(RE::FormID source, RE::TESObjectREFRPtr target, RE::TESObjectREFRPtr cause) {
        // prevent if it is a quest item (and an item being handled from our mod) 
        // hopefully the extra check here will prevent incompatibilities with other mods that actually want the quest object to destruct
        bool isQuestItem = target->HasQuestObject() && Config::destructibles.find(target.get()->GetBaseObject()->GetFormID()) != Config::destructibles.end();
        
        // prevent if we are preventing hits and source is not an explosion
        bool blockingHits = /*Config::ini.GetBoolValue("Settings", "preventHits")*/ Config::preventingHits && !isExplosion(source);
        
        // allow if the source is an explosion or target is a soulgem and the chain explosion is allowed
        bool validChainExplosion = ((isExplosion(source) || target->HasKeywordByEditorID("VendorItemSoulGem")) && allowChainExplosion(source)) || !isExplosion(source);
        
        // allow if the player is the cause, or the cause is somebody other than the player and we are not only registering player hits
        bool isValidCause = !Config::onlyPlayerHits || (Config::onlyPlayerHits && cause == nullptr || (cause != nullptr && cause->IsPlayerRef()));

        return !isQuestItem && !blockingHits && validChainExplosion && isValidCause;
    }

    void PatchObjects() {
        auto* dataHandler = RE::TESDataHandler::GetSingleton();

        if (!dataHandler) {
            return;
        }

        const auto& alchemyItems = dataHandler->GetFormArray<RE::AlchemyItem>();
        const auto& miscItems = dataHandler->GetFormArray<RE::TESObjectMISC>();
        const auto& ingredientItems = dataHandler->GetFormArray<RE::IngredientItem>();
        const auto& floraItems = dataHandler->GetFormArray<RE::TESFlora>();
        const auto& soulGems = dataHandler->GetFormArray<RE::TESSoulGem>();
        const auto& weapons = dataHandler->GetFormArray<RE::TESObjectWEAP>();
        const auto& armor = dataHandler->GetFormArray<RE::TESObjectARMO>();

        for (auto* item : alchemyItems) {
            bool skipSection = false;
            bool excluded = false;
            auto* destructible = item->As<RE::BGSDestructibleObjectForm>();
            if (destructible->data) {
                logger::info("AlchemyItem: {}|{} | FormID: {:08X} Already has destruction data",
                             item->GetFile(0)->GetFilename(), item->GetName(), item->GetFormID());
                continue;
            }

            std::string itemName = item->GetFullName();
            
            std::transform(itemName.begin(), itemName.end(), itemName.begin(),
                           ::tolower);
            
            Config::ExplosionRecord excludedRecord;

            ///////////////////////////////////////////////////////////////////////////////////////////////////
            /// Begin default potion/poison patching
            if (Config::exclusionsDict.contains(itemName + std::string("|AlchemyItem")) &&
                Config::exclusionsDict.at(itemName + std::string("|AlchemyItem")).itemType ==
                    "AlchemyItem" &&
                (Config::exclusionsDict.at(itemName + std::string("|AlchemyItem")).category ==
                     "isPoison" ||
                 Config::exclusionsDict.at(itemName + std::string("|AlchemyItem")).category ==
                        "isPotion")) {
                excludedRecord = Config::exclusionsDict.at(itemName + std::string("|AlchemyItem"));
            }
            // Skip items that can't have destruction data
            if (!destructible || item->GetFullName() == "") {
                continue;
            }
            if (excludedRecord.item != "") {
                skipSection = true;
            }

            // Skip wildcard exclusions
            if (!skipSection) {
                for (const auto& exclusion : Config::exclusionsDict) {
                    if (!exclusion.first.empty() && exclusion.first[0] == '*') {
                        if (std::string(itemName)
                                    .find(exclusion.first.substr(1, exclusion.first.find_first_of("|") - 1)) !=
                                std::string::npos &&
                            exclusion.second.itemType == "AlchemyItem" &&
                            (exclusion.second.category == "isPotion" || exclusion.second.category == "isPoison")) {
                            skipSection = true;
                            break;
                        }
                    }
                }
            }

            bool found = true;
            if (!skipSection) {
                // don't patch food as a potion unless the ini includes it as a potion
                if (item->IsFood() && Config::explosions.find(item->GetFullName()) == Config::explosions.end()) {
                    found = false;
                    for (const auto& explosion : Config::explosions) {
                        if (explosion.first[0] == '*') {
                            if (std::string(item->GetFullName()).find(explosion.first.substr(1, explosion.first.find_first_of("|") - 1)) != std::string::npos &&
                                explosion.second.itemType == "AlchemyItem" &&
                                (explosion.second.category == "isPoison" || explosion.second.category == "isPotion")) {
                                found = true;
                                break;
                            }
                        }
                    }
                }
            }

            if (!found) {
                skipSection = true;
            }

            if (!skipSection) {

                AddDestruction(destructible);

                if (!destructible->data) {
                    logger::info("Failed to give destruction data to Potion: {}", item->GetName());
                    continue;
                }

                logger::info("Potion: {} | {} | FormID: {:08X}", item->GetFile(0)->GetFilename(), item->GetName(),
                             item->GetFormID());
                Config::destructibles.insert({item->GetFormID(), item->IsPoison() ? Functions::ExplosionType::IsPoison : Functions::ExplosionType::isPotion});
                continue;
            }

            /// End default potion/poison patching
            ////////////////////////////////////////////////////////////////////////////

            for (const auto& [categoryId, categoryName] : categories) {
                if (PatchCategory(itemName, item->As<RE::TESBoundObject>(), destructible, categoryName, categoryId, "AlchemyItem")) {
                    break;
                }
            }

        }

        for (RE::TESObjectMISC* item : miscItems) {
            std::string itemName = item->GetFullName();
            std::transform(itemName.begin(), itemName.end(), itemName.begin(), ::tolower);

            auto* destructible = item->As<RE::BGSDestructibleObjectForm>();
            // Skip items that can't have destruction data
            if (!destructible || item->GetFullName() == "") {
                continue;
            }
            if (destructible->data) {
                logger::info("MiscItem: {}|{} | FormID: {:08X} Already has destruction data",
                             item->GetFile(0)->GetFilename(), item->GetName(), item->GetFormID());
                continue;
            }
            for (const auto& [categoryId, categoryName] : categories) {
                if (PatchCategory(itemName, item->As<RE::TESBoundObject>(), destructible, categoryName, categoryId, "MiscItem")) {
                    break;
                }
            }
        }

        for (RE::IngredientItem* item : ingredientItems) {
            std::string itemName = item->GetFullName();
            std::transform(itemName.begin(), itemName.end(), itemName.begin(), ::tolower);

            auto* destructible = item->As<RE::BGSDestructibleObjectForm>();
            // Skip items that can't have destruction data
            if (!destructible || item->GetFullName() == "") {
                continue;
            }
            if (destructible->data) {
                logger::info("IngredientItem: {}|{} | FormID: {:08X} Already has destruction data",
                             item->GetFile(0)->GetFilename(), item->GetName(), item->GetFormID());
                continue;
            }
            for (const auto& [categoryId, categoryName] : categories) {
                if (PatchCategory(itemName, item->As<RE::TESBoundObject>(), destructible, categoryName, categoryId, "IngredientItem")) {
                    break;
                }
            }
        }

        for (RE::TESFlora* item : floraItems) {
            std::string itemName = item->GetFullName();
            std::transform(itemName.begin(), itemName.end(), itemName.begin(), ::tolower);

            auto* destructible = item->As<RE::BGSDestructibleObjectForm>();
            // Skip items that can't have destruction data
            if (!destructible || item->GetFullName() == "") {
                continue;
            }
            if (destructible->data) {
                logger::info("Flora: {}|{} | FormID: {:08X} Already has destruction data",
                             item->GetFile(0)->GetFilename(), item->GetName(), item->GetFormID());
                continue;
            }
            std::string model = std::string(item->As<RE::TESModel>()->model);
            std::transform(model.begin(), model.end(), model.begin(), ::tolower);
            if (model.contains("coinbaglarge") || model.contains("coinbagmed") || model.contains("coinbagsmall")) {
                AddDestruction(destructible);
                logger::info("{}: {} | {} | FormID: {:08X}", "Coinpurse", item->GetFile(0)->GetFilename(), item->GetName(),
                             item->GetFormID());
                Config::destructibles.insert({item->GetFormID(), Functions::ExplosionType::Coinpurse});
                continue;
            }
            for (const auto& [categoryId, categoryName] : categories) {
                //PatchSpecialCategory()
                if (PatchCategory(itemName, item->As<RE::TESBoundObject>(), destructible, categoryName, categoryId,"Flora")) {
                    break;
                }
            }
        }

        for (RE::TESObjectWEAP* item : weapons) {
            std::string itemName = item->GetFullName();
            std::transform(itemName.begin(), itemName.end(), itemName.begin(), ::tolower);

            auto* destructible = item->As<RE::BGSDestructibleObjectForm>();
            // Skip items that can't have destruction data
            if (!destructible || item->GetFullName() == "") {
                continue;
            }
            if (destructible->data) {
                logger::info("Weapon: {}|{} | FormID: {:08X} Already has destruction data",
                             item->GetFile(0)->GetFilename(), item->GetName(), item->GetFormID());
                continue;
            }
            for (const auto& [categoryId, categoryName] : categories) {
                if (PatchCategory(itemName, item->As<RE::TESBoundObject>(), destructible, categoryName, categoryId,
                                  "Weapon")) {
                    break;
                }
            }
        }

        
        for (RE::TESObjectARMO* item : armor) {
            std::string itemName = item->GetFullName();
            std::transform(itemName.begin(), itemName.end(), itemName.begin(), ::tolower);

            auto* destructible = item->As<RE::BGSDestructibleObjectForm>();
            // Skip items that can't have destruction data
            if (!destructible || item->GetFullName() == "") {
                continue;
            }
            if (destructible->data) {
                logger::info("Armor: {}|{} | FormID: {:08X} Already has destruction data",
                             item->GetFile(0)->GetFilename(), item->GetName(), item->GetFormID());
                continue;
            }
            for (const auto& [categoryId, categoryName] : categories) {
                if (PatchCategory(itemName, item->As<RE::TESBoundObject>(), destructible, categoryName, categoryId,
                                  "Armor")) {
                    break;
                }
            }
        }

        for (RE::TESSoulGem* item : soulGems) {

            // Don't want to explode any important soul gems
            if (!item->HasKeywordByEditorID("VendorItemSoulGem")) {
                continue;
            }
            bool skipSection = false;
            bool excluded = false;
            auto* destructible = item->As<RE::BGSDestructibleObjectForm>();
            if (destructible->data) {
                logger::info("SoulGem: {}|{} | FormID: {:08X} Already has destruction data",
                             item->GetFile(0)->GetFilename(), item->GetName(), item->GetFormID());
                continue;
            }

            std::string itemName = item->GetFullName();

            std::transform(itemName.begin(), itemName.end(), itemName.begin(), ::tolower);

            Config::ExplosionRecord excludedRecord;

            ///////////////////////////////////////////////////////////////////////////////////////////////////
            /// Begin default soulgem patching
            if (Config::exclusionsDict.contains(itemName + std::string("|SoulGem")) &&
                Config::exclusionsDict.at(itemName + std::string("|SoulGem")).itemType == "SoulGem" &&
                (Config::exclusionsDict.at(itemName + std::string("|SoulGem")).category == "SoulGem")) {
                excludedRecord = Config::exclusionsDict.at(itemName + std::string("|SoulGem"));
            }
            // Skip items that can't have destruction data
            if (!destructible || item->GetFullName() == "") {
                continue;
            }
            if (excludedRecord.item != "") {
                skipSection = true;
            }

            // Skip wildcard exclusions
            if (!skipSection) {
                for (const auto& exclusion : Config::exclusionsDict) {
                    if (!exclusion.first.empty() && exclusion.first[0] == '*') {
                        if (std::string(itemName).find(exclusion.first.substr(
                                1, exclusion.first.find_first_of("|") - 1)) != std::string::npos &&
                            exclusion.second.itemType == "SoulGem" && exclusion.second.category == "SoulGem") {
                            skipSection = true;
                            break;
                        }
                    }
                }
            }

            if (!skipSection) {
                AddDestruction(destructible);

                if (!destructible->data) {
                    logger::info("Failed to give destruction data to Soul Gem: {}", item->GetName());
                    continue;
                }

                logger::info("Soul Gem: {} | {} | FormID: {:08X}", item->GetFile(0)->GetFilename(), item->GetName(),
                             item->GetFormID());
                Config::destructibles.insert({item->GetFormID(), Functions::ExplosionType::Soul});
                continue;
            }

            /// End default soulgem patching
            ////////////////////////////////////////////////////////////////////////////


        }

    }

    bool PatchCategory(std::string itemName, RE::TESBoundObject* item,
                       RE::BGSDestructibleObjectForm * destructible, std::string category, Functions::ExplosionType categoryId, std::string itemType) {
        Config::ExplosionRecord excludedRecord = Config::ExplosionRecord();
        if (Config::exclusionsDict.contains(itemName + std::string("|" + itemType)) &&
            Config::exclusionsDict.at(itemName + std::string("|" + itemType)).itemType == itemType &&
            Config::exclusionsDict.at(itemName + std::string("|" + itemType)).category == category) {
            excludedRecord = Config::exclusionsDict.at(itemName + std::string("|" + itemType));
        }

        // everything with silver keyword should be patched really
        if (category == "MaterialSilver" && item->HasKeywordByEditorID("MaterialSilver")) {
            Config::hitOnlyDestructibles.insert({item->GetFormID(), categoryId});
            return true;
        }

        // Skip items that can't have destruction data
        if (destructible == nullptr || excludedRecord.item != "" || itemName == "") {
            return false;
        }
        // Skip excluded items
        if (excludedRecord.item != "") {
            return false;
        }

        // Skip wildcard exclusions
        for (const auto& exclusion : Config::exclusionsDict) {
            if (!exclusion.first.empty() && exclusion.first[0] == '*') {
                std::string exclusionName = exclusion.first.substr(1, exclusion.first.find_first_of("|") - 1);
                std::transform(exclusionName.begin(), exclusionName.end(), exclusionName.begin(), ::tolower);

                if (itemName.find(exclusionName) != std::string::npos &&
                    exclusion.second.itemType == itemType && exclusion.second.category == category) {
                    return false;
                }
            }
        }

        bool found = false;
        if (Config::explosions.find(itemName + "|" + itemType) != Config::explosions.end() &&
            Config::explosions.at(itemName + "|" + itemType).category == category) {
            found = true;
        } else if (Config::explosions.find(itemName + "|" + itemType) == Config::explosions.end()) {
            for (const auto& explosion : Config::explosions) {
                if (explosion.first[0] == '*') {
                    if (itemName.find(explosion.first.substr(1, explosion.first.find_first_of("|") - 1)) != std::string::npos &&
                        explosion.second.itemType == itemType && explosion.second.category == category) {
                        found = true;
                        break;
                    }
                }
            }
        }

        if (!found) {
            return false;
        }

        if (itemName == "heart stone") {
            logger::info("break");
        }

        AddDestruction(destructible);

        if (!destructible->data) {
            logger::info("Failed to give destruction data to {}: {}", category, item->GetName());
            return false;
        }

        logger::info("{}: {} | {} | FormID: {:08X}", category, item->GetFile(0)->GetFilename(), item->GetName(),
                        item->GetFormID());
        Config::destructibles.insert({item->GetFormID(), categoryId});
        if (category == "isHeartstone" || category == "MaterialSilver") {
            Config::hitOnlyDestructibles.insert({item->GetFormID(), categoryId});
        }
        return true;
    }


    void AddDestruction(RE::BGSDestructibleObjectForm* destructible) {
        if (!destructible->data) {
            destructible->data = RE::malloc<RE::DestructibleObjectData>();
        }

        if (!destructible->data) {
            return;
        }

        std::memset(destructible->data, 0, sizeof(RE::DestructibleObjectData));

        using DestructionStage = RE::DestructibleObjectStage;
        static RE::DestructibleObjectStage stage1{
            .modelDamageStage = 1,
            .healthPercentage = 50 ,.flags = DestructionStage::DESTRUCTIBLE_OBJECT_STAGE_FLAGS::kCapDamage };
        static RE::DestructibleObjectStage stage2{
            .modelDamageStage = 2,
            .healthPercentage = 0,
            .flags = {DestructionStage::DESTRUCTIBLE_OBJECT_STAGE_FLAGS::kCapDamage /*DestructionStage::DESTRUCTIBLE_OBJECT_STAGE_FLAGS::kDestroyObject, DestructionStage::DESTRUCTIBLE_OBJECT_STAGE_FLAGS::kDisableObject*/}};
        static DestructionStage* stages[] = {&stage1, &stage2};

        destructible->data->numStages = 2;
        destructible->data->health = 2;
        destructible->data->stages = stages;
    }

    // potion: the potion whose effects will be applied
    // target: the actor that will drink the potion
    // cause: the actor that caused the potion to explode
    void ApplyPotion(RE::AlchemyItem* a_potion, RE::TESObjectREFR* a_target, RE::Actor* a_cause) {
        RE::Actor* targetActor = a_target->As<RE::Actor>();
        if (targetActor != NULL && a_cause != NULL) {
            a_cause->GetMagicCaster(RE::MagicSystem::CastingSource::kInstant)
                ->CastSpellImmediate(a_potion, false, targetActor, 1.0f, false, 0.0f, nullptr);
            if (a_cause->IsPlayerRef() && !targetActor->IsPlayerRef() &&
                (!targetActor->IsPlayerTeammate() || Config::followersGetAngry) && a_potion->hostileCount > 0) {
                a_cause->GetMagicCaster(RE::MagicSystem::CastingSource::kInstant)
                    ->CastSpellImmediate(Functions::BlameSpell, false, targetActor, 1.0f, false, 0.0f, nullptr);
            }
        }
    }
}
