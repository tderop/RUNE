#include <Aether/Aether.hpp>
#include <Save/Save.hpp>
#include <Application/Application.hpp>
#include <Utils/Trove.hpp>

class RestoreScreen : public Aether::Screen {
    private:
        Rune::Save::Slot _restoring;
        Rune::Application* _app = nullptr;
        Trove* _trove = nullptr;
        Trove* _loadingTrove = nullptr;
        Aether::List* _backupList = nullptr;
        Aether::MessageBox* _confirmBox = nullptr;
        Aether::Text* _loadingText = nullptr;

    public:
        RestoreScreen(Rune::Application* app);

        /**
         * @brief Prepare the RestoreScreen to restore a backup into a save slot
         * @param slot The save slot to overwrite with a backup if one is selected
         */
        void restoreSlot(Rune::Save::Slot slot);

        void buildScreen();
        void onLoad() override;
        void onUnload() override;
};