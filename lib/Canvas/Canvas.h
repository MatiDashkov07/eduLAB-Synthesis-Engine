#ifndef CANVAS_H
#define CANVAS_H

#include <Arduino.h>

class Canvas {
private:
    int _width;
    int _height;
    uint8_t* _pixels = nullptr;
    uint8_t* _dirty = nullptr;
    static const int TILE_SIZE = 16; // Size of each tile in pixels
    int _tileCols;
    int _tileRows;
    int _pixelsSize = (_width * _height + 3) / 4; // Each pixel is 2 bits, so we need width*height/4 bytes
    int _dirtySize = _tileCols * _tileRows;
public:
    Canvas(int width, int height);
    ~Canvas() {
        delete[] _pixels;
        delete[] _dirty;
    }
    Canvas(const Canvas&) = delete; // Disable copy constructor
    Canvas& operator=(const Canvas&) = delete; // Disable copy assignment

    bool begin();
    void setPixel(int x, int y, uint8_t color);
    void fillRect(int x, int y, int w, int h, uint8_t color);
    void clear(uint8_t color);

    bool isTileDirty(int tileX, int tileY) const;
    void clearTile(int tileX, int tileY);
    int getWidth() const { return _width; }
    int getHeight() const { return _height; }
    int getTileCols() const { return _tileCols; }
    int getTileRows() const { return _tileRows; }
    uint8_t getPixel(int x, int y) const;
};

#endif