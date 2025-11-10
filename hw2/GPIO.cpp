#include "GPIO.h"

#include <stdexcept>
#include <cerrno>
#include <cstring>
#include <unistd.h>   // usleep

namespace {

// map our enums to libgpiod request types
int to_request_type(exploringBB::GPIO_DIRECTION dir, exploringBB::GPIO_EDGE edge) {
    using namespace exploringBB;
    if (dir == OUTPUT) return GPIOD_LINE_REQUEST_DIRECTION_OUTPUT;
    switch (edge) {
        case RISING:  return GPIOD_LINE_REQUEST_EVENT_RISING_EDGE;
        case FALLING: return GPIOD_LINE_REQUEST_EVENT_FALLING_EDGE;
        case BOTH:    return GPIOD_LINE_REQUEST_EVENT_BOTH_EDGES;
        case NONE:
        default:      return GPIOD_LINE_REQUEST_DIRECTION_INPUT;
    }
}

} // anonymous namespace

namespace exploringBB {

void* GPIO::blinkTrampoline(void* self) {
    GPIO* gpio = static_cast<GPIO*>(self);
    gpio->setDirection(OUTPUT);
    GPIO_VALUE state = LOW;

    while (gpio->blinkRunning) {
        state = (state == LOW) ? HIGH : LOW;
        gpio->setValue(state);
        // 50% duty
        usleep(gpio->blinkPeriod * 1000 / 2);
    }
    // ensure off on exit
    gpio->setValue(LOW);
    return nullptr;
}

GPIO::GPIO(const std::string& chip_name, int line_offset)
    : chip_name_(chip_name), line_offset_(line_offset) {

    chip_ = gpiod_chip_open_by_name(chip_name_.c_str());
    if (!chip_) throw std::runtime_error("gpiod_chip_open_by_name failed");

    line_ = gpiod_chip_get_line(chip_, line_offset_);
    if (!line_) {
        gpiod_chip_close(chip_);
        throw std::runtime_error("gpiod_chip_get_line failed");
    }

    if (reRequest() < 0) {
        gpiod_chip_close(chip_);
        throw std::runtime_error("initial line request failed");
    }
}

GPIO::~GPIO() {
    blinkStop(); // stop background blinker if running
    if (line_) gpiod_line_release(line_);
    if (chip_) gpiod_chip_close(chip_);
}

int GPIO::reRequest() {
    if (!chip_) return -1;

    if (line_) gpiod_line_release(line_);
    line_ = gpiod_chip_get_line(chip_, line_offset_);
    if (!line_) return -1;

    gpiod_line_request_config cfg{};
    cfg.consumer     = "gpio_cpp";
    cfg.request_type = to_request_type(dir_, edge_);
    cfg.flags        = 0;

    if (dir_ == OUTPUT) {
        // start low; caan call HIGH immediately
        return gpiod_line_request_output(line_, cfg.consumer, 0);
    } else {
        return gpiod_line_request(line_, &cfg, 0);
    }
}

// ---------- basic I/O ----------
int GPIO::setDirection(GPIO_DIRECTION dir) {
    if (dir_ == dir) return 0;
    dir_ = dir;
    return reRequest();
}

int GPIO::setValue(GPIO_VALUE v) {
    if (dir_ != OUTPUT) {
        dir_ = OUTPUT;
        if (reRequest() < 0) return -1;
    }
    return gpiod_line_set_value(line_, (v == HIGH) ? 1 : 0);
}

GPIO_VALUE GPIO::getValue() const {
    int val = gpiod_line_get_value(line_);
    if (val < 0) return LOW;
    return val ? HIGH : LOW;
}

// ---------- edges / wait ----------
int GPIO::setEdgeType(GPIO_EDGE e) {
    edge_ = e;
    if (dir_ != INPUT) dir_ = INPUT;
    return reRequest();
}

int GPIO::waitForEdge(int timeout_ms) {
    if (dir_ != INPUT) return -1;
    if (edge_ == NONE)  return -1;

    struct timespec to{};
    struct timespec* pto = nullptr;
    if (timeout_ms >= 0) {
        to.tv_sec  = timeout_ms / 1000;
        to.tv_nsec = (timeout_ms % 1000) * 1000000L;
        pto = &to;
    }

    int r = gpiod_line_event_wait(line_, pto);
    if (r <= 0) return r; // 0 timeout, -1 error

    gpiod_line_event ev{};
    if (gpiod_line_event_read(line_, &ev) < 0) return -1;
    return 0; // got an edge
}

// ---------- blink helpers ----------
int GPIO::blinkStart(int period_ms) {
    blinkStop(); // if already running, stop then restart

    blinkPeriod  = (period_ms > 0) ? period_ms : 500;
    blinkRunning = true;

    if (pthread_create(&blinkThread, nullptr, &GPIO::blinkTrampoline, this)) {
        perror("GPIO: pthread_create blink failed");
        blinkRunning = false;
        return -1;
    }
    return 0;
}

void GPIO::blinkStop() {
    if (!blinkRunning) return;
    blinkRunning = false;
    pthread_join(blinkThread, nullptr);
}

} // namespace exploringBB
