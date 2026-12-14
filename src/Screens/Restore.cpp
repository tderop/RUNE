#include <Screens/Restore.hpp>
#include <Utils/Utils.hpp>
#include <Config.hpp>
#include <Json/Json.hpp>
#include <Application/Backups.hpp>
#include <Application/Audio.hpp>

#include <fstream>

#define SEPARATOR_WIDTH MAX_SEPARATOR_X - MIN_SEPARATOR_X
#define SEPARATOR_HEIGHT 1

RestoreScreen::RestoreScreen(Rune::Application* app) : _app(app), _trove(new Trove()), _loadingTrove(new Trove()) {}

void RestoreScreen::restoreSlot(Rune::Save::Slot slot) {
    // delete loading text
    this->_loadingTrove->clear();

    this->_restoring = slot;

    Aether::Text* overwritingText = new Aether::Text(MIN_SEPARATOR_X+12, TOP_SEPARATOR_Y+16, "Overwriting:", 20);
    overwritingText->setColour(TEXT_COLOUR);

    Aether::Image* captionImg = new Aether::Image(MIN_SEPARATOR_X+12, 
        overwritingText->bottom()+12, slot.captionImgPath, Aether::Render::Wait);
    captionImg->setScaleDimensions(
        240, 135);
    captionImg->renderAsync();

    this->_backupList->setXY(captionImg->x(), captionImg->bottom() + 24);
    this->_backupList->setH(BOTTOM_SEPARATOR_Y - this->_backupList->y());

    // extract and decode the caption data
    Rune::Save::RawFile rawCaption; Rune::Save::GetSaveRawFile(&rawCaption , slot.captionDataPath);
    Rune::Save::File captionFile; Rune::Save::Decode(&captionFile, rawCaption, *runeMetadata);

    // Get the timestamp and then the formatted date from the caption file
    int32_t timestamp = std::get<int32_t>(
        Rune::Save::GetEntryFromDataName(captionFile, LAST_SAVE_TIME_LOWER_KEY)->value);
    std::string timeFormat = formatUnixTimestamp(timestamp);

    // Get the location ID and then the location name from the caption file
    std::string locationId = std::get<std::string>(
        Rune::Save::GetEntryFromDataName(captionFile, SAVE_LOCATION_KEY)->value);
    std::string locationName = Rune::Save::GetReadableLocationName(locationId);

    // Determine autosave status
    bool isAutosave = std::get<bool>(
        Rune::Save::GetEntryFromDataName(captionFile, IS_AUTOSAVE_KEY)->value);

    Aether::Text* timeText = new Aether::Text(
        captionImg->right()+12, captionImg->y()+6, timeFormat, 16);
    Aether::Text* locationText = new Aether::Text(
        captionImg->right()+12, timeText->bottom()+24, locationName, 24);

    this->addElement(overwritingText)->addElement(captionImg)
        ->addElement(timeText)->addElement(locationText)
    ;

    this->_trove->addElement(overwritingText);
    this->_trove->addElement(captionImg);
    this->_trove->addElement(timeText);
    this->_trove->addElement(locationText);

    // If autosave, make autosave label
    if (isAutosave){
        Aether::Text* autoText = new Aether::Text(0, 0, "Autosave", 16);
        autoText->setXY(captionImg->right()-autoText->textureWidth()-6,
            captionImg->bottom()-autoText->textureHeight()-6);
        autoText->setColour(TEXT_COLOUR);

        Aether::Rectangle* autoLabel = new Aether::Rectangle(autoText->x()-6, autoText->y()-6, 
            autoText->textureWidth()+12, autoText->textureHeight()+12);
        autoLabel->setColour(Aether::Colour{0, 0, 0, 100}); 

        this->addElement(autoLabel)->addElement(autoText);
        this->_trove->addElement(autoLabel);
        this->_trove->addElement(autoText);
    }

    bool isGameComplete = std::get<bool>(
        Rune::Save::GetEntryFromDataName(captionFile, GAME_CLEAR_KEY)->value);
    bool isMasterMode = std::get<bool>(
        Rune::Save::GetEntryFromDataName(captionFile, IS_MASTER_MODE_KEY)->value);

    Aether::Image* completeStar = nullptr;
    if (isGameComplete){
        completeStar = new Aether::Image(timeText->right() + 12, timeText->y(), 
            ASSET_PATHS.at("star"), Aether::Render::Wait);
        completeStar->setScaleDimensions(timeText->fontSize(), timeText->fontSize());
        completeStar->renderAsync();

        this->addElement(completeStar);
        this->_trove->addElement(completeStar);
    }

    if (isMasterMode){
        int offsetX = (completeStar == nullptr) ? 0 : completeStar->textureWidth() + 12;
        Aether::Image* masterMode = new Aether::Image(timeText->right() + 24 + offsetX, timeText->y(),
            ASSET_PATHS.at("triforce"), Aether::Render::Wait);
        masterMode->setScaleDimensions(timeText->fontSize(), timeText->fontSize());
        masterMode->renderAsync();

        this->addElement(masterMode);
        this->_trove->addElement(masterMode);
    }

    // Iterate through all available backups
    Rune::Json* backupJson = nullptr;
    Rune::JsonData::GetJsonById(backupJson, "BackupData");

    // Don't continue with empty backup data
    if (backupJson == nullptr){ return; }

    size_t backupCount = 0;
    Aether::ListButton* firstButton = nullptr;

    std::vector<std::pair<std::filesystem::path, time_t>> orderedPaths;
    for (const auto& [pathStr, data] : backupJson->items()){
        std::filesystem::path path = pathStr;
        orderedPaths.emplace_back(path, backupJson->at(path.string()).at("time").get<long>());
    }

    // Order the backups from newest to oldest
    std::sort(orderedPaths.begin(), orderedPaths.end(), [](auto& a, auto& b){
        return (a.second > b.second);
    });

    for (const auto& [pathStr, data] : orderedPaths){
        backupCount++;

        std::filesystem::path path = pathStr;
        time_t timestamp = Rune::Backups::GetTimestampFromFilename(path.filename());
        std::string timeFormat = formatUnixTimestamp(timestamp);
        
        Aether::ListButton* backupBtn = new Aether::ListButton("Backup "+std::to_string(backupCount)+": "+timeFormat, [this, path](){
            Rune::Audio::playSound("select");
            this->_confirmBox->setString("Overwrite this save with the selected backup?");

            this->_app->window()->addOverlay(this->_confirmBox);
            this->_confirmBox->leftButton()->onPress([this](){
                Rune::Audio::playSound("cancel");
                this->_confirmBox->close();
            });

            this->_confirmBox->rightButton()->onPress([this, path](){
                Rune::Audio::playSound("decide");
                this->_confirmBox->close();
                Aether::MessageBox* loadingBox = this->_app->showLoading("Restoring Backup...");
                
                Aether::MessageBox* doneMessage = new Aether::MessageBox("Backup restored!");
                doneMessage->setBodySize(770, 320);
                doneMessage->setRectangleColour(BACKGROUND_COLOUR);
                doneMessage->setTextColour(TEXT_COLOUR);
                doneMessage->setLineColour(Aether::Colour{0, 0, 0, 0});

                doneMessage->addTopButton("OK", [this, doneMessage](){
                    Rune::Audio::playSound("select");
                    this->_app->window()->removeOverlay(doneMessage);   
                });

                doneMessage->onCursorMove([](){
                    Rune::Audio::playSound("cursor");
                });

                // open the backup and the output
                std::ifstream backup(path, std::ios::binary);
                if (!backup.is_open()){
                    // failed to open backup
                    doneMessage->setString("Failed to open backup path.");
                    this->_app->window()->addOverlay(doneMessage);
                    Rune::Audio::playSound("fail");

                    return;
                }

                std::ofstream save(this->_restoring.gameDataPath, std::ios::binary);
                if (!save.is_open()){
                    // failed to open save
                    doneMessage->setString("Failed to open save output path.");
                    this->_app->window()->addOverlay(doneMessage);
                    Rune::Audio::playSound("fail");

                    return;
                }

                // overwrite existing save with backup
                save << backup.rdbuf();
                save.flush();

                if (!save || save.bad()){
                    // failed to overwrite save with backup
                    doneMessage->setString("Failed to overwrite save file with backup.");
                    this->_app->window()->addOverlay(doneMessage);
                    Rune::Audio::playSound("fail");

                    return;
                }

                save.close();
                backup.close();

                // commit changes
                Result commitErr = fsdevCommitDevice("save");
                if (R_FAILED(commitErr)){
                    // failed to commit changes
                    doneMessage->setString("Failed to commit changes to save:/");
                    this->_app->window()->addOverlay(doneMessage);
                    Rune::Audio::playSound("fail");

                    return;
                }

                loadingBox->close();
                this->_app->window()->addOverlay(doneMessage);
                Rune::Audio::playSound("confirm");
            });
        });
        backupBtn->setLineColour(LIGHT_SEPARATOR_COLOUR);

        if (firstButton == nullptr){
            firstButton = backupBtn;
        }

        this->_backupList->addElement(backupBtn);
        this->_trove->addElement(backupBtn);
    }

    if (firstButton != nullptr){
        this->setFocused(this->_backupList)->setFocused(firstButton);
    }

    if (backupCount == 0){
        Aether::Text* emptyText = new Aether::Text(0, 0, "No Backups Found!", 48);
        emptyText->setColour(MUTED_TEXT_COLOR);
        emptyText->centreAtXY(this->_backupList->centreX(), this->_backupList->centreY());

        this->addElement(emptyText);
        this->_trove->addElement(emptyText);
    }
}

