#include<iostream>
#include<fstream>
#include<string>
#include<sstream>
#include"LED.h"
#include<unistd.h>

using namespace std;
using namespace exploringBB;

int main(int argc, char* argv[]) {
    if (argc != 2) {
        cout << "Usage: runLEDs <direction>" << endl;
        cout << "Example: runLEDs L2R" << endl;
        cout << "         runLEDs R2L" << endl;
        return 1;
    }

    string direction = argv[1];
    LED leds[4] = { LED(0), LED(1), LED(2), LED(3) };

    cout << "Starting running LED sequence (" << direction << ")..." << endl;

    while (true) {
        if (direction == "L2R") {
            for (int i = 0; i < 4; i++) {
                leds[i].turnOn();
                usleep(100000);
                leds[i].turnOff();
            }
        }
        else if (direction == "R2L") {
            for (int i = 3; i >= 0; i--) {
                leds[i].turnOn();
                usleep(100000);
                leds[i].turnOff();
            }
        }
        else {
            cerr << "Invalid direction. Use L2R or R2L." << endl;
            return 1;
        }
    }

    return 0;
}
