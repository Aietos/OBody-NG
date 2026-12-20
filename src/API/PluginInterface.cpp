#include "API/PluginInterface.h"
#include "Body/Body.h"
#include "JSONParser/JSONParser.h"
#include "Preview/Preview.h"
#include "UI/UI.h"

#pragma push_macro("max")
#pragma push_macro("min")
#undef max
#undef min

namespace OBody::API {
    PluginInterface::PluginInterface(const char* owner, const ::OBody::API::PluginAPIVersion version, void* context)
        : version_(version), sender_(owner ? owner : "") {
        this->owner = owner;
        this->context = context;
    }

    PluginAPIVersion PluginInterface::PluginAPIVersion() { return version_; }

    const char* PluginInterface::SetOwner(const char* a_owner) { return this->owner = a_owner; }

    bool PluginInterface::ActorIsNaked(RE::Actor* a_actor) {
        return Body::OBody::GetInstance().IsNaked(a_actor, false, nullptr);
    }

    bool PluginInterface::ActorIsNaked(RE::Actor* a_actor, bool a_equippingArmor, const TESForm* a_equippedArmor) {
        return Body::OBody::GetInstance().IsNaked(a_actor, !a_equippingArmor, a_equippedArmor);
    }

    bool PluginInterface::ActorHasORefitApplied(RE::Actor* a_actor) {
        return Body::OBody::GetInstance().IsClotheActive(a_actor);
    };

    bool PluginInterface::ActorIsProcessed(RE::Actor* a_actor) {
        return Body::OBody::GetInstance().IsProcessed(a_actor);
    };

    bool PluginInterface::ActorIsBlacklisted(RE::Actor* a_actor) {
        return Body::OBody::GetInstance().IsBlacklisted(a_actor);
    };

    bool PluginInterface::IsORefitEnabled() { return Body::OBody::GetInstance().setRefit; }

    bool PluginInterface::RegisterEventListener(IActorChangeEventListener& eventListener) {
        return Body::OBody::GetInstance().AttachEventListener(eventListener);
    }

    bool PluginInterface::DeregisterEventListener(IActorChangeEventListener& eventListener) {
        return Body::OBody::GetInstance().DetachEventListener(eventListener);
    }

    bool PluginInterface::HasRegisteredEventListener(IActorChangeEventListener& eventListener) {
        return Body::OBody::GetInstance().IsEventListenerAttached(eventListener);
    }

    void PluginInterface::GetPresetCounts(PresetCounts& payload) {
        const auto config{Parser::JSONParser::GetInstance().GetConfig()};
        const auto& female{config->GetPresetLists(true)};
        const auto& male{config->GetPresetLists(false)};

        payload.female = static_cast<decltype(payload.female)>(female.allowed.size());
        payload.male = static_cast<decltype(payload.male)>(male.allowed.size());
        payload.femaleBlacklisted = static_cast<decltype(payload.femaleBlacklisted)>(female.blacklisted.size());
        payload.maleBlacklisted = static_cast<decltype(payload.maleBlacklisted)>(male.blacklisted.size());
    }

    size_t PluginInterface::GetPresetNames(PresetCategory category, std::string_view* buffer, size_t bufferLength,
                                           size_t offset, size_t limit) {
        // A reload between two calls can change the lists, the names stay valid: they belong to the presets
        const auto config{Parser::JSONParser::GetInstance().GetConfig()};
        const PresetManager::PresetPointers* presets;

        switch (category) {
            case PresetCategory::PresetCategoryFemale:
                presets = &config->GetPresetLists(true).allowed;
                break;
            case PresetCategory::PresetCategoryFemaleBlacklisted:
                presets = &config->GetPresetLists(true).blacklisted;
                break;
            case PresetCategory::PresetCategoryMale:
                presets = &config->GetPresetLists(false).allowed;
                break;
            case PresetCategory::PresetCategoryMaleBlacklisted:
                presets = &config->GetPresetLists(false).blacklisted;
                break;
            default:
                presets = nullptr;
        }

        if (presets == nullptr) {
            return 0;
        }

        size_t presetCount = presets->size();
        limit = std::min(bufferLength, limit);

        size_t index = 0;
        for (size_t presetIndex = offset; (presetIndex < presetCount) & (index < limit); ++presetIndex, ++index) {
            const auto* const preset = (*presets)[presetIndex];
            buffer[index] = {preset->name.data(), preset->name.size()};
        }

        return index;
    }

    void PluginInterface::EnsureActorIsProcessed(Actor* a_actor) {
        Body::OBody::GetInstance().GenerateActorBody(a_actor, this);
    }

    void PluginInterface::ApplyOBodyMorphsToActor(Actor* a_actor) {
        Body::OBody::GetInstance().ReapplyActorMorphs(a_actor, this);
    }

    void PluginInterface::RemoveOBodyMorphsFromActor(Actor* a_actor) {
        Body::OBody::GetInstance().ClearActorMorphs(a_actor, this);
    }

    void PluginInterface::ForcefullyChangeORefitForActor(Actor* a_actor, bool orefitShouldBeApplied) {
        Body::OBody::GetInstance().ForcefullyChangeORefit(a_actor, orefitShouldBeApplied, this);
    }

    void PluginInterface::GetPresetAssignedToActor(Actor* a_actor, PresetAssignmentInformation& payload) {
        bool isFemale = Body::OBody::GetInstance().IsFemale(a_actor);

        static_assert(PresetAssignmentInformation::Flags::IsFemale == 1);
        auto flags = static_cast<PresetAssignmentInformation::Flags>(isFemale);

        payload.flags = flags;

        uint32_t actorPresetIndex = ActorTracker::Registry::GetInstance().GetPresetIndexForActor(a_actor);

        if (actorPresetIndex != 0) {
            // Minus one because an index of zero assigned to the actor signifies the absence of a preset.
            auto preset = PresetManager::AssignedPresetIndex{actorPresetIndex - 1}.GetPreset(isFemale);

            if (preset != nullptr) {
                payload.presetName = {preset->name.data(), preset->name.size()};
                return;
            }
        }

        payload.presetName = ""sv;
    }

