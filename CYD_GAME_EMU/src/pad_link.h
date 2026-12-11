#pragma once

#include <Arduino.h>

namespace pad_link_detail {

struct State {
  HardwareSerial serial{2};
  uint8_t parserState = 0;
  uint8_t candidateMask = 0;
  uint8_t currentMask = 0;
  uint32_t lastValidFrameMs = 0;
  bool hasValidFrame = false;
};

inline State& state() {
  static State instance;
  return instance;
}

}  // namespace pad_link_detail

inline void padLinkBegin() {
  auto& link = pad_link_detail::state();
  link.serial.begin(115200, SERIAL_8N1, 22, -1);
  link.parserState = 0;
  link.candidateMask = 0;
  link.currentMask = 0;
  link.lastValidFrameMs = 0;
  link.hasValidFrame = false;
}

inline uint8_t padLinkRead() {
  auto& link = pad_link_detail::state();

  for (uint8_t count = 0; count < 16 && link.serial.available() > 0; ++count) {
    const uint8_t byte = static_cast<uint8_t>(link.serial.read());

    if (link.parserState == 0) {
      if (byte == 0xA5) link.parserState = 1;
    } else if (link.parserState == 1) {
      link.candidateMask = byte;
      link.parserState = 2;
    } else if (byte == static_cast<uint8_t>(0xA5 ^ link.candidateMask)) {
      link.currentMask = link.candidateMask;
      link.lastValidFrameMs = millis();
      link.hasValidFrame = true;
      link.parserState = 0;
    } else {
      link.parserState = byte == 0xA5 ? 1 : 0;
    }
  }

  if (link.hasValidFrame &&
      static_cast<uint32_t>(millis() - link.lastValidFrameMs) > 200) {
    link.currentMask = 0;
    link.hasValidFrame = false;
  }

  return link.currentMask;
}
