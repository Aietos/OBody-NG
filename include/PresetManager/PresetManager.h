#pragma once

#include <boost/unordered/unordered_flat_map.hpp>
#include <boost/unordered/unordered_flat_set.hpp>

namespace PresetManager {
    enum class BodyType { CBBE, UNP, UBE, Necoco };
#pragma push_macro("max")
#pragma push_macro("min")
#undef max
#undef min
    struct Slider {
        Slider() = default;
        Slider(const char* a_name, const float a_val) : name(a_name), min(a_val), max(a_val) {}
        Slider(const char* a_name, float const a_min, const float a_max) : name(a_name), min(a_min), max(a_max) {}
        ~Slider() = default;

        Slider(const Slider& a_other) = default;
        Slider(Slider&& a_other) = default;

        Slider& operator=(const Slider& a_other) = default;
        Slider& operator=(Slider&& a_other) = default;

        std::string name;
        float min = 0.f;
        float max = 0.f;
    };
#pragma pop_macro("max")
#pragma pop_macro("min")

    using SliderSet = boost::unordered_flat_map<std::string, Slider>;

    struct Preset;

    // We can refer to presets by their index rather than their name.
    // We do this to reduce the memory usage for keeping track of which preset is assigned to each actor--
    // the memory footprint isn't a concern while the game is running, instead it's a concern for the
    // game's save files: the bigger the state for tracking preset assignment is, the bigger save files are,
    // and thus the longer it takes to save and load a game--not good for the players.
    //
    // As a bonus: integers are much easier to handle atomically than strings,
    // making thread-safety much more easily (and performantly) achievable.
    //
    // There is, as always, a downside however, to be able to refer to presets by index
    // we need to assign an index to each preset, and we need to keep that index consistent
    // between game saves and loads, even if the player installs or removes presets mid-game.
    // The way we do this is relatively simple: the first time we encounter a preset, we assign it an index.
    // When we save the game, we store to our SKSE cosave the preset index assignments,
    // and when we load the game we read them back from our SKSE cosave.
    //
    // The indexes we assign to preset names simply increment by one with each new preset name.
    // Each index is a 20-bit value, so we simply don't worry about running out of indexes.
    //
    // Note that because we keep preset indexes stable even if a player removes a preset, the preset indexes
    // are thus sparse when it comes to accessing a contiguous sequence of usable presets.
    //
    // We keep the preset indexes stable for removed presets to gracefully handle the event of a player
    // accidentally removing a preset and not realising until after they've played for a bit and saved a few times.
    // It would make for a poor UX if we clobbered their preset assignment in that scenario.
    struct AssignedPresetIndex {
        // This permits a player to have 1,048,576 BodySlide presets, per sex, active at a time.
        // That should be enough, surely?
        static constexpr uint32_t BitWidth = 20;

        uint32_t value = 0;

        [[nodiscard]] Preset* GetPreset(bool actorIsFemale) const;
        [[nodiscard]] std::string_view GetPresetNameView(bool actorIsFemale) const;
    };

    using SparsePresetIndex = uint32_t;

    struct Preset {
        Preset() = default;
        explicit Preset(const char* a_name) : name(a_name) {}
        Preset(const char* a_name, const char* a_body, SliderSet&& a_sliders)
            : name(a_name), body(a_body), sliders(std::move(a_sliders)) {}
        ~Preset() = default;

        std::string name;
        std::string body;
        SliderSet sliders;
        AssignedPresetIndex assignedIndex;
        // Made for the UBE body, which only the UBE races have. These are in both the female and male lists,
        // because the same UBE presets shape both sexes
        bool ube{false};
        BodyType bodyType{BodyType::CBBE};
        // The same preset read for the other body of its family, UNP or CBBE, or Necoco for a UBE preset
        std::optional<std::pair<BodyType, SliderSet>> alternate;

        [[nodiscard]] const SliderSet& GetSliders(const std::optional<BodyType> a_body) const {
            return a_body && alternate && alternate->first == *a_body ? alternate->second : sliders;
        }
    };

    using PresetSet = std::vector<Preset>;
    using SparsePresetMapping = std::vector<SparsePresetIndex>;
    // Presets of a PresetData, which don't change once they are read
    using PresetPointers = std::vector<const Preset*>;

    // The presets of one sex, split by the config (see Parser::Config::SplitPresets)
    struct PresetLists {
        // Given out at random
        PresetPointers allowed;
        // In blacklistedPresetsFromRandomDistribution, and every "-Refit" preset
        PresetPointers blacklisted;
        // Every preset but the "-Refit" ones, blacklisted or not, in the order the preset menu lists them
        PresetPointers menuOrder;
    };

    // Every preset read from the BodySlide files, UBE ones in both lists
    struct PresetData {
        PresetSet allFemalePresets;
        PresetSet allMalePresets;

        // Every slider that a "-Refit" preset has, to find the ones that a previous refit left on an actor
        boost::unordered_flat_set<std::string> refitSliderNames;

