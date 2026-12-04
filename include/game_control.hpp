#pragma once
#include "SSD1306_OLED.hpp"
#include "iconsumer.hpp"
#include "display.hpp"
#include "game_state.hpp"

// GameControl class handles the game logic and updates the display based on accelerometer and button inputs. It subscribes to messages from the Broker and processes them.
#include <mutex>

class GameControl : public IConsumer
{
    Display *display;
    GameState gameState;

    // Mutex to protect access to gameState
    std::mutex gameStateMutex;

    void handleAccelerometer(const std::string& data);
    void handleButton(const std::string& data);

    // Handle boundary message
    void handleBoundary(const std::string& data);

public:
    explicit GameControl(Display& display);
    void onMessage(const Message &msg) override;
};
