#pragma once

#include "ActorTracker/ActorTracker.h"
#include "API/PluginInterface.h"
#include "PresetManager/PresetManager.h"
#include "SKEE.h"

namespace Body {
    inline SKSE::RegistrationSet<RE::Actor*, std::string> OnActorGenerated("OnActorGenerated"sv);
    inline SKSE::RegistrationSet<RE::Actor*> OnActorNaked("OnActorNaked"sv);
    inline SKSE::RegistrationSet<RE::Actor*> OnActorRemovingClothes("OnActorRemovingClothes"sv);

    // VR uses a UI task, since RaceMenu VR's parallel morphing deadlocks when morphs are applied in an SKSE task
    void QueueMorphTask(std::function<void()> a_task);

    class OBody {
    public:
        OBody(OBody&&) = delete;
        OBody(const OBody&) = delete;

        OBody& operator=(OBody&&) = delete;
        OBody& operator=(const OBody&) = delete;

        static OBody& GetInstance();

        bool SetMorphInterface(SKEE::IBodyMorphInterface* a_morphInterface);
        static void ScanBodyMeshes();
        void CacheSkinMorphFiles() const;

        void SetMorph(RE::Actor* a_actor, const char* a_morphName, const char* a_key, float a_value) const;
        float GetMorph(RE::Actor* a_actor, const char* a_morphName) const;
        void NotifyMorphApplied(RE::Actor* actor) const;
        void ApplyMorphs(RE::Actor* a_actor, bool applyProcessedMorph = true) const;

        void ProcessActorEquipEvent(RE::Actor* a_actor, bool a_removingArmor, const RE::TESForm* a_equippedArmor) const;
        void ProcessActorLoaded3D(RE::FormID a_formID) const;

        // a_beforeLoad3D: the actor's 3D is about to be built, so Racemenu morphs it as it's built
        void GenerateActorBody(RE::Actor* a_actor, ::OBody::API::IPluginInterface* responsibleInterface,
                               bool a_beforeLoad3D = false) const;
        bool GenerateBodyByName(RE::Actor* a_actor, const std::string& a_name,
                                ::OBody::API::IPluginInterface* responsibleInterface,
                                bool a_beforeLoad3D = false) const;
        void GenerateBodyByPreset(RE::Actor* a_actor, PresetManager::Preset& a_preset,
                                  ::OBody::API::IPluginInterface* responsibleInterface,
                                  bool a_beforeLoad3D = false) const;

        void ApplySlider(RE::Actor* a_actor, const PresetManager::Slider& a_slider, const char* a_key,
                         float a_weight) const;
        void ApplySliderSet(RE::Actor* a_actor, const PresetManager::SliderSet& a_sliders, const char* a_key) const;
        // a_actorPreset: the preset the refit is picked for, the one assigned to the actor when it's null
        bool ApplyClothePreset(RE::Actor* a_actor, bool a_onlyIfChanged = false, bool a_removingArmor = false,
                               const RE::TESForm* a_changedArmor = nullptr,
                               const PresetManager::Preset* a_actorPreset = nullptr) const;

        // Shows a_preset on the actor without assigning it
        // Nothing is tracked, saved or sent to listeners, so the preview in the preset menu can show presets
        // and put the actor's own morphs back afterwards.
        // a_extraSliders are applied on top, a_clothed adds the refit the actor would get for a_preset
        void PreviewPreset(RE::Actor* a_actor, PresetManager::Preset& a_preset,
                           PresetManager::SliderSet& a_extraSliders, bool a_clothed) const;
        void RemoveClothePreset(RE::Actor* a_actor) const;

        // Brings the actor's ORefit in line with what they wear, see UpdateClothePreset in Body.cpp
        void UpdateClothePreset(RE::Actor* a_actor, bool a_removingArmor, const RE::TESForm* a_changedArmor) const;

        // Sets the ORefit morphs for what the actor wears, returns whether they changed
        bool RefreshClothePreset(RE::Actor* a_actor, bool a_removingArmor, const RE::TESForm* a_changedArmor) const;

        // Sets the actor's preset again for their weight if it changed. a_checkApplied only for changes made in menus
        bool UpdateForWeight(RE::Actor* a_actor, std::string_view a_reason, bool a_checkApplied) const;
        void ClearActorMorphs(RE::Actor* a_actor, ::OBody::API::IPluginInterface* responsibleInterface) const;
        void ReapplyActorMorphs(RE::Actor* a_actor, ::OBody::API::IPluginInterface* responsibleInterface) const;

        // Takes the actor's preset away and lets the distribution give them one again
        void RerollActorBody(RE::Actor* a_actor, ::OBody::API::IPluginInterface* responsibleInterface) const;

        // Re-rolls the presets of all actors except the ones picked by hand: a_loaded right away, the others the next
        // time OBody generates their body, when they load. a_notLoaded are the actors in memory that aren't loaded,
        // for the ones OBody processed without keeping an entry for them. Returns how many of a_loaded were re-rolled
        std::size_t RerollAllBodies(const std::vector<RE::Actor*>& a_loaded,
                                    const std::vector<RE::Actor*>& a_notLoaded) const;

