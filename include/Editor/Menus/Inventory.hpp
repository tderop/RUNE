#pragma once

#include <Aether/Aether.hpp>
#include <optional>
#include <string>
#include <map>
#include <unordered_map>

#include <Utils/Cache.hpp>
#include <Utils/Logger.hpp>
#include <Json/Json.hpp>

#include <Editor/MenuBuilder.hpp>
#include <Editor/EditorMenu.hpp>

namespace Rune{
    namespace Inventory{
        // Forward declarations
        class Pouch;

        // Static members
        inline Pouch* CurrentPouch=nullptr;

        // UI Configurations
        inline constexpr int kXStartOffset = 140;
        inline constexpr int kYStartOffset = 42;

        inline constexpr int kTileSize = 120;
        inline constexpr int kTilePadding = 12;

        inline constexpr int kTilesPerRow = 5;
        inline constexpr int kTilesPerPage = 20;

        inline constexpr int kDotWidth = 8;
        inline constexpr int kDotPadding = 12;

        inline constexpr int kGridWidth  = (kTileSize+kTilePadding)*kTilesPerRow;
        inline constexpr int kGridHeight = (kTileSize+kTilePadding)*(kTilesPerPage/kTilesPerRow);
        
        inline constexpr float kThumbScale = 0.95;

        inline const Aether::Colour kDisabledEllipse{255, 255, 255, 75};
        inline const Aether::Colour kEnabledEllipse{255, 255, 255, 255};

        inline Cache* IconPathCache = new Cache(420);
        inline Cache* ActorToCategoryCache = new Cache(420);
        inline Cache* IconTextureCache = new Cache(1559);

        // Determines which inventory tab an item belongs to
        enum class Category{
            Weapons,
            Bows,
            Arrows,
            Shields,
            Armor,
            Materials,
            Food,
            KeyItems,
            Unknown
        };

        inline std::unordered_map<Category, std::vector<std::string>> CategoryActors;
        inline std::mutex CategoryActorsMutex;

        extern const std::map<Category, std::string> kCategoryDevNotes;
        
        inline const uint32_t kEnhancedMask = 0x80000000;
        enum class Modifier : uint32_t{
            AttackUp=0x1,
            DurabilityUp=0x2,
            CriticalHit=0x4,
            LongThrow=0x8,
            MultiShot=0x10,
            Zoom=0x20,
            QuickShot=0x40,
            SurfMaster=0x80,
            GuardUp=0x100,

            // Half of these gold variants I'm psure don't even exist but we'll see
            AttackUpPlus=AttackUp|kEnhancedMask,
            DurabilityUpPlus=DurabilityUp|kEnhancedMask,
            CriticalHitPlus=CriticalHit|kEnhancedMask,
            LongThrowPlus=LongThrow|kEnhancedMask,
            MultiShotPlus=MultiShot|kEnhancedMask,
            ZoomPlus=Zoom|kEnhancedMask,
            QuickShotPlus=QuickShot|kEnhancedMask,
            SurfMasterPlus=SurfMaster|kEnhancedMask,
            GuardUpPlus=GuardUp|kEnhancedMask,

            None=0,
            Unknown=0xFFFFFFFF
        };

        /** @brief A vector of all the modifiers that need a value editor */
        inline const std::vector<Modifier> kValueModifiers = {
            Modifier::AttackUp, Modifier::DurabilityUp, 
            Modifier::MultiShot, Modifier::GuardUp,
            Modifier::QuickShot
        };

        /** @brief Determine whether a modifier needs a value editor */
        inline bool ModifierNeedsValueEditor(Modifier m){
            if (m == Modifier::None){ return false; }
            uint32_t mStripped = static_cast<uint32_t>(m) & ~kEnhancedMask;

            for (const auto& mCheck : kValueModifiers){
                if (mCheck == m || static_cast<uint32_t>(mCheck) == mStripped){
                    return true;
                }
            }

            return false;
        }


        struct ModifierInfo {
            Modifier modifier;
            const char* name;
        };

        inline constexpr ModifierInfo modifierNames[] = {
            {Modifier::AttackUp, "Attack Up"},
            {Modifier::DurabilityUp, "Durability Up"},
            {Modifier::CriticalHit, "Critical Hit"},
            {Modifier::LongThrow, "Long Throw"},
            {Modifier::MultiShot, "Multi Shot"},
            {Modifier::Zoom, "Zoom"},
            {Modifier::QuickShot, "Quick Shot"},
            {Modifier::SurfMaster, "Shield Surf Up"},
            {Modifier::GuardUp, "Guard Up"},
            {Modifier::None, "None"},
            {Modifier::Unknown, "Unknown"}
        };

