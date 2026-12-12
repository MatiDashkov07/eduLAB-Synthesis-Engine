#include "ILI9488Driver.h"
#include <stdexcept>

ILI9488Driver::ILI9488Driver(SPIClass& spi, uint8_t csPin, uint8_t dcPin, uint8_t rstPin) : _display(&spi, csPin, dcPin, rstPin) {
    // The ILI9488_t3 constructor takes the SPI object and pin numbers, and returns a reference to the display object.
    
}

bool ILI9488Driver::begin() {
    _display.begin(30000000);

    uint8_t diag = _display.readcommand8(ILI9488_RDSELFDIAG);

    if (diag == 0x00 || diag == 0xFF || diag == 0x80 || diag == 0x40 || diag == 0x01 || diag == 0xC1) {
        return false; // Display not responding correctly
    }

    _display.setRotation(1); // Landscape; begin() resets rotation to portrait

    // begin() reconfigures the SPI pads, so the breadboard drive-strength fix must follow it.
    // (Duplicated from DisplayManager::begin() while both exist: only one of them may run.)
    IOMUXC_SW_PAD_CTL_PAD_GPIO_B0_03 = (IOMUXC_SW_PAD_CTL_PAD_GPIO_B0_03 & ~IOMUXC_PAD_DSE(7)) | IOMUXC_PAD_DSE(1); // SCK
    IOMUXC_SW_PAD_CTL_PAD_GPIO_B0_02 = (IOMUXC_SW_PAD_CTL_PAD_GPIO_B0_02 & ~IOMUXC_PAD_DSE(7)) | IOMUXC_PAD_DSE(1); // MOSI

    // With the frame buffer on, writeRect only copies into RAM and nothing reaches the panel.
    _display.useFrameBuffer(false);
    return true;
}

void ILI9488Driver::flush(Canvas& canvas) {
    for (int tileY = 0; tileY < canvas.getTileRows(); ++tileY) {
        for (int tileX = 0; tileX < canvas.getTileCols(); ++tileX) {
            if (!canvas.isTileDirty(tileX, tileY)) continue;

            int x0 = tileX * Canvas::TILE_SIZE;
            int y0 = tileY * Canvas::TILE_SIZE;
            int w = min(Canvas::TILE_SIZE, canvas.getWidth() - x0);
            int h = min(Canvas::TILE_SIZE, canvas.getHeight() - y0);

            // Gather + palette lookup. Stride is w, not TILE_SIZE, so edge tiles stay in bounds.
            for (int dy = 0; dy < h; ++dy) {
                for (int dx = 0; dx < w; ++dx) {
                    _tileBuf[dy * w + dx] = _palette[canvas.getPixel(x0 + dx, y0 + dy)];
                }
            }

            _display.writeRect(x0, y0, w, h, _tileBuf); // Blocks until the SPI transfer completes
            canvas.clearTile(tileX, tileY);
        }
    }
}
