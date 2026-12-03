#include <Screens/Restore.hpp>
#include <Config.hpp>
#define SEPARATOR_WIDTH MAX_SEPARATOR_X - MIN_SEPARATOR_X
#define SEPARATOR_HEIGHT 1

RestoreScreen::RestoreScreen(Rune::Application* app) : _app(app) {}

void RestoreScreen::restoreSlot(Rune::Save::Slot slot) {
    this->_restoring = slot;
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

    Aether::Text* screenTitle = new Aether::Text(MIN_SEPARATOR_X+36, 0, 
        "Restore a Backup", 32);
    screenTitle->centreAtY(TOP_SEPARATOR_Y/2);
    screenTitle->setColour(TEXT_COLOUR);

    Aether::ControlBar* controlBar = new Aether::ControlBar();

    // Add all elements using new chain syntax
    this->addElement(background)
        ->addElement(topSeparator)->addElement(bottomSeparator)
        ->addElement(screenTitle)->addElement(controlBar)
        ;

    // Wire up presses and manage states
    controlBar->addControl(Aether::Button::B, "Back");
    this->onButtonPress(Aether::Button::B, [this](){
        this->_app->showScreen("Menu");
    });
}

void RestoreScreen::onLoad(){

}

void RestoreScreen::onUnload(){

}