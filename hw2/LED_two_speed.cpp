#include <iostream>
#include <unistd.h>
#include "GPIO.h"

using namespace exploringBB;
using namespace std;

int main() {
    GPIO led("gpiochip0", 15);        // LED output (e.g., P8_15)
    GPIO buttonSlow("gpiochip0", 12); // Button 1 for slow blink (e.g., P8_12)
    GPIO buttonFast("gpiochip0", 13); // Button 2 for fast blink (e.g., P8_11)

    led.setDirection(OUTPUT);
    buttonSlow.setDirection(INPUT);
    buttonFast.setDirection(INPUT);

    int mode = 0;  // 0 = off, 1 = slow, 2 = fast
    const int slowDelay = 1000000;  // 1.0 seconds
    const int fastDelay = 100000;   // 0.1 seconds

    cout << "Two-Speed LED Blinker Running..." << endl;
    cout << "Press Button 1 for slow blink, Button 2 for fast blink." << endl;

    while (true) {
        if (buttonSlow.getValue() == LOW) {
            mode = 1;
            cout << "Mode: Slow Blink" << endl;
            usleep(100000);
        }
        if (buttonFast.getValue() == LOW) {
            mode = 2;
            cout << "Mode: Fast Blink" << endl;
            usleep(100000);
        }

        if (mode == 0) {
            led.setValue(LOW);
        }
        else if (mode == 1) {
            led.setValue(HIGH);
            usleep(slowDelay);
            led.setValue(LOW);
            usleep(slowDelay);
        }
        else if (mode == 2) {
            led.setValue(HIGH);
            usleep(fastDelay);
            led.setValue(LOW);
            usleep(fastDelay);
        }
    }

    return 0;
}
