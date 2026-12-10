#include "HIRO_Status.h"
#include <Arduino.h>
#include <HIRO_RealTime.h>
#include <FreeRTOS.h>
#include <task.h>
#include <atomic>

namespace {
// Model TR-01-A Cortex pinout; active-HIGH button from tested sketch.
constexpr int RED_LED = 7;
constexpr int GREEN_LED = 6;
constexpr int BLUE_LED = 8;
constexpr int BUTTON_A = 1;

enum State { STANDBY, INITIALIZING, IDLE, ACTIVE, ERROR_STATE };
std::atomic<State> state{STANDBY};
std::atomic<bool> blueOff{false};
std::atomic<bool> ready{false};
// Startup is called from setup only, not concurrently.
bool startupAttempted = false;

void setRG(bool red, bool green) {
  digitalWrite(RED_LED, red ? HIGH : LOW);
  digitalWrite(GREEN_LED, green ? HIGH : LOW);
}

void statusLEDTask(void *) {
  State previous = STANDBY;
  TickType_t start = xTaskGetTickCount();
  bool blueRetired = false;

  while (true) {
    State current = state.load();
    if (current != previous) {
      start = xTaskGetTickCount();
      previous = current;
    }
    uint32_t elapsed = (xTaskGetTickCount() - start) * portTICK_PERIOD_MS;

    // Once standby ends, turn blue off and never write GP8 again.
    if (current != STANDBY && !blueRetired) {
      digitalWrite(BLUE_LED, LOW);
      blueRetired = true;
      setRG(false, true);
      blueOff.store(true);
    }

    switch (current) {
      case STANDBY:
        setRG(false, false);
        if (!blueRetired) {
          digitalWrite(BLUE_LED, (elapsed % 200 < 100) ? HIGH : LOW);
        }
        break;
      case INITIALIZING:
        // Leave the LEDs untouched while hiro.begin() configures pins.
        break;
      case IDLE:
        setRG(false, elapsed % 1000 < 100);
        break;
      case ACTIVE:
        setRG(false, true);
        break;
      case ERROR_STATE:
        setRG(elapsed % 2000 < 600 && elapsed % 200 < 100, false);
        break;
    }
    // Yield to the motion task. No busy waiting.
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

void waitForButtonA() {
  // Require a stable release before accepting a new press.
  while (true) {
    if (digitalRead(BUTTON_A) == LOW) {
      vTaskDelay(pdMS_TO_TICKS(50));
      if (digitalRead(BUTTON_A) == LOW) break;
    }
    vTaskDelay(pdMS_TO_TICKS(10));
  }
  while (true) {
    if (digitalRead(BUTTON_A) == HIGH) {
      vTaskDelay(pdMS_TO_TICKS(50));
      if (digitalRead(BUTTON_A) == HIGH) return;
    }
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}
}

bool startup_blue(HIRO &hiro) {
  if (startupAttempted) return ready.load();
  startupAttempted = true;

  // Do not call hiro.begin() or attach servos before standby ends.
  pinMode(RED_LED, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(BLUE_LED, OUTPUT);
  pinMode(BUTTON_A, INPUT_PULLDOWN);
  setRG(false, false);
  digitalWrite(BLUE_LED, LOW);

  if (xTaskCreate(statusLEDTask, "HIRO Status", 2048, nullptr, 2,
                  nullptr) != pdPASS) {
    setRG(true, false);  // Solid red fallback if task creation fails.
    state.store(ERROR_STATE);
    return false;
  }

  waitForButtonA();
  state.store(INITIALIZING);

  // Wait for the LED task to confirm its final blue-off write.
  TickType_t start = xTaskGetTickCount();
  while (!blueOff.load()) {
    if (xTaskGetTickCount() - start >= pdMS_TO_TICKS(1000)) {
      state.store(ERROR_STATE);
      return false;
    }
    vTaskDelay(pdMS_TO_TICKS(10));
  }

  hiro.begin();
  setRG(false, true);
  start = xTaskGetTickCount();
  while (!neutralStanceRT(hiro)) {
    if (xTaskGetTickCount() - start >= pdMS_TO_TICKS(10000)) {
      state.store(ERROR_STATE);
      return false;
    }
    vTaskDelay(pdMS_TO_TICKS(10));
  }

  state.store(IDLE);
  ready.store(true);
  return true;
}

void idle_green() {
  if (ready.load()) state.store(IDLE);
}

void active_green() {
  if (ready.load()) state.store(ACTIVE);
}

void error_red() {
  if (ready.load()) state.store(ERROR_STATE);
}