    bool PluginInterface::AssignPresetToActor(Actor* a_actor, AssignPresetPayload& payload) {
        const auto& obody{Body::OBody::GetInstance()};
        auto& registry{ActorTracker::Registry::GetInstance()};
        auto formID = a_actor->formID;

        if ((payload.presetName.size() == 0) | (payload.presetName.data() == nullptr)) {
            // Clear their preset assignment, if they have one.
            uint32_t previousPresetIndex = 0;
            registry.stateForActor.visit(formID, [&](auto& entry) {
                previousPresetIndex = entry.second.presetIndex;
                entry.second.presetIndex = 0;
                entry.second.presetPickedByHand = false;
            });

            // ForceImmediateApplicationOfMorphs isn't needed anymore, morphs are always applied right away
            if ((payload.flags & AssignPresetPayload::Flags::DoNotApplyMorphs) == 0) {
                obody.ClearActorMorphs(a_actor, this);
            }

            if (previousPresetIndex != 0) {
                obody.SendActorChangeEvent(
                    a_actor,
                    [&] {
                        using Event = ::OBody::API::IActorChangeEventListener;

                        Event::OnActorPresetChangedWithoutGeneration::Payload payload{
                            this,
                            // Note that the plugin-API mandates that this be a null-terminated string.
                            // Minus one because an index of zero assigned to the actor signifies the absence of a
                            // preset.
                            PresetManager::AssignedPresetIndex{previousPresetIndex - 1}.GetPresetNameView(
                                obody.IsFemale(a_actor))};

                        auto flags = Event::OnActorPresetChangedWithoutGeneration::Flags::PresetWasUnassigned;

                        return std::make_pair(flags, payload);
                    },
                    [](auto listener, auto actor, auto&& args) {
                        listener->OnActorPresetChangedWithoutGeneration(actor, args.first, args.second);
                    });
            }

            return true;
        }

        bool isFemale = obody.IsFemale(a_actor);

        const auto& presetData{PresetManager::PresetContainer::GetInstance().Data()};
        auto preset = GetPresetByNameForRandom(isFemale ? presetData.allFemalePresets : presetData.allMalePresets,
                                               payload.presetName);

        if (!preset) {
            return false;
        }

        // Like OBody::GenerateBodyByName, we set this morph to prevent a crash with SynthEBD/Synthesis.
        if (obody.synthesisInstalled) {
            obody.SetMorph(a_actor, "obody_synthebd", "OBody", 1.0F);
        }

        if ((payload.flags & AssignPresetPayload::Flags::DoNotApplyMorphs) == 0) {
            obody.GenerateBodyByPreset(a_actor, *preset, this);
        } else {
            // Assign the preset to the actor.
            auto assignedPresetIndex = preset->assignedIndex;
            // Plus one because an index of zero on the actor signifies the absence of a preset.
            uint32_t actorPresetIndex = assignedPresetIndex.value + 1;
            ActorTracker::ActorState fallbackActorState{};
            fallbackActorState.SetPreset(actorPresetIndex, isFemale);

            registry.stateForActor.emplace_or_visit(
                formID, fallbackActorState, [&](auto& entry) { entry.second.SetPreset(actorPresetIndex, isFemale); });

            obody.SendActorChangeEvent(
                a_actor,
                [&] {
                    using Event = ::OBody::API::IActorChangeEventListener;

                    Event::OnActorPresetChangedWithoutGeneration::Payload payload{
                        this,
                        // Note that the plugin-API mandates that this be a null-terminated string.
                        assignedPresetIndex.GetPresetNameView(isFemale)};

                    Event::OnActorPresetChangedWithoutGeneration::Flags flags{};

                    return std::make_pair(flags, payload);
                },
                [](auto listener, auto actor, auto&& args) {
                    listener->OnActorPresetChangedWithoutGeneration(actor, args.first, args.second);
                });
        }

        registry.SetPresetPickedByHand(a_actor, true);

        return true;
    }

    bool PluginInterface::OpenPresetMenu(RE::Actor* a_actor, const MenuState* a_state) {
        const bool usable{a_state && a_state->size >= sizeof(MenuState)};

        return UI::PresetList::OpenFor(a_actor, usable ? a_state : nullptr);
    }

    RE::Actor* PluginInterface::GetPreviewCopyTarget(RE::Actor* a_actor) {
        return Preview::Session::GetInstance().GetCopyTarget(a_actor);
    }

    size_t PluginInterface::GetAllPresetNames(const bool a_female, std::string_view* a_buffer,
                                              const size_t a_bufferLength, const size_t a_offset, size_t a_limit) {
        const auto config{Parser::JSONParser::GetInstance().GetConfig()};
        const auto& presets{config->GetPresetLists(a_female).menuOrder};

        if (!a_buffer) return presets.size();

        a_limit = std::min(a_bufferLength, a_limit);
        size_t placed{0};

        for (size_t index{a_offset}; index < presets.size() && placed < a_limit; ++index) {
            a_buffer[placed++] = {presets[index]->name.data(), presets[index]->name.size()};
        }

        return placed;
    }

    void PluginInterface::SetPresetMenuHotkeySuppressed(const bool a_suppressed) {
        UI::PresetList::SetHotkeySuppressed(sender_, a_suppressed);
    }
}  // namespace OBody::API

#pragma pop_macro("max")
#pragma pop_macro("min")
