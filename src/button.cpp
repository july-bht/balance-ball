#include "button.hpp"
#include "broker.hpp"
#include <fcntl.h>
#include <iostream>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <thread>
#include <unistd.h>

Button::Button(std::string path_name, int gpio) : gpio(gpio) {
    
  // Open driver device file for reading button state
  fd = open(path_name.c_str(), O_RDONLY);
  if (fd < 0) // Error handling if the file cannot be opened
  {
    perror("open");
    exit(EXIT_FAILURE);
  }

  isActive = true;
}

Button::~Button() {
  isActive = false;

  // Close the GPIO value file descriptor
  close(fd);
}

void Button::ButtonThread() {
  while (isActive) {
    std::this_thread::sleep_for(std::chrono::milliseconds(200));

    // Read the value from the GPIO value file
    char buf[4] = {0};                          // Buffer to hold the value read from the GPIO value file
    if (pread(fd, buf, sizeof(buf) - 1, 0) > 0) // Turn the character read from the file into an integer
    {
      // Convert the character read from the file into an integer
      int value = buf[0] - '0';

      // Create a message with make_unique and publish with move
      auto msg = std::make_unique<Message>("btn", Message::encodeButtonData(gpio, value)); // Create a message with the value read from the GPIO value file

      // Publish the message using the Broker singleton instance
      Broker::getInstance().publish(std::move(msg)); // Publish the message
    }
  }
}
