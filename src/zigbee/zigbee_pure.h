#pragma once

#include <stdint.h>

namespace zigbee_pure {

constexpr uint32_t kAutoStartGraceMs = 3000;
constexpr uint32_t kAutoStartMaxWaitMs = 8000;
constexpr uint32_t kButtonPollMs = 25;
constexpr uint32_t kButtonDebounceMs = 30;
constexpr uint32_t kButtonLongPressMs = 5000;

constexpr uint8_t kLightReportOnOff = 1 << 0;
constexpr uint8_t kLightReportLevel = 1 << 1;

inline uint8_t lightReportMask(bool onChanged, bool levelChanged) {
  uint8_t mask = 0;
  if (onChanged) mask |= kLightReportOnOff;
  if (levelChanged) mask |= kLightReportLevel;
  return mask;
}

inline uint8_t scaleTo254(uint32_t numerator, uint32_t denominator) {
  if (denominator == 0) return 0;
  return (uint8_t)((numerator * 254 + denominator / 2) / denominator);
}

// Standard RGB->HSV conversion scaled to 0..254; avoids espRgbColorToHsvColor
// negative hue wrap for magenta.
inline void rgbToHueSat254(uint8_t red, uint8_t green, uint8_t blue,
                           uint8_t& hue, uint8_t& saturation) {
  const uint8_t maxChannel = red > green ? (red > blue ? red : blue)
                                         : (green > blue ? green : blue);
  const uint8_t minChannel = red < green ? (red < blue ? red : blue)
                                         : (green < blue ? green : blue);
  const uint8_t delta = maxChannel - minChannel;
  int degrees = 0;
  if (delta != 0) {
    if (maxChannel == red) {
      degrees = 60 * ((int)green - (int)blue) / (int)delta;
    } else if (maxChannel == green) {
      degrees = 120 + 60 * ((int)blue - (int)red) / (int)delta;
    } else {
      degrees = 240 + 60 * ((int)red - (int)green) / (int)delta;
    }
    if (degrees < 0) degrees += 360;
  }
  hue = scaleTo254((uint32_t)degrees, 360);
  saturation = maxChannel == 0 ? 0 : scaleTo254(delta, maxChannel);
}

inline bool shouldStartZigbeeNow(uint32_t now, uint32_t autoStartAt,
                                 bool autoStartPending, bool wifiEnabled,
                                 bool wifiConnected) {
  if (!autoStartPending) return false;
  if (!wifiEnabled) return true;
  if (now < autoStartAt) return false;  // stale now passed on first loop after setup
  // Minimum 3s grace after module setup so DHCP/association completes first
  const uint32_t elapsed = now - autoStartAt;
  if (elapsed < kAutoStartGraceMs) return false;
  if (wifiConnected) return true;
  return elapsed >= kAutoStartMaxWaitMs;
}

struct ButtonState {
  bool raw;
  bool stable;
  bool longFired;
  uint32_t rawChangedAt;
  uint32_t pressStart;
};

enum class ButtonEvent : uint8_t { None, Toggle, LongPress };

inline ButtonEvent buttonStep(ButtonState& state, bool pressed, uint32_t now) {
  if (pressed != state.raw) {
    state.raw = pressed;
    state.rawChangedAt = now;
  }
  if (state.raw != state.stable) {
    if ((uint32_t)(now - state.rawChangedAt) < kButtonDebounceMs) {
      return ButtonEvent::None;
    }
    state.stable = state.raw;
    if (state.stable) {
      state.pressStart = now;
      state.longFired = false;
    } else {
      const bool toggle = !state.longFired;
      state.longFired = false;
      if (toggle) return ButtonEvent::Toggle;
    }
  }

  if (state.stable && !state.longFired &&
      (uint32_t)(now - state.pressStart) >= kButtonLongPressMs) {
    state.longFired = true;
    return ButtonEvent::LongPress;
  }
  return ButtonEvent::None;
}

}  // namespace zigbee_pure
