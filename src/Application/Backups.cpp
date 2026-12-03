#include <string>
#include <fstream>

#include <Application/Backups.hpp>
#include <Json/Json.hpp>
#include <Utils/Logger.hpp>
#include <Utils/Utils.hpp>

#include <Config.hpp>

#define MAX_BACKUPS 50
#define JSON_ID "BackupData"

const std::filesystem::path BACKUP_DB_PATH = BACKUP_PATH+"backups.json";

namespace Rune {
    void Backups::Init() {
        // Create backups.json if it does not exist
        std::fstream backupDB;

        // Ensure the backup directory exists
        std::error_code err;
        if (!std::filesystem::is_directory(BACKUP_PATH)){
            std::filesystem::create_directories(BACKUP_PATH, err);
        }

        // Ensure backups.json exists
        if (!std::filesystem::exists(BACKUP_DB_PATH)){
            backupDB = std::fstream(BACKUP_DB_PATH, std::ios::out);
            backupDB.close();
        }

        // Attempt to open backups.json
        backupDB = std::fstream(BACKUP_DB_PATH, std::ios::in);
        if (!backupDB.is_open()){
            Logger::Importantf("Failed to initialise Backups subsystem: failed to open '%s'!", 
                BACKUP_DB_PATH.c_str());

            return; 
        }
        backupDB.close();

        // Attempt to parse backups.json
        Json backupJson = Json::parse(backupDB, nullptr, 
            false, true);

        bool empty;
        if ((empty = backupJson.is_discarded())){ // File is empty
            Logger::Importantf("Failed to parse '%s'! Treating as empty.", 
                BACKUP_DB_PATH.c_str());

            // Register empty backup JSON
            Json newJson{};
            JsonData::RegisterJson(newJson, JSON_ID);
            
            // Create JSON from entries in the backups folder if they exist
            size_t backupCount = 0;
            for (const auto& entry 
                    : std::filesystem::directory_iterator(BACKUP_PATH)){
                
                // Get the u64 timestamp
                time_t timestamp = Backups::GetTimestampFromFilename(entry.path().filename()); // IMPLEMENT

                if (timestamp == 0){ continue; } // bad input

                // Convert it to a tm struct
                tm timeinfo;
                tm* timeptr = localtime(&timestamp);

                if (timeptr == nullptr){ continue; } // bad input
                timeinfo = *timeptr;

                // Store it in the backups db
                Backups::Store(entry.path(), timeinfo);
            }
        } else {
            // Register the parsed JSON for access elsewhere
            JsonData::RegisterJson(backupJson, JSON_ID);
        }
    }

    time_t Backups::GetTimestampFromFilename(const std::string& name){
        time_t out = 0;

        std::string prefix;
        std::stringstream namestream(name);

        // discard prefix
        std::getline(namestream, prefix, '_');

        tm tm = {};
        namestream >> std::get_time(&tm, "%d.%m.%Y_%H.%M");

        if (namestream.fail()){
            return out; // Failed to parse this format of date
        }

        // automatically detect dst
        tm.tm_isdst = -1;

        // ensure 0 if invalid
        out = ((out = mktime(&tm)) > 0) 
            ? out : 0;
        
        return out;
    }

    Result Backups::Store(const std::filesystem::path& path, tm time){
        // Parse the filename
        std::string tok;
        std::stringstream ss(path.filename().string());

        // Has the correct name (game_data)
        bool passNameCheck=false;
        // Has the correct extension (sav)
        bool passExtCheck=false;

        // Line "index" being parsed
        size_t pos = 0;

        // Split the string by '.'
        while (std::getline(ss, tok, '.')){
            if (pos == 0 && tok == "game_data"){ passNameCheck = true; }
            if (pos == 1 && tok == "sav"){ passExtCheck = true; }
            pos++;
        }

        // Invalid name, ignore
        if (!passNameCheck || !passExtCheck){ return LibnxError_BadInput; }

        // Hash file
        std::string fileHash = calculateFileHash(path);
        if (fileHash.empty()){
            return LibnxError_IoError;
        }

        // Get timestamp
        time_t timestamp = Backups::GetTimestampFromFilename(path.filename().string());
        if (timestamp == 0){ return LibnxError_BadInput; } // unfortunate if you made a backup on january 1st 1970 at midnight :(

        // Add to database
        Json* backupJson = nullptr;
        JsonData::GetJsonById(backupJson, JSON_ID);
        if (backupJson == nullptr){ return LibnxError_NotFound; } // JSON not found for JSON_ID, cannot register new object

        // Remove oldest entries if over limit
        size_t toDelete = (backupJson->size() - 1) - MAX_BACKUPS;
        for (size_t d = 0; d < toDelete; ++d){
            time_t oldestTimestamp = 0;
            size_t oldestIdx = 0;
            size_t currentIdx = 0;

            for (const auto& entry : *backupJson){
                if (oldestTimestamp == 0){ // initialise first value of oldest timestamp
                    oldestTimestamp = entry.at("time").get<long>();
                    continue;
                }

                // Compare my value with oldest value and set if older
                time_t timeComp = entry.at("time").get<long>();
                oldestIdx = (timeComp < oldestTimestamp) ? currentIdx : oldestIdx;
                oldestTimestamp = (timeComp < oldestTimestamp) ? timeComp : oldestTimestamp;
                
                // inc
                currentIdx++;
            }

            // Get the oldest entry from idx
            Json oldestEntry = backupJson->at(oldestIdx);

            // Get the filename and resolve the path
            std::string filename = oldestEntry.at("name").get<std::string>();
            std::filesystem::path backupPath = BACKUP_PATH+filename;

            // Delete if exists and hash matches
            if (std::filesystem::exists(backupPath) && 
                (calculateFileHash(backupPath)
                    == oldestEntry.at("checksum")
                       .get<std::string>())){

                std::filesystem::remove(backupPath);
            }

            // Remove this backup's entry from the json
            backupJson->erase(backupJson->begin() + oldestIdx);
        }

        // Build new JSON object
        Json data = {
            { "name", path.filename().string() }, // str
            { "checksum", fileHash }, // str
            { "time", timestamp } // time_t (long)
        };

        // Save changes

        // Return success
        return 0;
    }
} // namespace Rune