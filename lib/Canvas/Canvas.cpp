#include "Canvas.h"
#include <new>

Canvas::Canvas(int width, int height)
    : _width(width), _height(height) {
    _tileCols = (_width + TILE_SIZE - 1) / TILE_SIZE;
    _tileRows = (_height + TILE_SIZE - 1) / TILE_SIZE;
    _pixelsSize = (_width * _height + 3) / 4; // 2 bits per pixel, 4 pixels per byte
    _dirtySize = _tileCols * _tileRows;
}


bool Canvas::begin() {
    if (_pixels == nullptr) {
        _pixels = new (std::nothrow) uint8_t[_pixelsSize]; // Each pixel is 2 bits, so we need width*height/4 bytes
    }
    if (_dirty == nullptr) {
        _dirty = new (std::nothrow) uint8_t[_dirtySize];
    }

    if (!_pixels || !_dirty) {
        return false;
    }

    memset(_pixels, 0, _pixelsSize); // Initialize all pixels to 0
    memset(_dirty, 1, _dirtySize); // Initialize all dirty flags to 1
    return _pixels != nullptr && _dirty != nullptr;
}

uint8_t Canvas::getPixel(int x, int y) const {
    if (x < 0 || x >= _width || y < 0 || y >= _height) {
        return 0; // Out of bounds
    }
    
    int i = (y * _width + x);

    int byteIndex = i / 4;
    int bitOffset = (i % 4) * 2;
    return (_pixels[byteIndex] >> bitOffset) & 0x03; // Extract the 2 bits for the pixel
}

void Canvas::setPixel(int x, int y, uint8_t color) {
    if (x < 0 || x >= _width || y < 0 || y >= _height) {
        return; // Out of bounds
    }

    if (color > 3) {
        return; // Invalid color
    }

    int i = (y * _width + x);

    int byteIndex = i / 4;
    int bitOffset = (i % 4) * 2;

    uint8_t currentColor = getPixel(x, y);
    if (currentColor == color) {
        return; // No change needed
    }
    _pixels[byteIndex] &= ~(0x03 << bitOffset); // Clear the 2 bits for the pixel
    _pixels[byteIndex] |= color << bitOffset; // Set the new color
    _dirty[(y / TILE_SIZE) * _tileCols + (x / TILE_SIZE)] = 1; // Mark the tile as dirty
}


void Canvas::fillRect(int x, int y, int w, int h, uint8_t color) {
    for (int j = y; j < y + h; ++j) {
        if (j < 0 || j >= _height) continue; // Skip out of bounds rows
        for (int i = x; i < x + w; ++i) {
            if (i < 0 || i >= _width) continue; // Skip out of bounds columns
            setPixel(i, j, color);
        }
    }
}


void Canvas::clear(uint8_t color) {
    for (int j = 0; j < _height; ++j) {
        for (int i = 0; i < _width; ++i) {
            setPixel(i, j, color);
        }
    }
}


void Canvas::clearTile(int tileX, int tileY) {
    if (tileX < 0 || tileX >= _tileCols || tileY < 0 || tileY >= _tileRows) {
        return; // Out of bounds
    }
    _dirty[tileY * _tileCols + tileX] = 0; // Clear the dirty flag for the specified tile
}


bool Canvas::isTileDirty(int tileX, int tileY) const {
    if (tileX < 0 || tileX >= _tileCols || tileY < 0 || tileY >= _tileRows) {
        return false; // Out of bounds
    }
    return _dirty[tileY * _tileCols + tileX] != 0; // Return the dirty flag for the specified tile
}
