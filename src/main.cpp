#include <Arduino.h>
#include "Canvas.h" // Pulls in Adafruit_GFX.h, which must precede ILI9488_t3.h (Adafruit_GFX_Button macro clash)


#include "AudioEngine.h"
#include "Potentiometer.h"
#include  "StateMachine.h"
#include "RotaryEncoder.h"
#include "Button.h"
#include "DisplayManager.h"
#include "ILI9488Driver.h"
#include "../include/Utils.h"


// ==========================================
// HARDWARE CONFIGURATION
// ==========================================


const int I2S_BCK_PIN = 21;
const int I2S_LRCK_PIN = 20;
const int I2S_DIN_PIN = 7;
const int POT_PIN_PITCH = 14;
const int POT_PIN_AMP  = 15;
const int PIN_SW = 35;
const int PIN_CLK = 37;
const int PIN_DT = 36;


// ==========================================
// OBJECT INSTANCES
// ==========================================


AudioEngine audioEngine(I2S_BCK_PIN, I2S_LRCK_PIN, I2S_DIN_PIN);
Potentiometer potPitch(POT_PIN_PITCH);
Potentiometer potAmp(POT_PIN_AMP);
StateMachine stateMachine;
RotaryEncoder encoder(PIN_CLK, PIN_DT);
Button button(PIN_SW);
// DisplayManager displayManager; // TEMP: out of the Canvas -> Driver test
ILI9488_t3 tft(&SPI, 10, 9, 8); // TEMP: same pins as DisplayManager (CS=10, DC=9, RST=8)
ILI9488Driver driver(tft);
Canvas canvas(480, 320); // 480x320 pixel canvas

static void runGfxTest(); // TEMP: defined below loop()


// ==========================================
// SETUP
// ==========================================


void setup() {
    Serial.begin(115200);

    delay(2000);

    if (CrashReport) {
        Serial.print(CrashReport);
        delay(5000);
    }


    audioEngine.begin();
    audioEngine.setMasterVolume(1.0f);
    audioEngine.noteOn(0, 440.0f, 1.0f);

    analogReadResolution(12);

    // displayManager.begin(); // TEMP: driver owns the panel for this test
    driver.begin();
    potPitch.begin();
    potAmp.begin();
    encoder.begin();
    button.begin();

    if (!canvas.begin()) {
        while (true) {
            if (Serial) {
                Serial.println("Failed to initialize canvas");
            }
            delay(1000);
        }
    }

    runGfxTest();
}


// ==========================================
// TEMP: Adafruit_GFX -> Canvas -> Driver test
// ==========================================

static int countDirtyTiles() {
    int n = 0;
    for (int ty = 0; ty < canvas.getTileRows(); ++ty)
        for (int tx = 0; tx < canvas.getTileCols(); ++tx)
            if (canvas.isTileDirty(tx, ty)) ++n;
    return n;
}

static void check(const char* name, bool ok) {
    Serial.printf("  [%s] %s\n", ok ? "PASS" : "FAIL", name);
}

static void runGfxTest() {
    const int TX = 32, TY = 160; // Tile-aligned text origin: one tile row tall at size 2

    // begin() marks every tile dirty; flush that first so A only sees what GFX drew.
    driver.flush(canvas);
    check("startup flush leaves no dirty tiles", countDirtyTiles() == 0);

    // ---- A: GFX drawing ----
    canvas.drawLine(8, 8, 120, 70, 2);  // Crosses several tiles diagonally
    canvas.setCursor(TX, TY);
    canvas.setTextColor(1);
    canvas.setTextSize(2);
    canvas.print("eduLAB");

    int dirtyA = countDirtyTiles();
    uint32_t t = micros();
    driver.flush(canvas);
    uint32_t usA = micros() - t;
    Serial.printf("A (line + text):   %2d dirty tiles, %6lu us\n", dirtyA, usA);
    check("drawLine endpoints are set",    canvas.getPixel(8, 8) == 2 && canvas.getPixel(120, 70) == 2);
    check("drawLine marked tiles dirty",   dirtyA > 0);
    check("text size 2 advances cursor 72 px", canvas.getCursorX() == TX + 6 * 6 * 2);
    check("flush cleared all dirty tiles", countDirtyTiles() == 0);

    // ---- B: nothing changed ----
    int dirtyB = countDirtyTiles();
    t = micros();
    driver.flush(canvas);
    uint32_t usB = micros() - t;
    Serial.printf("B (no change):     %2d dirty tiles, %6lu us\n", dirtyB, usB);
    check("no tiles dirty", dirtyB == 0);

    // ---- C: change the last character ----
    // Background colour 0 so the 'B' cells are erased, not OR'd with the 'X'.
    // The identical "eduLA" pixels hit setPixel's no-change early return and mark nothing.
    canvas.setCursor(TX, TY);
    canvas.setTextColor(1, 0);
    canvas.print("eduLAX");

    int dirtyC = countDirtyTiles();
    t = micros();
    driver.flush(canvas);
    uint32_t usC = micros() - t;
    Serial.printf("C (B -> X):        %2d dirty tiles, %6lu us\n", dirtyC, usC);
    // The last glyph spans x = 92..103, which falls in tiles 5 and 6 of row 10.
    check("only the changed glyph's tiles are dirty", dirtyC >= 1 && dirtyC <= 2);
    check("C is faster than A", usC < usA);
}


// ==========================================
// MAIN LOOP
// ==========================================


void loop() {        
    // 1. UPDATE INPUTS
    button.update();
    potPitch.update();
    potAmp.update();
    
    // 2. HANDLE BUTTON EVENTS
    if (button.wasLongPressed()) {
        Serial.println("LONG PRESS DETECTED");
        stateMachine.onButtonLongPress();
        Serial.printf("State after: %d\n", stateMachine.getState());
        audioEngine.playFeedbackTone(500, 100);
    }
    
    if (button.wasShortPressed()) {
        Serial.println("SHORT PRESS DETECTED");
        stateMachine.onButtonShortPress();
        
        // Mute/Unmute gets a distinctive "double beep"
        if (stateMachine.getState() == StateMachine::MUTE) {
            // Entering mute: LOW tone, longer
            audioEngine.playFeedbackTone(300, 150);  // 150ms, low pitch
        } else {
            // Exiting mute: HIGH tone, longer  
            audioEngine.playFeedbackTone(1500, 150);  // 150ms, high pitch
        }
    }
    
    // 3. HANDLE ENCODER MOVEMENT
    int direction = encoder.getDirection();
    if (direction != 0) {
        stateMachine.onEncoderMoved(direction);
    }
    
    // 4. UPDATE STATE MACHINE (timeout check)
    stateMachine.update();

    // 5. UPDATE AUDIO ENGINE with latest state and potentiometer values
    audioEngine.update(stateMachine, potPitch, potAmp);

    int maxFreq = 20000;
    float currentFrequency = mapLogarithmicAsymmetric(potPitch.getValue(), 20.0f, maxFreq);
    
    // 6. UPDATE DISPLAY
    // displayManager.update(stateMachine, (int)currentFrequency); // TEMP: out of the test

    delay(10); // Small delay to prevent overwhelming the CPU with state updates
}
