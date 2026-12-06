#include <switch.h>
#include <vector>

#include <Screens/Menu.hpp>
#include <Config.hpp>
#include <Save/Save.hpp>
#include <Utils/Utils.hpp>
#include <Utils/Logger.hpp>

#include <Screens/Editor.hpp>
#include <Screens/Restore.hpp>
#include <Utils/Trove.hpp>

#include <Application/Application.hpp>
#include <Application/Audio.hpp>

#define BACKUPS_KEY Aether::Button::X
#define SAVE_ICON_SIZE 16 // 16x16 pixels for image icons (star, hard mode)

/**
 * @brief The Menu constructor
 */
MenuScreen::MenuScreen(Rune::Application* app) : app(app){
    this->trove = new Trove();
}
MenuScreen::~MenuScreen(){}

void MenuScreen::addTempElement(Aether::Element* element){
    // add the element to the screen
    this->addElement(element);

    // add the same element to the trove
    this->trove->addElement(element);
}

/**
 * @brief Create a Scrollable listing all save slots
 */
void MenuScreen::showSaveSelect(){
    // get save slots
    std::vector<Rune::Save::Slot> runeSaveSlots;
    Rune::Save::GetSaveSlots(&runeSaveSlots);

    if (runeSaveSlots.size() == 0){
        Logger::Write("[MENU] - No save slots found!");
        return;
    }

    size_t idx = 0;
    Aether::ListButton* firstButton = nullptr;

    // // show save version
    // little bro set up github NOW 
    // github.com/tderop/RUNE.git

    // get first caption file
    Rune::Save::RawFile rawFirstCaption;
    Rune::Save::Slot firstSaveSlot;

    firstSaveSlot = runeSaveSlots.at(0);
    Result gotRawCaption = Rune::Save::GetSaveRawFile(&rawFirstCaption, firstSaveSlot.captionDataPath);

    if (R_FAILED(gotRawCaption)){
        Logger::Write("[INIT] - Failed to get save version! (1)");
        return;
    }

    // decode save version
    std::string saveVersion = Rune::Save::GetVersionString(
        Rune::Save::Version(rawFirstCaption.header.version)
    );

    Aether::Text* saveVersionText = new Aether::Text(
        0,
        0,
        "v"+saveVersion,
        24
    );

    // reposition
    saveVersionText->setX(
        MAX_SEPARATOR_X-saveVersionText->textureWidth()-(TEXT_X_OFFSET*2) // bro so much random padding
    );

    saveVersionText->setY(
        TOP_SEPARATOR_Y/2 - (saveVersionText->textureHeight()/2)
    );

    // recolour
    saveVersionText->setColour(MUTED_TEXT_COLOR);

    // insertion sort in chronological order

    /**
     * @brief temporary struct holding data for a save slot to help with sorting
     */
    struct SortedSaveBundle {
        Rune::Save::Slot slot;
        Rune::Save::File file;
        int32_t timestamp;

        SortedSaveBundle(Rune::Save::Slot slot_, Rune::Save::File file_, int32_t timestamp_) : slot(slot_), file(file_), timestamp(timestamp_) {}
        SortedSaveBundle() = default;
    };

    // Where the sorted slots will end up
    std::vector<SortedSaveBundle> bundles;

    // Prepare bundles
    Logger::Write("[Menu] - Preparing save bundles for insertion sort...");
    for (const auto& saveSlot : runeSaveSlots){
        Rune::Save::RawFile rawCaptionFile;
        Result rc = Rune::Save::GetSaveRawFile(&rawCaptionFile, saveSlot.captionDataPath);
        if (R_FAILED(rc)){
            continue;
        }

        Rune::Save::File captionFile;
        rc = Rune::Save::Decode(&captionFile, rawCaptionFile, *runeMetadata);
        if (R_FAILED(rc)){
            continue;
        }

        Rune::Save::Entry* timeEntry = Rune::Save::GetEntryFromDataName(captionFile, LAST_SAVE_TIME_LOWER_KEY);
        int32_t timestamp = std::get<int32_t>(timeEntry->value);

        bundles.emplace_back(saveSlot, std::move(captionFile), timestamp);
    }

    // Sort the slots with insertion sort
    Logger::Write("[Menu] - Insertion sort ready");
    for (size_t i = 1; i < bundles.size(); i++){
        Logger::Write("[Menu] - Moving bundle");
        SortedSaveBundle bundle = std::move(bundles.at(i));
        int j = static_cast<int>(i) - 1;

        // Shift all slots with timestamps less than bundles.at(j).timestamp to the right
        Logger::Write("[Menu] = Shifting slots");
        while (j >= 0 && bundles.at(j).timestamp < bundle.timestamp){
            bundles[j + 1] = std::move(bundles.at(j));
            j--;
        }

        // Insert bundle
        Logger::Write("[Menu] - Inserting bundle");
        bundles[j + 1] = std::move(bundle);
    }

    Logger::Write("[Menu] - Insertion sort complete!");
    for (const SortedSaveBundle& saveBundle : bundles){
        // Get caption file and save slot
        Rune::Save::File captionFile = std::move(saveBundle.file);
        Rune::Save::Slot saveSlot = saveBundle.slot;

        // create a new list button
        Aether::ListButton* slotButton = new Aether::ListButton(
            "",
            [saveSlot, this]() mutable{   
                this->processingSlot = true;
                this->onButtonPress(BACKUPS_KEY, [](){}); // Guard 3

                Logger::Write("[MENU] - Save slot "+std::to_string(saveSlot.index)+" was selected.");
                // New logic: give save SLOT to editor instead of save file, so the editor can access caption.sav
                // and some other stuff too, not exclusively game_data.sav

                // This means the editor also handles fetching the raw save file and decoding it, which makes more sense than 
                // the menu fetching and decoding it, which is what it used to do

                // Although I shouldn't make the editor dependent on other data
                // This is initially for supporting showing the thumbnail and timestamp in the editor to remind the user which save they are editing,
                // but it may be useful for other changes later on!
                Logger::Write("[MENU] - Showing editor screen...");
                auto loadingMsg = this->app->showLoading("Loading editor...", true);
                loadingMsg->onButtonPress(Aether::Button::B, [](){}); // stub exit

                // GET screen
                EditorScreen* editor = static_cast<EditorScreen*>
                    (this->app->getScreen("Editor")); // Yes, I still still hate this

                if (editor == nullptr){
                    Logger::Write("[MENU] - Editor screen is nullptr!");
                    return;
                }

                // Play sound
                Rune::Audio::playSound("decide");

                // DECODE save
                editor->editSaveSlot(&saveSlot);
                loadingMsg->close();

                // SHOW editor
                this->app->showScreen("Editor");
            }
        );

        slotButton->onHighlight([this, saveSlot](bool h){
            if (h){
                this->selectedSlot = saveSlot;
            }
        });


        if (firstButton == nullptr){
            firstButton = slotButton;
        }

        // slotButton->setX(scrollable->x());
        slotButton->setH(WINDOW_RESOLUTION_Y/6);
        slotButton->setLineColour(SEPARATOR_COLOUR);

        this->saveSlotScroll->addElement(slotButton);
        this->trove->addElement(slotButton);

        // small padding for the comment
        // Aether::ListSeparator* commentPadding = new Aether::ListSeparator(16);
        // this->saveSlotScroll->addElement(commentPadding);
        // this->trove->addElement(commentPadding);
        
        // create a comment
        // Aether::ListHeading* slotComment = new Aether::ListHeading(
        //     "Save slot index: "+std::to_string(saveSlot.index)
        // );
        // this->saveSlotScroll->addElement(slotComment);
        // this->trove->addElement(slotComment);
        // slotComment->setRectColour(MUTED_TEXT_COLOR);
        // slotComment->setTextColour(MUTED_TEXT_COLOR);

        // create a list separator
        Aether::ListSeparator* bottomPadding = new Aether::ListSeparator(32U);
        this->saveSlotScroll->addElement(bottomPadding);
        this->trove->addElement(bottomPadding);

        // make save slot image
        Aether::Image* captionImg = new Aether::Image(
            slotButton->x(),
            slotButton->y(),
            saveSlot.captionImgPath,
            Aether::Render::Wait
        );

        // re-scale it
        int size_offset = 14;
        size_t height = slotButton->h()-size_offset; // -10 for size offset

        captionImg->setScaleDimensions(height*CAPTION_IMG_ASPECT_RATIO, height);

        // render the image after setting dimensions
        captionImg->renderSync();

        // move
        captionImg->setXY(
            captionImg->x()+size_offset/2,
            captionImg->y()+size_offset/2
        );

        // add image to slot button
        slotButton->addElement(captionImg);

        // get save version
        

        // location text
        Rune::Save::Entry* saveLocationEntry = Rune::Save::GetEntryFromDataName(captionFile, SAVE_LOCATION_KEY);
        if (std::get<std::string>(saveLocationEntry->value).empty()){ // default to map district if no location
                saveLocationEntry = Rune::Save::GetEntryFromDataName(captionFile, SAVE_DISTRICT_KEY);
        }

        if (saveLocationEntry != nullptr){
            // make location text
            // get localised/translated readable name
            // for now use raw value

            Aether::Text* locationText = new Aether::Text(
                slotButton->x()+(size_offset)+captionImg->w()+TEXT_X_OFFSET,
                slotButton->y()+(slotButton->h()/2),
                Rune::Save::GetReadableLocationName(
                    Rune::Save::ValueToString(saveLocationEntry->value, false)
                ),
                20
            );

            locationText->setY(
                locationText->y()-(locationText->textureHeight()/2)
            );

            locationText->setColour(TEXT_COLOUR);
            slotButton->addElement(locationText);
        }

        // form timestamp
        // Rune::Save::Entry* lastSaveTime_UpperEntry = Rune::Save::GetEntryFromDataName(captionFile, LAST_SAVE_TIME_UPPER_KEY); // seemingly meaningless value, tested dates beyond 2038 and 2106 and did not change, perhaps unimplemented rollover value
        Rune::Save::Entry* lastSaveTime_LowerEntry = Rune::Save::GetEntryFromDataName(captionFile, LAST_SAVE_TIME_LOWER_KEY);
        Aether::Text* timeText = nullptr;

        if (lastSaveTime_LowerEntry != nullptr){
            // make time text
            int32_t lowerTimestamp = std::get<int32_t>(lastSaveTime_LowerEntry->value);
            std::string timestampString = formatUnixTimestamp(lowerTimestamp);

            timeText = new Aether::Text(
                slotButton->x()+(size_offset)+captionImg->w()+TEXT_X_OFFSET,
                slotButton->y(),
                timestampString,
                14
            );

            timeText->setY(
                timeText->y()+TEXT_Y_OFFSET
            );

            timeText->setColour(TEXT_COLOUR);
            slotButton->addElement(timeText);
        }

        // game clear star
        Rune::Save::Entry* gameClearEntry = Rune::Save::GetEntryFromDataName(captionFile, GAME_CLEAR_KEY);
        Aether::Image* starIcon = nullptr;

        if (gameClearEntry != nullptr && timeText != nullptr){
            if (std::get<bool>(gameClearEntry->value)){
                // Logger::Write("Testing RomFS...");

                // FILE* testFile = fopen("romfs:/assets/star.png", "rb");

                // if (testFile == nullptr) {
                //     Logger::Write("FAILED to open star.png");
                // } else {
                //     Logger::Write("Successfully opened star.png!");
                //     fclose(testFile);
                // }

                // make star
                // Logger::Write("Making star...");

                starIcon = new Aether::Image(
                    0,
                    0,
                    ASSET_PATHS.at("star"),
                    Aether::Render::Wait
                );

                // Logger::Write("Star constructed!");

                // scale
                starIcon->setScaleDimensions(SAVE_ICON_SIZE, SAVE_ICON_SIZE);

                // render
                starIcon->renderSync();
                // Logger::Write("Star rendered!");

                // reposition
                starIcon->setXY(
                    timeText->x()+timeText->textureWidth()+TEXT_X_OFFSET,
                    timeText->y()
                );

                // parent
                slotButton->addElement(starIcon);

                // Logger::Write("Star created and added!");
            }
        }

        // master mode icon
        Rune::Save::Entry* isMasterModeEntry = Rune::Save::GetEntryFromDataName(captionFile, IS_MASTER_MODE_KEY);
        if (timeText != nullptr && isMasterModeEntry != nullptr && std::get<bool>(isMasterModeEntry->value)){
            // icon
            Aether::Image* masterModeIcon = new Aether::Image(
                0,
                0,
                ASSET_PATHS.at("triforce"),
                Aether::Render::Wait
            );

            // scale
            masterModeIcon->setScaleDimensions(SAVE_ICON_SIZE, SAVE_ICON_SIZE);

            // render
            masterModeIcon->renderSync();

            // reposition
            // different positions dependent on the existence of the game complete icon
            if (starIcon != nullptr){
                masterModeIcon->setXY(
                    timeText->x()+timeText->textureWidth()+(starIcon->textureWidth()*1.5)+TEXT_X_OFFSET,
                    timeText->y()
                );
            } else {
                masterModeIcon->setXY( // no icon, no need to account for star
                    timeText->x()+timeText->textureWidth()+TEXT_X_OFFSET,
                    timeText->y()
                );
            }
            
            // yes this logic is very cursed for a normal grid/list layout but I'm not adding more
            // than two icons and I will stand with this to the end
            slotButton->addElement(masterModeIcon);
        }

        // autosave icon
        Rune::Save::Entry* isAutosaveEntry = Rune::Save::GetEntryFromDataName(captionFile, IS_AUTOSAVE_KEY);
        if (isAutosaveEntry != nullptr && std::get<bool>(isAutosaveEntry->value)){
            // text
            Aether::Text* autosaveText = new Aether::Text(
                0,
                0,
                "Autosave",
                14
            );

            // reposition
            autosaveText->setXY(
                slotButton->x()+slotButton->w()-autosaveText->textureWidth()-TEXT_X_OFFSET,
                slotButton->y()+slotButton->h()-autosaveText->textureHeight()-(TEXT_Y_OFFSET/2)
            );

            // recolour
            autosaveText->setColour(MUTED_TEXT_COLOR);

            // rectangle
            Aether::Rectangle* autosaveLabel = new Aether::Rectangle(
                autosaveText->x()-TEXT_X_OFFSET,
                autosaveText->y()-TEXT_Y_OFFSET/2,
                autosaveText->textureWidth()+TEXT_X_OFFSET*2,
                autosaveText->textureHeight()+TEXT_Y_OFFSET*1
            );

            autosaveLabel->setColour(MUTED_BACKGROUND_COLOUR);

            slotButton->addElement(autosaveLabel);
            slotButton->addElement(autosaveText);
        }
        idx++;
    }

    this->addElement(saveVersionText);
    this->trove->addElement(saveVersionText);

    if (firstButton != nullptr){
        this->saveSlotScroll->setFocused(firstButton);
    }

    // finally fixed not scrolling with controller, for some reason had to manually call update
    // Logger::Write("canScroll="+std::to_string(scrollable->canScroll())+
    // " isTouch="+std::to_string(scrollable->isTouch)+
    // " maxScroll="+std::to_string(scrollable->maxScrollPos())+
    // " focusedNull="+std::to_string(scrollable->focused()==nullptr));
}

