#ifndef DISPLAYMANAGER_H
#define DISPLAYMANAGER_H

#include <Arduino.h>
#include <string>
#include <unordered_map>
#include <array>
#include "ILI9488Driver.h"
#include "Canvas.h"
#include "StateMachine.h"
#include "Menu.h"

class StateMachine;
class Menu;
#include "Pins.h"

class DisplayManager {
private:
    ILI9488Driver driver;
    Canvas canvas;
    StateMachine::State _lastState; 
    struct NumberWidget {
        int x, y;          // where it draws
        int lastValue;     // what is on the glass now
        bool onScreen;     // false after a repaint → must draw
    };

    NumberWidget _freqWidget;   // typo = compile error, no lookup cost
    NumberWidget _ampWidget;    // typo = compile error, no lookup cost
    bool _needsRepaint;
public:
    DisplayManager();
    bool begin();
    void update(const StateMachine& stateMachine);
    void renderMuted();
    void renderMenu(const Menu& menu);
    void renderPlaying(int selectedMode, int frequency, int amplitude);
};

#endif