        /**
         * @brief Get a modifier's name from its modifier Enum
         * @param Modifier the modifier Enum to evaluate
         * @return name string
         */
        inline std::string ModifierName(Modifier modifier, Category category=Category::Unknown){
            // Strip of the enhanced mask to get raw modifier
            uint32_t rawModifier = static_cast<uint32_t>(modifier) & ~kEnhancedMask;

            for (const auto& info : modifierNames){
                if (static_cast<uint32_t>(info.modifier) == rawModifier){
                    // Add 'Plus' to the name if it contains the enhanced mask
                    std::string fullName = std::string(info.name) 
                    + ((static_cast<uint32_t>(modifier) & kEnhancedMask) ? "+" : "");

                    // from a misunderstanding, thinking that attack up would mean guard up for shields
                    // if (category == Category::Shields){
                    //     const std::string atkStr = "Attack";
                    //     size_t atkPos = fullName.find(atkStr);

                    //     if (atkPos != std::string::npos){
                    //         fullName.replace(atkPos, atkStr.length(), "Guard");
                    //     }
                    // }

                    return fullName; 
                }
            }

            Logger::Importantf("Unknown flag ID: %08X", (uint32_t)modifier);
            return "unknown";
        }

        extern const std::map<Modifier, std::string> kModifierSuffixes;
        extern const std::map<Modifier, float> kModifierFactors;
        extern const std::map<Modifier, int> kModifierSteps;

        // All of the items in Link's pouch are merged into one massive array of max length 420. This is going to be a little annoying.
        inline const std::string kInventoryKey       = "PorchItem";
        inline const std::string kInventoryValueKey  = "PorchItem_Value1";
        inline const std::string kInventoryEquipFlag = "PorchItem_EquipFlag";

        // The value by which durability is multiplied by when it is saved
        inline const int kDurabilityMultiplier = 100;
        inline const int kMaxInventoryQuantity = 999;
        inline const int kMaxDyeColour = 15;
        inline const int kInventoryMaxCount = 420;

        inline const int kMaxArrowSlots = 6;
        inline const std::string kArrowPrefix = "Arrow";

        // For elixirs
        inline const std::string kElixirPrefix = "Item_Cook_C_17"; // other effects are like Item_Cook_C_17_DefenseUp for example
        // Look into CookEffect0 (vector2f array)

        extern const std::map<std::string, Category> kMenuNameToCategory;

        extern const std::map<Category, std::string> kFlagSpKeys;
        extern const std::map<Category, std::string> kSlotKeys;
        extern const std::map<Category, std::string> kValueSpKeys;
        extern const std::map<Category, size_t> kMaxSlots;

        extern const std::map<Category, std::vector<std::string>> kInventoryPrefixes;
        extern const std::map<Category, std::vector<std::string>> kInventoryIgnores;

        extern const std::map<Category, std::string> kLabelValueKeys;
        extern const std::map<Category, std::vector<Modifier>> kCategoryModifiers;

        inline const std::vector<Category> kQuantityMenus = {Category::Materials, Category::Food, Category::KeyItems, Category::Arrows};
        inline const std::vector<Category> kCategoryOrder = {
            Category::Weapons, Category::Bows, Category::Arrows, 
            Category::Shields, Category::Armor, Category::Materials, 
            Category::Food, Category::KeyItems, Category::Unknown
        };

        inline constexpr int kMaxMaterialQuantity = 999;
        inline constexpr int kMaxWeaponDurability = __INT32_MAX__;
        
        enum class TileType{
            Standard,
            Empty,
            Add
        };

        enum class TileStyle{
            NoLabel,
            Label
        };

        extern const std::map<Category, Rune::Inventory::TileStyle> kLabelTileStyles;

        struct Item{
            std::string actorName;
            std::string name;
            int32_t value;
            size_t index;
            size_t localIndex;

            Category category;

            int32_t flagSp=0; // buff
            int32_t valueSp=0; // buff value

            Modifier modifier=Modifier::None;

            TileStyle style=TileStyle::NoLabel;
            TileType type=TileType::Standard;

            std::string iconActorName;
            std::string thumbPath;

            std::string nextRankActorName;
            std::string prevRankActorName;

            std::string flagSpKey;
            std::string valueSpKey;

            int attack=-1; // Attack damage (weapons and bows)
            int guard=-1; // Shield guard (shields only)
            int durability=-1; // Durability (weapons, bows, and shields)
            int defence=-1; // Attack resistance (armor only)

            int x=0;
            int y=0;
            int w=kTileSize;
            int h=kTileSize;

            bool _initialised=false;

            Item(
                std::string _actorName, 
                std::string _name, 
                int32_t _value, 
                size_t _index,
                size_t _localIndex,
                Category _category,
                int32_t _flagSp=0,
                int32_t _valueSp=0,
                TileStyle _style=TileStyle::NoLabel,
                TileType _type=TileType::Standard,
                std::string _thumbPath=""
            ) : actorName(_actorName), name(_name), value(_value), index(_index), localIndex(_localIndex), category(_category),
                flagSp(_flagSp), valueSp(_valueSp), style(_style), type(_type), thumbPath(_thumbPath) {}

