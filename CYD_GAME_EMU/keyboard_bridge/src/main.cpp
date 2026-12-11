#include <Arduino.h>
#include <ESP32-USBSoftHost.hpp>

namespace {
constexpr uint8_t kUp = 1u << 0;
constexpr uint8_t kDown = 1u << 1;
constexpr uint8_t kLeft = 1u << 2;
constexpr uint8_t kRight = 1u << 3;
constexpr uint8_t kButtonA = 1u << 4;
constexpr uint8_t kButtonB = 1u << 5;
constexpr uint8_t kSelect = 1u << 6;
constexpr uint8_t kStart = 1u << 7;

constexpr uint32_t kFramePeriodMs = 20;
constexpr int kUsbDpPin = 16;
constexpr int kUsbDmPin = 17;
constexpr int kLinkTxPin = 25;

volatile uint8_t keyboardMask = 0;
uint32_t nextFrameMs = 0;

uint8_t buttonForUsage(uint8_t usage) {
  switch (usage) {
    case 82:
    case 26: return kUp;
    case 81:
    case 22: return kDown;
    case 80:
    case 4: return kLeft;
    case 79:
    case 7: return kRight;
    case 29:
    case 13: return kButtonA;
    case 27:
    case 14: return kButtonB;
    case 42:
    case 43: return kSelect;
    case 40: return kStart;
    default: return 0;
  }
}

void onKeyboardReport(uint8_t, uint8_t, uint8_t* data, uint8_t dataLen) {
  if (dataLen != 8) return;

  for (uint8_t i = 2; i < 8; ++i) {
    if (data[i] == 0x01) return;
  }

  uint8_t mask = 0;
  for (uint8_t i = 2; i < 8; ++i) {
    mask |= buttonForUsage(data[i]);
  }

  if ((mask & (kLeft | kRight)) == (kLeft | kRight)) {
    mask &= static_cast<uint8_t>(~(kLeft | kRight));
  }
  if ((mask & (kUp | kDown)) == (kUp | kDown)) {
    mask &= static_cast<uint8_t>(~(kUp | kDown));
  }

  keyboardMask = mask;
}

void onKeyboardDisconnect(uint8_t) {
  keyboardMask = 0;
}

void onKeyboardDetect(uint8_t, void*) {}
}  // namespace

void setup() {
  Serial.begin(115200);
  Serial1.begin(115200, SERIAL_8N1, -1, kLinkTxPin);

  const usb_pins_config_t usbPins = {
      kUsbDpPin, kUsbDmPin, -1, -1, -1, -1, -1, -1};

  if (!USH.init(usbPins, onKeyboardDetect, onKeyboardReport, nullptr,
                onKeyboardDisconnect)) {
    Serial.println("USB soft host init failed");
    while (true) delay(1000);
  }

  nextFrameMs = millis();
}

void loop() {
  const uint32_t now = millis();
  if (static_cast<int32_t>(now - nextFrameMs) >= 0) {
    const uint32_t periodsLate = (now - nextFrameMs) / kFramePeriodMs;
    nextFrameMs += (periodsLate + 1U) * kFramePeriodMs;

    const uint8_t mask = keyboardMask;
    const uint8_t frame[] = {0xA5, mask, static_cast<uint8_t>(0xA5 ^ mask)};
    Serial1.write(frame, sizeof(frame));
  }
}
