#include "DisplayManager.h"
#include "StateMachine.h"
#include "Menu.h"
#include "../../include/Pins.h"
//constructor
DisplayManager::DisplayManager() : driver(SPI, ILI9488_TFT_CS_PIN, ILI9488_TFT_DC_PIN, ILI9488_TFT_RST_PIN), canvas(480, 320) {
    // Initialize widgets map with widget names and their corresponding IDs
    _freqWidget.x = 220;
    _freqWidget.y = 1;
    _freqWidget.lastValue = 0;
    _freqWidget.onScreen = false;

    _ampWidget.x = 50;
    _ampWidget.y = 1;
    _ampWidget.lastValue = 0;
    _ampWidget.onScreen = false;

    _lastState = StateMachine::MUTE; // Initialize _lastState to an empty string
}

bool DisplayManager::begin() {
    return canvas.begin() && driver.begin();
}

void DisplayManager::update(const StateMachine& stateMachine) {
    StateMachine::State currentState = stateMachine.getState();
    if (_needsRepaint || currentState != _lastState) {
        if (currentState == StateMachine::MUTE) {
            renderMuted();
            canvas.fillScreen(0); // Clear the canvas to black when muted
            _needsRepaint = false;
        } else if (currentState == StateMachine::MENU) {
            renderMenu(stateMachine.getMenu());
            canvas.fillScreen(0); // Clear the canvas to black when in menu
            _needsRepaint = false;
        } else if (currentState == StateMachine::PLAYING) {
            renderPlaying(stateMachine.getMenu().getSelectedMode(), _freqWidget.lastValue, _ampWidget.lastValue);
            canvas.fillScreen(0); // Clear the canvas to black when playing
            _needsRepaint = false;
        }
        _lastState = currentState;
    }
    driver.flush(canvas);
}

void DisplayManager::renderMuted() {
    Serial.println("Rendering Mute Screen");
}

void DisplayManager::renderMenu(const Menu& menu) {
    Serial.println("Rendering Menu Screen");
}

void DisplayManager::renderPlaying(int selectedMode, int frequency, int amplitude) {
    Serial.printf("Rendering Playing Screen: Mode=%d, Frequency=%d, Amplitude=%d\n", selectedMode, frequency, amplitude);
}