// Counts received and lost frames using gaps in the sequence numbers.
#pragma once

#include <stdint.h>

namespace pescadito {

struct LinkWindow {
  uint16_t received = 0;
  uint16_t expected = 0;
  int8_t rssi = 0;
};

// Hearing nothing counts as 100% loss.
inline uint8_t lossPercent(uint16_t received, uint16_t expected) {
  if (received == 0 || expected == 0) return 100;
  if (received >= expected) return 0;
  return static_cast<uint8_t>((expected - received) * 100u / expected);
}

class LinkStats {
 public:
  void onFrame(uint32_t seq, int8_t rssi) {
    // A sequence that goes backwards means the central restarted.
    const bool continues = synced_ && seq > lastSeq_;
    expected_ += continues ? seq - lastSeq_ : 1;
    received_++;
    rssiSum_ += rssi;
    lastSeq_ = seq;
    synced_ = true;
  }

  // Returns the totals since the previous call and starts a new window.
  LinkWindow take() {
    LinkWindow window;
    if (received_ == 0) {
      // Silent windows already report 100% loss. Forget the sequence so the
      // same gap isn't charged again when the signal returns.
      synced_ = false;
    } else {
      window.received = clamp(received_);
      window.expected = clamp(expected_);
      window.rssi = static_cast<int8_t>(rssiSum_ / static_cast<int32_t>(received_));
    }
    received_ = 0;
    expected_ = 0;
    rssiSum_ = 0;
    return window;
  }

 private:
  static uint16_t clamp(uint32_t v) {
    return v > UINT16_MAX ? UINT16_MAX : static_cast<uint16_t>(v);
  }

  uint32_t received_ = 0;
  uint32_t expected_ = 0;
  int32_t rssiSum_ = 0;
  uint32_t lastSeq_ = 0;
  bool synced_ = false;
};

}  // namespace pescadito
