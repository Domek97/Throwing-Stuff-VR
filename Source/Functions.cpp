#include "Functions.h"

#include "Config.h"

#include <array>
#include <deque>
#include <unordered_map>
#include <unordered_set>

namespace Functions {
    RE::BGSListForm* explosionFormList = nullptr;
    RE::BGSListForm* chainableExplosionsFormList = nullptr;
    RE::TESObjectMISC* marker = nullptr;
    RE::TESObjectMISC* GoldCoin = nullptr;
    RE::TESObjectACTI* OilPool = nullptr;
    RE::SpellItem* BlameSpell = nullptr;
    RE::SpellItem* SilverSpell = nullptr;
    RE::SpellItem* HeartSpell = nullptr;
    RE::BGSExplosion* ImpulseSm = nullptr;
    RE::BGSExplosion* ImpulseTiny = nullptr;

    namespace {
        constexpr std::size_t kMaximumPendingHits = 512;
        constexpr std::uint64_t kMaximumPendingHitAge = 4096;

        std::uint64_t eventSequence = 0;
        std::unordered_map<RE::FormID, std::uint64_t> preventedHits;
        std::deque<std::pair<RE::FormID, std::uint64_t>> preventedHitOrder;
        std::unordered_set<RE::FormID> forcedExplosionTargets;
        std::unordered_set<RE::FormID> heartstoneTargets;
        RE::FormID chainExplosionCauseID = 0;

        void InsertBounded(std::unordered_set<RE::FormID>& targets, RE::FormID targetID) {
            if (!targetID) {
                return;
            }
            if (targets.size() >= kMaximumPendingHits && !targets.contains(targetID)) {
                targets.erase(targets.begin());
            }
            targets.insert(targetID);
        }

        void PrunePreventedHits() {
            while (!preventedHitOrder.empty()) {
                const auto [formID, sequence] = preventedHitOrder.front();
                const auto current = preventedHits.find(formID);
                const bool staleEntry =
                    current == preventedHits.end() || current->second != sequence;
                const bool tooOld = eventSequence - sequence > kMaximumPendingHitAge;
                const bool tooMany = preventedHits.size() > kMaximumPendingHits;
                if (!staleEntry && !tooOld && !tooMany) {
                    break;
                }

                if (!staleEntry) {
                    preventedHits.erase(current);
                }
                preventedHitOrder.pop_front();
            }
        }
    }

    bool HasKeyword(const RE::TESForm* form, std::string_view editorID) {
        if (!form) {
            return false;
        }

        const auto* keywordForm = form->As<RE::BGSKeywordForm>();
        if (!keywordForm) {
            return false;
        }

        for (const auto* keyword : keywordForm->GetKeywords()) {
            if (keyword && keyword->GetFormEditorID() == editorID) {
                return true;
            }
        }
        return false;
    }

    bool allowChainExplosion(RE::FormID sourceFormID) {
        if (!Config::chainExplosions || !chainableExplosionsFormList) {
            return false;
        }
        if (Config::potionChainExplosions) {
            return true;
        }

        constexpr std::array<std::size_t, 4> potionIndices{ 0, 1, 8, 9 };
        for (const auto index : potionIndices) {
            if (index >= chainableExplosionsFormList->forms.size()) {
                return false;
            }
            const auto* form = chainableExplosionsFormList->forms[index];
            if (!form) {
                return false;
            }
            if (sourceFormID == form->GetFormID()) {
                return false;
            }
        }
        return true;
    }

    bool isExplosion(RE::FormID formID) {
        if (!formID || !chainableExplosionsFormList) {
            return false;
        }

        for (const auto* form : chainableExplosionsFormList->forms) {
            if (form && form->GetFormID() == formID) {
                return true;
            }
        }
        return false;
    }

    bool isCoinPurse(const RE::TESForm* form) {
        return HasKeyword(form, "PurseLarge") || HasKeyword(form, "PurseMedium") ||
               HasKeyword(form, "PurseSmall") || HasKeyword(form, "onmoPurse");
    }

