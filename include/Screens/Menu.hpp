#pragma once

#include <switch.h>
#include <vector>

#include <Aether/Aether.hpp>
#include <Utils/Trove.hpp>
#include <Application/Application.hpp>
#include <Save/Save.hpp>

class MenuScreen : public Aether::Screen{
private:
    Rune::Application* app = nullptr;
    Aether::List* saveSlotScroll = nullptr;
    Aether::Rectangle* fadeRect = nullptr;
    Trove* trove = nullptr;
    Rune::Save::Slot selectedSlot;
    bool processingSlot = false;
    // std::vector<Aether::Element*> myElements;

public:
    // standard Aether class methods
    void onLoad() override;
    void onUnload() override;
    // void update(unsigned int deltaTime) override;

    MenuScreen(Rune::Application* app);
    ~MenuScreen();

    void buildScreen();
    void showSaveSelect();

    void addTempElement(Aether::Element* element);
};