#include <string>
#include <fstream>

#include <Application/Backups.hpp>
#include <Json/Json.hpp>
#include <Utils/Logger.hpp>
#include <Utils/Utils.hpp>

#include <Config.hpp>

#define MAX_BACKUPS 50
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

        // Attempt to parse backups.json
        Json backupJson = Json::parse(backupDB, nullptr, 
            false, true);

        bool empty;
        if ((empty = backupJson.is_discarded())){ // File is empty
            Logger::Importantf("Failed to parse '%s'! Treating as empty.", 
                BACKUP_DB_PATH.c_str());
            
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
        }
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
        time_t timestamp = Backups::GetTimestampFromFilename(path.filename());
        if (timestamp == 0){ return LibnxError_BadInput; } // unfortunate if you made a backup on january 1st 1970 at midnight :(

        // Build new JSON payload

        // Add to database

        // Remove oldest one if over limit

        // Return success
        return 0;
    }
} // namespace Rune