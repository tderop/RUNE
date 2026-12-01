#pragma once

#include <nlohmann.hpp>

#include <vector>
#include <string>
#include <unordered_map>

#include <switch.h>

namespace Rune{
    using Json = nlohmann::json;
    
    class JsonData{
        private:
            inline static std::unordered_map<std::string, std::string> jsonPaths_ = {
                {
                    "Metadata",
                    "romfs:/json/metadata.json"
                },
                {   
                    "EditorData",
                    "romfs:/json/entry_data.jsonc"
                },
                {
                    "ActorNames",
                    "romfs:/json/actor_names.json"
                },
                {
                    "ActorData",
                    "romfs:/json/actor_data.json"
                },
                {
                    "LocationNames",
                    "romfs:/json/location_names.json"
                },
                {
                    "SoundPaths",
                    "romfs:/json/sound_paths.json"
                }
            };

            inline static std::unordered_map<std::string, Json> jsonObjects_{};
        public:
            /**
             * @brief Initialise JSON data.
             */
            static void Init();

            /**
             * @brief Get JSON data by the JSON ID.
             */
            static Result GetJsonById(Rune::Json*& out, const std::string &id);

            /**
             * @brief Register JSON at a provided JSON ID
             * @param json The Rune::Json to register
             * @param id The ID to register the JSON at
             * @note Do not use json after registering it, as this will cause undefined behaviour
             */
            static void RegisterJson(Rune::Json& json, const std::string& id);
    };
} // namespace Rune