#include <switch.h>
#include <filesystem>
#include <ctime>

namespace Rune{
    class Backups {
        public:
            /**
             * @brief Initialise the backups subsystem
             */
            static void Init();

            /**
             * @brief Save current state of BackupData to backups.json
             */
            static Result Save();

            /**
             * @brief Ensure the state of backups.json is valid
             * @note This is quite a demanding method, especially with a high max backup count
             */
            static Result Validate();

            /**
             * @brief Store a backup
             * @note This registers the backup in the backups db and writes it to disk
             * @note The oldest backup is deleted if MAX_BACKUPS is exceeded
             * @param path The backup path to register
             * @param time The `tm` of the backup
             */
            static Result Store(const std::filesystem::path& path, tm time);

            /**
             * @brief Get a timestamp from a backup filename
             * @note Returns 0 on failure
             * @param name The filename of the backup
             * @return time_t timestamp
             */
            static time_t GetTimestampFromFilename(const std::string& name);
    };
} // namespace Rune