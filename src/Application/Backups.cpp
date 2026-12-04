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
        std::ifstream backupIn = std::ifstream(BACKUP_DB_PATH);
        if (!backupIn.is_open()){
            Logger::Writef("Failed to initialise Backups subsystem: failed to open '%s'!", 
                BACKUP_DB_PATH.c_str());

            return; 
        }

        // Attempt to parse backups.json
        Json backupJson = Json::parse(backupIn, nullptr, 
            false, true);
        backupIn.close();

        bool empty = backupJson.is_discarded();
        if (empty){ // File is empty
            Logger::Importantf("Failed to parse '%s'! Empty?", 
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

                if (timestamp == 0){ 
                    Logger::Important("Timestamp is zero. Ignoring.");
                    continue; 
                } // bad input

                // Convert it to a tm struct
                tm timeinfo;
                tm* timeptr = localtime(&timestamp);

                if (timeptr == nullptr){ 
                    Logger::Writef("Timestamp is bad. Ignoring.");
                    continue; 
                } // bad input
                timeinfo = *timeptr;

                // Store it in the backups db
                Result storeErr = Backups::Store(entry.path(), timeinfo);
                if (R_FAILED(storeErr)){ Logger::Writef("Failed to register backup '%s'! - %08X", entry.path().string().c_str(), storeErr); }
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

        // discard prefix(es)
        std::getline(namestream, prefix, '_');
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

    Result Backups::Save(){
        // Validate the backup JSON
        Result validErr = Backups::Validate();
        if (R_FAILED(validErr)){ return validErr; }

        // Get BackupData json
        Json* backupJson = nullptr;
        JsonData::GetJsonById(backupJson, JSON_ID);
        if (backupJson == nullptr){ return LibnxError_NotFound; }

        // Open backup db file
        if (!std::filesystem::exists(BACKUP_DB_PATH)){ return LibnxError_NotFound; }
        std::ofstream backupDB(BACKUP_DB_PATH);

        // Write json to file
        if (!backupDB.is_open()){ return LibnxError_IoError; }
        backupDB << backupJson->dump(4);

        // Close file and save changes
        if (backupDB.fail()){ return LibnxError_IoError; }
        backupDB.close();

        // Return success
        return 0;
    }

    Result Backups::Validate(){
        // Get the backup JSON
        Json* backupJson = nullptr;
        JsonData::GetJsonById(backupJson, JSON_ID);
        if (backupJson == nullptr){ return LibnxError_NotFound; }

        size_t totalEntries = backupJson->size();

        // Remove oldest entries if over limit
        Logger::Writef("Total entires: %u", totalEntries);
        if (totalEntries >= MAX_BACKUPS){
            size_t toDelete = (totalEntries) - MAX_BACKUPS;
            size_t deleted = 0;

            Logger::Writef("Entries to delete: %u", toDelete);
            for (size_t d = 0; d < toDelete; ++d){
                time_t oldestTimestamp = 0;
                std::string oldestPath;

                for (const auto& [backupPath, entry] : backupJson->items()){
                    if (oldestTimestamp == 0){ // initialise first value of oldest timestamp
                        oldestTimestamp = entry.at("time").get<long>();
                        continue;
                    }

                    // Compare my value with oldest value and set if older
                    time_t timeComp = entry.at("time").get<long>();
                    oldestPath = (timeComp < oldestTimestamp) ? backupPath : oldestPath;
                    oldestTimestamp = (timeComp < oldestTimestamp) ? timeComp : oldestTimestamp;
                }

                // Do not look for an empty key
                if (oldestPath.empty()){ break; }

                // Get the oldest entry from key
                Json oldestEntry = backupJson->at(oldestPath);

                // Delete if exists and hash matches
                if (std::filesystem::exists(oldestPath) && 
                    (calculateFileHash(oldestPath)
                        == oldestEntry.at("checksum")
                        .get<std::string>())){

                    // Delete the file
                    std::filesystem::remove(oldestPath);
                }

                // Remove it from backup json whether it exists or not
                backupJson->erase(oldestPath);
                deleted++;
            }

            std::vector<std::filesystem::path> erasePaths;

            // Ensure that hashes match and paths exist
            for (const auto& [pathStr, entry] : backupJson->items()){
                std::filesystem::path path = pathStr;
                
                // If path does not exist, queue for deletion
                if (!std::filesystem::exists(path)){
                    erasePaths.push_back(path);
                    continue;
                }

                // If hash does not match, queue for deletion
                if (entry.at("checksum").get<std::string>() != calculateFileHash(path)){
                    erasePaths.push_back(path);
                }
            }

            // Delete all keys and files queued for deletion
            for (const auto& path : erasePaths){
                if (std::filesystem::exists(path) && path.parent_path() == BACKUP_PATH){ // Ensure we're not deleting random files
                    std::filesystem::remove(path);
                }

                // Remove the entry
                backupJson->erase(path.string());
                deleted++;
            }

            // Don't delete any other pre-existing files because they may not be save files
            // and user may want to keep them

            Logger::Writef("Deleted %u entries.", deleted);
        }

        // Return success
        return 0;
    }

    Result Backups::Store(const std::filesystem::path& path, tm time){
        Logger::Writef("[Backups::Store] - Storing %s", 
            path.string().c_str());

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
        if (fileHash.empty()){ return LibnxError_IoError; }

        // Get timestamp
        time_t timestamp = Backups::GetTimestampFromFilename(path.filename().string());
        if (timestamp == 0){ return LibnxError_BadInput; } // unfortunate if you made a backup on january 1st 1970 at midnight :(
        Logger::Writef("Timestamp for '%s' is %lu", 
            path.string().c_str(), timestamp);

        // Add to database
        Json* backupJson = nullptr;
        JsonData::GetJsonById(backupJson, JSON_ID);
        if (backupJson == nullptr){
            return LibnxError_NotFound; 
        } // JSON not found for JSON_ID, cannot register new object

        // Build new JSON object
        Json data = {
            { "checksum", fileHash }, // str
            { "time", timestamp } // time_t (long)
        };

        // Add it to the backup data json
        (*backupJson)[path.string()] = data;

        // Save changes
        Result saveErr = Backups::Save();
        if (R_FAILED(saveErr)){ 
            Logger::Writef("Failed to save backup '%s': %08X", path.c_str(), saveErr);
            return saveErr; 
        }

        // Return success
        return 0;
    }
} // namespace Rune