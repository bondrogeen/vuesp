#pragma once

#include <stdint.h>

static constexpr uint32_t GPIO_DEBOUNCE_MS = 20;

inline bool gpioDeadlineReached(uint32_t now, uint32_t deadline) {
  return (int32_t)(now - deadline) >= 0;
}

struct IGpioDebounce {
  bool isPending;
  uint32_t deadline;

  bool sample(bool isEnabled, uint8_t accepted, uint8_t sampled, uint32_t now) {
    if (sampled == accepted) {
      isPending = false;
      return false;
    }
    if (!isEnabled || (isPending && gpioDeadlineReached(now, deadline))) {
      isPending = false;
      return true;
    }
    if (!isPending) {
      isPending = true;
      deadline = now + GPIO_DEBOUNCE_MS;
    }
    return false;
  }
};