    bool hasDestruction(const RE::TESObjectREFRPtr& target) {
        if (!target) {
            return false;
        }

        const auto* base = target->GetBaseObject();
        if (!base) {
            return false;
        }

        switch (base->GetFormType()) {
        case RE::FormType::AlchemyItem: {
            const auto* item = base->As<RE::AlchemyItem>();
            return item && item->BGSDestructibleObjectForm::data;
        }
        case RE::FormType::Misc: {
            const auto* item = base->As<RE::TESObjectMISC>();
            return item && item->BGSDestructibleObjectForm::data;
        }
        case RE::FormType::Ingredient: {
            const auto* item = base->As<RE::IngredientItem>();
            return item && item->BGSDestructibleObjectForm::data;
        }
        case RE::FormType::Flora: {
            const auto* item = base->As<RE::TESFlora>();
            return item && item->BGSDestructibleObjectForm::data;
        }
        case RE::FormType::SoulGem: {
            const auto* item = base->As<RE::TESSoulGem>();
            return item && item->BGSDestructibleObjectForm::data;
        }
        default:
            return false;
        }
    }

    void DispelInvisibility(RE::Actor* actor, bool force) {
        if (!actor) {
            return;
        }
        actor->DispelEffectsWithArchetype(
            RE::EffectArchetypes::ArchetypeID::kInvisibility, force);
    }

    bool explosionAllowed(
        RE::FormID source,
        const RE::TESObjectREFRPtr& target,
        const RE::TESObjectREFRPtr& cause) {
        if (!target || !target->GetBaseObject()) {
            return false;
        }

        const bool sourceIsExplosion = isExplosion(source);
        if (Config::preventingHits && !sourceIsExplosion) {
            return false;
        }

        const bool soulGem = HasKeyword(target->GetBaseObject(), "VendorItemSoulGem");
        if (!(sourceIsExplosion && allowChainExplosion(source)) && !soulGem) {
            return false;
        }

        if (!Config::onlyPlayerHits) {
            return true;
        }

        // Chain-explosion hit events can omit cause. Other null-cause inputs,
        // including zero-source environment hits, are not treated as player hits.
        return (cause && cause->IsPlayerRef()) || (!cause && sourceIsExplosion);
    }

    void TrackPreventedHit(RE::FormID targetID) {
        if (!targetID) {
            return;
        }
        const auto sequence = ++eventSequence;
        preventedHits[targetID] = sequence;
        preventedHitOrder.emplace_back(targetID, sequence);
        PrunePreventedHits();
    }

    bool ConsumePreventedHit(RE::FormID targetID) {
        ++eventSequence;
        const bool found = preventedHits.erase(targetID) > 0;
        PrunePreventedHits();
        return found;
    }

    void ForgetPreventedHit(RE::FormID targetID) {
        ++eventSequence;
        preventedHits.erase(targetID);
        PrunePreventedHits();
    }

    void MarkForcedExplosion(RE::FormID targetID) {
        InsertBounded(forcedExplosionTargets, targetID);
    }

    bool ConsumeForcedExplosion(RE::FormID targetID) {
        return forcedExplosionTargets.erase(targetID) > 0;
    }

    void MarkHeartstoneHit(RE::FormID targetID) {
        InsertBounded(heartstoneTargets, targetID);
    }

    bool ConsumeHeartstoneHit(RE::FormID targetID) {
        return heartstoneTargets.erase(targetID) > 0;
    }

    void SetChainExplosionCause(RE::Actor* actor) {
        chainExplosionCauseID = actor ? actor->GetFormID() : 0;
    }

    RE::Actor* ResolveChainExplosionCause() {
        return chainExplosionCauseID
                   ? RE::TESForm::LookupByID<RE::Actor>(chainExplosionCauseID)
                   : nullptr;
    }

    void ClearEventState() {
        eventSequence = 0;
        preventedHits.clear();
        preventedHitOrder.clear();
        forcedExplosionTargets.clear();
        heartstoneTargets.clear();
        chainExplosionCauseID = 0;
    }
}