        // Clears the actor's preset assignment, and tells the plugins listening if they had one
        void UnassignPreset(RE::Actor* a_actor, ::OBody::API::IPluginInterface* responsibleInterface) const;

        void ForcefullyChangeORefit(RE::Actor* a_actor, bool applied,
                                    ::OBody::API::IPluginInterface* responsibleInterface) const;

        static float GetWeight(RE::Actor* a_actor);

        bool IsClotheActive(RE::Actor* a_actor) const;
        bool IsClotheSetApplied(RE::Actor* a_actor, const PresetManager::SliderSet& a_sliders) const;
        static bool IsNaked(RE::Actor* a_actor, bool a_removingArmor, const RE::TESForm* a_equippedArmor);
        static bool IsRemovingClothes(RE::Actor* a_actor, bool a_removingArmor, const RE::TESForm* a_equippedArmor);
        static bool IsFemale(RE::Actor* a_actor);
        static std::optional<PresetManager::BodyType> GetBodyType(RE::Actor* a_actor);
        static bool IsUBE(RE::Actor* a_actor);
        bool IsProcessed(RE::Actor* a_actor) const;
        bool IsBlacklisted(RE::Actor* a_actor) const;

        static PresetManager::SliderSet GenerateRandomNippleSliders();
        static PresetManager::SliderSet GenerateRandomGenitalSliders();
        PresetManager::SliderSet GenerateClotheSliders(RE::Actor* a_actor) const;

        PresetManager::Slider DeriveSlider(RE::Actor* a_actor, const char* a_morph, float a_target) const;

        bool BecomingReadyForPluginAPIUsage();
        void ReadyForPluginAPIUsage();
        bool BecomingUnreadyForPluginAPIUsage();
        void NoLongerReadyForPluginAPIUsage();

        bool AttachEventListener(::OBody::API::IOBodyReadinessEventListener& eventListener);
        bool DetachEventListener(::OBody::API::IOBodyReadinessEventListener& eventListener);

        bool AttachEventListener(::OBody::API::IActorChangeEventListener& eventListener);
        bool DetachEventListener(::OBody::API::IActorChangeEventListener& eventListener);
        bool IsEventListenerAttached(::OBody::API::IActorChangeEventListener& eventListener);

        void AssignPresetToActor(RE::Actor* a_actor, const std::string& a_presetName, bool a_doNotApplyMorphs) const;

        template <typename PrepareArguments, typename EventMethod>
        __forceinline void SendActorChangeEvent(RE::Actor* a_actor, PrepareArguments&& prepareArguments,
                                                EventMethod&& eventMethod) const {
            std::lock_guard<std::recursive_mutex> lock(actorChangeListenerLock);

            if (actorChangeEventListeners.empty()) {
                return;
            }

            auto& registry{ActorTracker::Registry::GetInstance()};
            auto formID = a_actor->formID;

            ActorTracker::ActorState fallbackActorState{};
            fallbackActorState.actorChangeEventsAreBeingSent = true;

            bool isRecursiveActorEvent = false;

            registry.stateForActor.emplace_or_visit(formID, fallbackActorState, [&](auto& entry) {
                isRecursiveActorEvent = entry.second.actorChangeEventsAreBeingSent;
                entry.second.actorChangeEventsAreBeingSent = true;
            });

            if (isRecursiveActorEvent) {
                return;
            }

            auto arguments = prepareArguments();

            for (auto eventListener : actorChangeEventListeners) {
                eventMethod(eventListener, a_actor, arguments);
            }

            registry.stateForActor.visit(formID,
                                         [&](auto& entry) { entry.second.actorChangeEventsAreBeingSent = false; });
        }

        bool readyForPluginAPIUsage = false;

        bool synthesisInstalled = false;

        bool setRefit = true;
        bool setNippleSlidersRefitEnabled = true;
        bool setNippleRand = true;
        bool setGenitalRand = true;
        bool setLegacyStorageUtilUsageEnabled = false;

        std::string distributionKey;
        // Whether distributionKey is the one of the save being played. It's set when the cosave is read, or, for saves
        // from before the cosave kept it, when Papyrus sets it after the save loaded
        bool distributionKeyIsSet = false;

        SKEE::IBodyMorphInterface* morphInterface{};

        mutable std::recursive_mutex actorChangeListenerLock;
        std::vector<::OBody::API::IActorChangeEventListener*> actorChangeEventListeners;

        mutable std::recursive_mutex readinessListenerLock;
        std::vector<::OBody::API::IOBodyReadinessEventListener*> readinessEventListeners;

        // This `IPluginInterface` instance is a special one used to signal to plugin-API event-listeners
        // that a change was effected by OBody's Papyrus functions (the OBodyNative script).
        mutable ::OBody::API::PluginInterface specialPapyrusPluginInterface{"_Papyrus",
                                                                            ::OBody::API::PluginAPIVersion::Latest};

    private:
        static OBody instance_;

        OBody() = default;
        ~OBody() = default;
    };
}  // namespace Body
