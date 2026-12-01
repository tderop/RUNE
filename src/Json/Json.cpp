#include <Json/Json.hpp>
#include <Utils/Utils.hpp>
#include <Utils/Logger.hpp>

#include <fstream>
#include <string>
#include <unordered_map>

#include <switch.h>

namespace Rune{
    void JsonData::Init(){
        // open the JSON files and initialise the JSON objects
        for (auto [dataId, jsonPath] : JsonData::jsonPaths_){
            std::ifstream file(jsonPath);
            if (!file.is_open()){
                Logger::Write("[Rune::JsonData::Init] - Failed to open JSON file! JSON ID: '"+dataId+"', JSON PATH: '"+jsonPath+"'");
                continue;
            }

            Logger::Write("[Rune::JsonData::Init] - Loading JSON ID: '"+dataId+"', JSON PATH: '"+jsonPath+"'");
            JsonData::jsonObjects_[dataId] = Rune::Json::parse(file, nullptr, false, true);        
        }
    }

    Result JsonData::GetJsonById(Rune::Json*& out, const std::string &id){
        Logger::Write("[Rune::JsonData::GetJsonById] - Getting JSON by ID: '"+id+"'");
        auto editDataJsonEntry = JsonData::jsonObjects_.find(id);

        if (editDataJsonEntry == JsonData::jsonObjects_.end()){
            Logger::Write("[Rune::JsonData::GetJsonById] - Failed to find JSON data for '"+id+"'!");
            return LibnxError_NotFound;
        }

        Logger::Write("[Rune::JsonData::GetJsonById] - Found JSON data for ID: '"+id+"'! Setting out pointer.");
        out = &(JsonData::jsonObjects_.find(id)->second); // set pointer

        Logger::Write("[Rune::JsonData::GetJsonById] - Pointer set. Returning success.");
        return 0;
    }

    void JsonData::RegisterJson(Rune::Json& json, const std::string& id){
        // Ensure this key does not exist
        auto it = JsonData::jsonObjects_.find(id);
        if (it != JsonData::jsonObjects_.end()){
            Logger::Writef("[Rune::JsonData::RegisterJson] - Json already exists at key '%s'!", id.c_str());
            return;
        }
        
        JsonData::jsonObjects_[id] = std::move(json);
    }
} // namespace Rune