/**
 * @brief Add all key elements to the Menu screen.
 */
void MenuScreen::buildScreen(){
    Logger::Write("[MENU] - Building screen...");

    // add the background
    Aether::Rectangle* background = new Aether::Rectangle(
        0,
        0,
        WINDOW_RESOLUTION_X,
        WINDOW_RESOLUTION_Y
    );
    background->setColour(BACKGROUND_COLOUR);

    // add the top and bottom separators
    Aether::Rectangle* topSeparator = new Aether::Rectangle(
        MIN_SEPARATOR_X,
        TOP_SEPARATOR_Y,
        MAX_SEPARATOR_X - MIN_SEPARATOR_X,
        1
    );
    topSeparator->setColour(SEPARATOR_COLOUR);

    Aether::Rectangle* bottomSeparator = new Aether::Rectangle(
        MIN_SEPARATOR_X,
        BOTTOM_SEPARATOR_Y,
        MAX_SEPARATOR_X - MIN_SEPARATOR_X,
        1
    );
    bottomSeparator->setColour(SEPARATOR_COLOUR);

    // make the control bar
    Aether::ControlBar* controlBar = new Aether::ControlBar();
    controlBar->addControl(Aether::Button::PLUS, "Exit");
    controlBar->addControl(Aether::Button::A, "Select");
    controlBar->addControl(BACKUPS_KEY, "Restore");

    controlBar->setEnabledColour(TEXT_COLOUR);
    controlBar->setDisabledColour(MUTED_TEXT_COLOR);

    // make the title
    Aether::Text* screenTitle = new Aether::Text(
        MIN_SEPARATOR_X+36,
        0,
        "Save Select",
        32
    );
    
    screenTitle->setY(
        TOP_SEPARATOR_Y/2 - (screenTitle->textureHeight()/2)
    );

    screenTitle->setColour(TEXT_COLOUR);

    // title icon
    Aether::Image* titleIcon = new Aether::Image(
        0,
        0,
        ASSET_PATHS.at("check"),
        Aether::Render::Wait
    );

    titleIcon->setScaleDimensions(32, 32);
    titleIcon->renderSync();

    titleIcon->setXY(
        MIN_SEPARATOR_X+8,
        screenTitle->y()
    );

    // lol
    screenTitle->setX(
        titleIcon->x()+titleIcon->textureWidth()+12
    );

    // make the caption
    Aether::Text* captionText = new Aether::Text(
        640,
        74,
        "Breath of the Wild Save Editor for Nintendo Switch",
        12
    );
    captionText->setX(captionText->x()-captionText->w()/2);
    captionText->setColour(MUTED_TEXT_COLOR);

    // scrollable for showing save slot entries
    Aether::List* scrollable = new Aether::List(
        WINDOW_RESOLUTION_X/2,
        TOP_SEPARATOR_Y+1,
        1200,
        BOTTOM_SEPARATOR_Y-TOP_SEPARATOR_Y-2
    );

    this->saveSlotScroll = scrollable;
    this->saveSlotScroll->onCursorMove([](){
        Rune::Audio::playSound("cursor");
    });

    // centre
    scrollable->setX(scrollable->x()-scrollable->w()/2);
    scrollable->setY(TOP_SEPARATOR_Y+1);
    scrollable->setH(
        BOTTOM_SEPARATOR_Y-TOP_SEPARATOR_Y-2
    );

    scrollable->setCatchup(11);
    scrollable->setScrollBarColour(SEPARATOR_COLOUR);
    scrollable->setShowScrollBar(true);

    // NEXT SESSION: FIND OUT HOW TO MAKE LISTS SCROLL WITH CONTROLLER NAVIGATION
    // check NXTM source
    // stupid bug
    scrollable->setWrapAround(true);

    // show all elements (in z-index order)
    this->addElement(background);
    this->addElement(controlBar);
    this->addElement(screenTitle);
    this->addElement(titleIcon);
    // this->addElement(captionText);
    this->addElement(topSeparator);
    this->addElement(bottomSeparator);
    
    this->addElement(scrollable);
    this->setFocused(scrollable);
}

void MenuScreen::onLoad(){
    this->processingSlot = false; // Guard 1
    this->onButtonPress(BACKUPS_KEY, [this](){
        if (!this->selectedSlot.path.empty() && !processingSlot){
            static_cast<RestoreScreen*>(this->app->getScreen("Restore"))
                ->restoreSlot(this->selectedSlot);

            if (this->app->currentScreenName() == "Menu"){ // Guard 2 (I do not know how to fix this all I did was make the timing harder)
                this->app->showScreen("Restore");
            }
        }
    });

    this->showSaveSelect();
}

/**
 * @brief Clean up all elements on unload to prevent memory leaks.
 * No!
 */
void MenuScreen::onUnload(){
    this->trove->clear();
    Logger::Write("============== [MENU] - Screen successfully unloaded. ==============");
}

// do vector decoding