        /* These map a sparse preset index to the dense storage of the presets proper.
           A value of -1 is used to signify the absence of a preset.
           If you're thinking that a hashtable may be more appropriate for this than an array,
           consider that we expect this be very dense, so dense that using a hashtable would
           likely use more memory in exchange for more expensive lookups. */
        SparsePresetMapping allFemalePresetsByIndex;
        SparsePresetMapping allMalePresetsByIndex;

        // Preset files that failed to parse
        std::vector<std::string> unreadFiles;
    };

    class PresetContainer {
    public:
        PresetContainer(PresetContainer&&) = delete;
        PresetContainer(const PresetContainer&) = delete;

        PresetContainer& operator=(PresetContainer&&) = delete;
        PresetContainer& operator=(const PresetContainer&) = delete;

        std::vector<std::string> defaultSliders;

        /* These maps are intended for preset index assignment,
           not general lookups, which are generally case-insensitive. */
        boost::unordered_flat_map<std::string, AssignedPresetIndex> femalePresetIndexByName;
        boost::unordered_flat_map<std::string, AssignedPresetIndex> malePresetIndexByName;
        AssignedPresetIndex nextFemalePresetIndex;
        AssignedPresetIndex nextMalePresetIndex;

        [[nodiscard]] PresetData& Data() const { return *data_.load(); }

        void Replace(std::unique_ptr<PresetData> a_data);

        void AssignPresetIndexes(PresetData& a_data);
        void AssignPresetIndexes() { AssignPresetIndexes(Data()); }

        // Whether there are presets that can be given out to actors of this sex and body, in the config in use
        [[nodiscard]] bool HasPresetsFor(bool a_female, bool a_ube) const;

        static PresetContainer& GetInstance();

    private:
        static PresetContainer instance;

        PresetContainer();

        std::atomic<PresetData*> data_{nullptr};
        std::vector<std::unique_ptr<PresetData>> allData_;
    };

    bool IsTNGPreset(const pugi::xml_node& a_node);

    bool IsFemalePreset(const Preset& a_preset);
    bool IsFemaleSet(std::string_view a_set);
    bool IsClothedSet(std::string_view a_set);
    bool IsClothedSet(std::wstring_view a_set);

    // Whether a preset is made for UBE, from its sliders, or its groups when it has no sliders
    bool IsUBEPreset(const pugi::xml_node& a_node);

    // Falls back to a random preset that fits a_ube when there's no preset with that name
    std::optional<Preset> GetPresetByName(const PresetSet& a_presetSet, std::string_view a_name, bool female,
                                          bool a_ube);
    // A random preset whose body is UBE or not, as a_ube says. Empty if there's none
    std::optional<Preset> GetRandomPreset(const PresetPointers& a_presets, bool a_ube);
    // A random preset among a_presetNames, skipping the ones that don't exist or whose body doesn't fit a_ube
    std::optional<Preset> GetRandomPresetByName(const PresetSet& a_presetSet,
                                                std::vector<std::string_view> a_presetNames, bool female, bool a_ube);

    std::optional<Preset> GetPresetByNameForRandom(const PresetSet& a_presetSet, std::string_view a_name);

    // "-Refit" naming convention: "<Base Preset Name>-Refit<anything>", e.g. "Warrior Preset-Refit Heavy Armors"
    bool IsRefitPreset(std::string_view a_name);

    std::string_view GetRefitBaseName(std::string_view a_refitName);

    // The base name of the additive refit presets, the text before "-Refit": "Female" / "Male",
    // or "UBE Female" / "UBE Male" for UBE bodies, whose sliders are different
    std::string_view SexRefitBaseName(bool a_female, bool a_ube);

    // The refit preset with this name, if it's made for the body it refits (UBE or not)
    const Preset* FindRefitPreset(const PresetSet& a_presets, std::string_view a_name, bool a_ube);

    // Builds the differential (refit - base) used while an actor is wearing clothes
    // Sliders that only the base preset has are assumed as 0
    SliderSet MakeRefitDifferential(const SliderSet& a_base, const SliderSet& a_refit);

    using PresetBodyTypes = boost::unordered_flat_map<std::string, BodyType>;

    [[nodiscard]] std::unique_ptr<PresetData> GeneratePresets();

    std::optional<Preset> GeneratePreset(const pugi::xml_node& a_node, const PresetBodyTypes& a_baseBodies,
                                         std::optional<BodyType> a_femaleBody);

    SliderSet SliderSetFromNode(const pugi::xml_node& a_node, BodyType a_body);
    void AddSliderToSet(SliderSet& a_sliderSet, Slider&& a_slider, bool a_inverted = false);

    BodyType GetBodyType(std::string_view a_body);

    // The body a BodySlide .tri file was built for, by its morph names
    std::optional<BodyType> GetTriBodyType(const std::string& a_path);

    std::string_view GetBodyName(BodyType a_body);

    // Female presets take the installed female body when it's known, the others are guessed from their set
    BodyType GetPresetBodyType(const pugi::xml_node& a_node, std::optional<BodyType> a_femaleBody);
}  // namespace PresetManager
