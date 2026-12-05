#ifndef CANVAS_H
#define CANVAS_H

#include <Arduino.h>
#include <Adafruit_GFX.h>

class Canvas : public Adafruit_GFX {
private:
    uint8_t* _pixels = nullptr;
    uint8_t* _dirty = nullptr;
    int _tileCols;
    int _tileRows;
    int _pixelsSize; // Set in the constructor body: depends on WIDTH and HEIGHT
    int _dirtySize;  // Set in the constructor body: depends on _tileCols/_tileRows
public:
     static const int TILE_SIZE = 16; // Size of each tile in pixels

    Canvas(int width, int height);
    ~Canvas() {
        delete[] _pixels;
        delete[] _dirty;
    }
    Canvas(const Canvas&) = delete; // Disable copy constructor
    Canvas& operator=(const Canvas&) = delete; // Disable copy assignment

    bool begin();
    void setPixel(int x, int y, uint16_t color);
    void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) override;
    void drawPixel(int16_t x, int16_t y, uint16_t color) override {
        setPixel(x, y, color);
    }
    void setRotation(uint8_t r) override {} //the canvas never rotates; the driver owns orientation.

    bool isTileDirty(int tileX, int tileY) const;
    void clearTile(int tileX, int tileY);
    int getWidth() const { return WIDTH; }
    int getHeight() const { return HEIGHT; }
    int getTileCols() const { return _tileCols; }
    int getTileRows() const { return _tileRows; }
    uint8_t getPixel(int x, int y) const;
};

#endif