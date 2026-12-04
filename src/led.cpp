#include "led.hpp"
#include <fcntl.h>
#include <unistd.h>   // write(), close()
#include <cstdio>     // perror()
#include <cstdlib>    // exit()
#include <string>

// Constructor: Opens the LED device file for writing
Led::Led(std::string path_name) {
    // Open the LED device file for writing
    fd = open(path_name.c_str(), O_WRONLY);
    if (fd < 0) {
        perror("open");
        exit(EXIT_FAILURE);
    }
}

// Destructor: Closes the LED device file descriptor
Led::~Led() {
    // Close the LED device file descriptor
    close(fd);
}


// Turn on the LED by writing "1" to the device file
void Led::on() {
    // Write "1" to the LED device file to turn it on
    if (write(fd, "1", 1) < 0) {
        perror("write");
    }
}

// Handle incoming messages for the LED
void Led::onMessage(const Message &msg) {
    if (msg.topic == "boundary") {
        if (msg.data == "1") {
            on();
        } else if (msg.data == "0") {
            off();
        }
    }
}

// Turn off the LED by writing "0" to the device file
void Led::off() {
    // Write "0" to the LED device file to turn it off
    if (write(fd, "0", 1) < 0) {
        perror("write");
    }
}