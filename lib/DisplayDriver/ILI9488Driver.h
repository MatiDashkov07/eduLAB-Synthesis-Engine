#ifndef ILI9488_DRIVER_H
#define ILI9488_DRIVER_H

#include "DisplayDriver.h"
#include <ILI9488_t3.h>

class ILI9488Driver : public DisplayDriver {
public:
    explicit ILI9488Driver(SPIClass& spi, uint8_t csPin, uint8_t dcPin, uint8_t rstPin);

    void begin() override;
    void flush(Canvas& canvas) override;

private:
    ILI9488_t3* _display;

    uint16_t _palette[4] = {
        0x1105, // 0 Mirage          #16232A
        0xE77E, // 1 Wild Sand       #E4EEF0
        0xFAC0, // 2 Blaze Orange    #FF5B04
        0x028A  // 3 Deep Sea Green  #075056
    };

    // Gather buffer for one tile, packed with stride w (what writeRect expects).
    // Fixed size, so no heap traffic in flush.
    uint16_t _tileBuf[Canvas::TILE_SIZE * Canvas::TILE_SIZE];
};

#endif
