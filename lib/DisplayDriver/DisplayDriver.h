#ifndef DISPLAY_DRIVER_H
#define DISPLAY_DRIVER_H
#include "Canvas.h"
class DisplayDriver {
public:
    virtual bool begin() = 0;
    virtual void flush(Canvas& canvas) = 0; // Non-const: clears the canvas's dirty flags
    virtual ~DisplayDriver() = default;
};

#endif