void RestoreScreen::buildScreen(){
    Aether::Window* window = this->_app->window();

    Aether::Rectangle* background = new Aether::Rectangle(
        0, 0, WINDOW_RESOLUTION_X, WINDOW_RESOLUTION_Y);
    background->setColour(BACKGROUND_COLOUR);
    
    Aether::Rectangle* topSeparator = new Aether::Rectangle(
        MIN_SEPARATOR_X, TOP_SEPARATOR_Y,
        SEPARATOR_WIDTH, SEPARATOR_HEIGHT);
    Aether::Rectangle* bottomSeparator = new Aether::Rectangle(
        MIN_SEPARATOR_X, BOTTOM_SEPARATOR_Y,
        SEPARATOR_WIDTH, SEPARATOR_HEIGHT);
    topSeparator->setColour(SEPARATOR_COLOUR);
    bottomSeparator->setColour(SEPARATOR_COLOUR);

    Aether::Image* restoreIcon = new Aether::Image(MIN_SEPARATOR_X+8, 0, 
        ASSET_PATHS.at("restore"), Aether::Render::Wait);
    restoreIcon->setScaleDimensions(32, 32);
    restoreIcon->centreAtY(TOP_SEPARATOR_Y/2);
    restoreIcon->renderAsync();

    Aether::Text* screenTitle = new Aether::Text(restoreIcon->right()+12, 0, 
        "Restore Backup", 32);
    screenTitle->setY(restoreIcon->y());
    screenTitle->setColour(TEXT_COLOUR);

    Aether::ControlBar* controlBar = new Aether::ControlBar();

    Aether::List* backupList = new Aether::List(0, 0, 
        SEPARATOR_WIDTH, BOTTOM_SEPARATOR_Y-TOP_SEPARATOR_Y, 
            Aether::Padding::FitScrollbar);
    backupList->setScrollBarColour(LIGHT_SEPARATOR_COLOUR);
    this->_backupList = backupList;

    backupList->onCursorMove([](){
        Rune::Audio::playSound("cursor");
    });

    Aether::MessageBox* confirmBox = new Aether::MessageBox("Confirmation Message");
    confirmBox->setBodySize(770, 320);
    confirmBox->addLeftButton("No", [](){});
    confirmBox->addRightButton("Yes", [](){});

    confirmBox->setLineColour(LIGHT_SEPARATOR_COLOUR);
    confirmBox->setRectangleColour(BACKGROUND_COLOUR);
    confirmBox->setTextColour(TEXT_COLOUR);
    this->_confirmBox = confirmBox;

    _confirmBox->onCursorMove([](){
        Rune::Audio::playSound("cursor");
    });

    // Add all elements using new chain syntax
    this->addElement(background)
        ->addElement(topSeparator)->addElement(bottomSeparator)
        ->addElement(screenTitle)->addElement(restoreIcon)
        ->addElement(controlBar)->addElement(backupList)
        ;

    // Wire up presses and manage states
    controlBar->addControl(Aether::Button::B, "Back");
    this->onButtonPress(Aether::Button::B, [this](){
        this->_app->showScreen("Menu");
    });
}

void RestoreScreen::onLoad(){
    auto loadingText = new Aether::Text(
            0, 0, "Please wait...", 32);
    loadingText->setColour(MUTED_TEXT_COLOR);
    loadingText->centreAtXY(
        WINDOW_RESOLUTION_X/2,
        TOP_SEPARATOR_Y+((BOTTOM_SEPARATOR_Y-TOP_SEPARATOR_Y)/2));
    
    this->addElement(loadingText);
    this->_loadingTrove->addElement(loadingText);
}

void RestoreScreen::onUnload(){
    this->_trove->clear();
    this->_loadingTrove->clear();
}