#ifndef GPIO_H_
#define GPIO_H_

#include <string>
#include <gpiod.h>
#include <pthread.h>

namespace exploringBB {

enum GPIO_DIRECTION { INPUT, OUTPUT };
enum GPIO_VALUE     { LOW = 0, HIGH = 1 };
enum GPIO_EDGE      { NONE, RISING, FALLING, BOTH };

class GPIO {
public:
    // chip_name: "gpiochip0" etc., line_offset: 0..31, etc
    GPIO(const std::string& chip_name, int line_offset);
    ~GPIO();

    int setDirection(GPIO_DIRECTION dir);
    GPIO_DIRECTION getDirection() const { return dir_; }

    int setValue(GPIO_VALUE v);
    GPIO_VALUE getValue() const;

    int setEdgeType(GPIO_EDGE e);
    GPIO_EDGE getEdgeType() const { return edge_; }

    // blocking; timeout_ms < 0 means wait forever; returns 0 on edge, 0 on timeout, -1 on error
    int waitForEdge(int timeout_ms = -1);

    // 50% duty blinker
    int  blinkStart(int period_ms);
    void blinkStop();

    int number() const { return line_offset_; }
    const std::string& chipName() const { return chip_name_; }

private:
    int reRequest();

    std::string   chip_name_;
    int           line_offset_;
    GPIO_DIRECTION dir_  = INPUT;
    GPIO_EDGE      edge_ = NONE;

    gpiod_chip* chip_ = nullptr;
    gpiod_line* line_ = nullptr;

    // blinking
    bool       blinkRunning = false;
    pthread_t  blinkThread{};
    int        blinkPeriod = 500; // ms

    static void* blinkTrampoline(void* self);
};

} // namespace exploringBB

#endif // GPIO_H_
