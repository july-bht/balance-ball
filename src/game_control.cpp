#include "game_control.hpp"
#include "bitmaps.hpp"
#include "broker.hpp"
#include "display.hpp"
#include "game_state.hpp"
#include "message.hpp"
#include <iostream>
#include <thread>

// Added includes
#include <algorithm> // For std::clamp
#include <cmath>     // For std::abs
#include <mutex>     // For std::mutex and std::lock_guard

static const int ballCenterPosX = 64;
static const int ballCenterPosY = 16;

GameControl::GameControl(Display &display) : display(&display) {
  gameState.ball_x = ballCenterPosX;
  gameState.ball_y = ballCenterPosY;
  gameState.score = 0;
  display.drawDisplay(gameState);
}

void GameControl::handleAccelerometer(const std::string &data) {
  const int speed = 12; // Speed of the ball movement (2 = too is slow, 8 = fast)
  const double hys = 0.2; // Hysteresis threshold
  double x, y, z;
  bool outside;
  GameState localGameState;

  // Decode the message data
  Message::decodeAccelerometerData(data, &x, &y, &z);
  {
    // Lock gameState for thread safety
    std::lock_guard<std::mutex> lock(gameStateMutex);

    // Accelerometer data:
    // y > hys: ball_x -= speed (left)
    // y < -hys: ball_x += speed (right)
    // x > hys: ball_y -= speed (up)
    // x < -hys: ball_y += speed (down)
    // |x| < hys and |y| < hys: no change (no score)

    // Update ball position based on accelerometer data
    if (y > hys) {
      gameState.ball_x -= (int)(y * speed); // Move left
    } else if (y < -hys) {
      gameState.ball_x += (int)(-y * speed); // Move right
    }
    if (x > hys) {
      gameState.ball_y -= (int)(x * speed); // Move up
    } else if (x < -hys) {
      gameState.ball_y += (int)(-x * speed); // Move down
    }

    // Keep the 8x8 ball in the 128x32 screen (clamping the ball position to stay within the screen boundaries)
    gameState.ball_x = std::clamp(gameState.ball_x, 0, 120); // 128 - 8 = 120
    gameState.ball_y = std::clamp(gameState.ball_y, 0, 24);  // 32 - 8 = 24

    // At the edge (outside the screen)
    outside = gameState.ball_x <= 0 || gameState.ball_x >= 120 || gameState.ball_y <= 0 || gameState.ball_y >= 24;

    // Update the score (only if the ball is not outside the screen and the accelerometer data exceeds hys)
    if (!outside && (std::abs(x) > hys || std::abs(y) > hys)) {
      gameState.score += (std::abs(x) + std::abs(y)) * 100; // Increase score based on accelerometer data
    }

    // Copy the updated game state into local variable
    localGameState = gameState;
  }
  // Draw the display with the updated game state
  display->drawDisplay(localGameState);

  // Publish the boundary message after unlocking the mutex to avoid deadlocks
  auto msg = std::make_unique<Message>("boundary", outside ? "1" : "0");
  Broker::getInstance().publish(std::move(msg));
}

void GameControl::handleButton(const std::string &data) {
  int gpio, value;          // Local variables to hold the decoded button data
  GameState localGameState; // Local variable to hold the game state for display

  Message::decodeButtonData(data, &gpio, &value);
  if (value == 0) {
    std::cout << "RESET" << std::endl;
    {
      // Lock gameState for thread safety
      std::lock_guard<std::mutex> lock(gameStateMutex);

      // Center the ball
      gameState.ball_x = ballCenterPosX;
      gameState.ball_y = ballCenterPosY;

      // Reset the score
      gameState.score = 0;

      // Copy the updated game state for display
      localGameState = gameState;
    }
    // Draw the display with the updated game state
    display->drawDisplay(localGameState);
  }
}

// Handle boundary message to decrease score if the ball is outside the screen
void GameControl::handleBoundary(const std::string &data) {
  // Subtract score by 1000 if the data value is "1"
  if (data.compare("1") == 0) { // .compare returns 0 if the strings are equal

    // Locking when modifying the games state
    std::lock_guard<std::mutex> lock(gameStateMutex); 
    gameState.score -= 1000; // Decrease score by 1000
  }
}

void GameControl::onMessage(const Message &msg) {

  // Handle messages based on their topic
  if (msg.topic.compare("btn") == 0)
    handleButton(msg.data);
  else if (msg.topic.compare("accl") == 0)
    handleAccelerometer(msg.data);
  else if (msg.topic.compare("boundary") == 0) {
    handleBoundary(msg.data);
  }
}