            Item() = default;
        };

        using PouchItems = std::vector<std::shared_ptr<Item>>;


        std::string GetThumbPathFromActorName(const std::string& actorName, bool noVerify=false);
        std::string GetThumbPathFromInventoryItem(const Item& inventoryItem);
        std::string GetNameFromActorName(const std::string& actorName);
        Category GetCategoryFromMenuName(const std::string& menuName);
        
        template <typename T>
        std::optional<T> GetActorValue(const std::string& actorName, const std::string& key){
            // Get equipment json
            Rune::Json* actorJson = nullptr;
            Rune::JsonData::GetJsonById(actorJson, "ActorData");

            // Find object
            auto obj = actorJson->find(actorName);
            if (obj == actorJson->end() || !obj->is_object()){
                return std::nullopt;
            }

            // Find value
            auto it = obj->find(key);
            if (it == obj->end()){
                return std::nullopt;
            }

            // Return value
            return it->get<T>();
        }

        /**
         * @brief Get the Rune::Json object for equipment from its actor name. Returns an empty object if no object was found.
         * @param actorName actor name of the equipment
         */
        Rune::Json GetActorObject(const std::string& actorName);

        /**
         * @brief Get a value safely from a JSON object
         * @param json the JSON to search
         * @param key the key to look for
         */
        template <typename T>
        std::optional<T> GetActorValueFromObject(const Rune::Json& json, const std::string& key){
            // Find the value
            auto it = json.find(key);
            if (it == json.end()){
                return std::nullopt;
            }

            // Return the value
            return it->get<T>();
        }

        std::string FormatValue(const Rune::Inventory::Item& inventoryItem);
        void ShowPage(EditorMenu* menu, PouchItems* pouchItems, size_t page, std::vector<Aether::Ellipse*>& ellipses, bool noFocus=false);

        /**
         * @brief Determine an item's category from its actor name
         * @note About 99.9% accurate
         * @param actorName The item's actor name
         * @return The Rune::Inventory::Category of the actor
         */
        Category GetCategoryFromActorName(const std::string& actorName);

        /**
         * @brief Get the next rank from an armor actor name
         * @param actorName The armor actor name
         * @return The string actor name of the next rank, empty if none
         */
        std::string GetNextArmorRankActorName(const std::string& actorName);

        /**
         * @brief Get the previous rank from an armor actor name
         * @param actorName The armor actor name
         * @return The string actor name of the previous rank, empty if none 
         */
        std::string GetPrevArmorRankActorName(const std::string& actorName);

        /**
         * @brief Check if an armor item is upgradeable from its actor name
         * @param actorName The armor actor name
         * @return Whether the armor is upgradeable or not
         */
        bool IsArmorUpgradeable(const std::string& actorName);

        /**
         * @brief Get the star num of the armor actor name
         * @note Returns 0 if no star number was found
         * @param actorName The armor actor name
         * @return The number of stars the armor has (1 for 0 stars, 5 for 4 stars)
         */
        int GetArmorStarNum(const std::string& actorName);

        /**
         * @brief Check if a modifier is enhanced
         * @param modifier The modifier to check
         * @return Whether the modifier is enhanced or not
         */
        bool IsModifierEnhanced(const Modifier& modifier);

        /**
         * @brief Check if an armor item is dyeable or not
         * @param actorName The armor actor name
         * @return Whether the armor is dyeable or not
         */
        bool IsArmorDyeable(const std::string& actorName);

        /**
         * @brief Get the maximum durability of a piece of eqipment
         * @param actorName The equipment actor name
         */
        uint32_t GetMaxDurability(const std::string& actorName);

        /**
         * @brief Check if a category is an equipment category (weapons, bows, shields etc.)
         * @param c The category to check
         */
        bool IsCategoryEquipment(Category c);

        /** @brief Format the label value of an inventory item */
        std::string FormatModifier(Item item, const int value);

        /** @brief Strip the enhancement mask from a modifier */
        Modifier UnenhanceModifier(Modifier m);

        /** @brief Determine if an actor name is an arrow */
        bool IsActorArrow(std::string_view actorName);

        /** @brief Sort the inventory to be valid */
        void SortInventory(Save::File* saveFile);
        
        std::string GetValueSpKeyFromCategory(Category category);
        std::string GetFlagSpKeyFromCategory(Category category);
        int GetMaxSlotsFromCategory(Category category);
        std::string GetModifierSuffix(Modifier modifier);
        float GetModifierFactor(Modifier modifier);
        int GetModifierStep(Modifier modifier);

    } // namespace Inventory
} // namespace Rune