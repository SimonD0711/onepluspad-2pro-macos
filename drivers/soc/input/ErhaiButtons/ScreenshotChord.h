// SPDX-License-Identifier: BSD-2-Clause-Patent
#pragma once
#include "HidReports.h"

namespace erhaibuttons {

// Android KeyCombinationManager.java, COMBINE_KEY_DELAY_MILLIS and shouldInterceptKeys.
constexpr uint32_t kCombineMs = 150;

struct ScreenshotChord {
  // RESIN is next to power even when the displayed orientation reverses its volume usage.
  static constexpr uint8_t near = kKeyVolumeUp, pair = kKeyPower | near;
  enum class State : uint8_t { ready, powerFirst, nearFirst, pass, consumed };
  State state = State::ready;
  uint8_t previous = 0;
  uint64_t since = 0;

  struct Step {
    uint8_t down;
    bool fire = false;
    bool tap = false;
  };

  // PowerKey already defers short presses for the policy. Only the near volume key has to wait here.
  Step update(uint8_t keys, uint64_t ms, bool enabled, bool released)
  {
    const uint8_t held = keys & pair;
    const bool fresh = !(previous & held);
    previous = held;
    if (state == State::consumed) {
      // Debounce also reports all keys up on a bus fault. Only a real release rearms the chord.
      if (!held && released) state = State::ready;
      return {uint8_t(keys & ~pair)};
    }
    const bool tap = state == State::nearFirst && !(held & near);
    if (!held) state = State::ready;
    else if (!enabled || (keys & kKeyVolumeDown)) state = State::pass;
    else if (fresh) {
      since = ms;
      state = held == near ? State::nearFirst : State::powerFirst;
    }
    // A direct switch to far is two consecutive usages, never a two-key report.
    if (tap) return {uint8_t((keys & kKeyPower) | near), false, true};
    if (state == State::ready || state == State::pass) return {keys};
    if (held == pair && ms - since <= kCombineMs) {
      state = State::consumed;
      return {0, true};
    }
    if (ms - since >= kCombineMs) state = State::pass;
    if (state == State::nearFirst) return {0};
    return {keys};
  }
};

}  // namespace erhaibuttons
