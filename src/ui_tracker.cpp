#include "ui_tracker.h"
#include <string.h>

bool UiTracker::isBreak(UiPhase p) {
  return p == UiPhase::ShortBreak || p == UiPhase::LongBreak;
}

UiChange UiTracker::update(const SelfView &v) {
  UiChange c;
  const bool first = !hasPrev_;
  if (first) {
    hasPrev_ = true;
    c.stateChanged = true; // snapshot pertama: gambar layar, tanpa bunyi
  } else if (v.phase != phase_) {
    c.stateChanged = true;
    if (phase_ == UiPhase::Focus && isBreak(v.phase)) {
      completed_++;
      c.beep = Beep::FocusDone;
    } else if (isBreak(phase_) && v.phase == UiPhase::Focus) {
      c.beep = Beep::BreakDone;
    }
  }
  if (v.phase == UiPhase::Idle)
    completed_ = 0;

  const bool roomDiff = strncmp(room_, v.room, kUiRoomLen) != 0;
  const bool nameDiff = strncmp(name_, v.name, kUiNameLen) != 0;
  const bool previewDiff =
      strncmp(previewRoom_, v.previewRoom, kUiRoomLen) != 0;
  if (roomDiff || nameDiff || previewDiff) {
    c.otherChanged = true;
    c.roomChanged = roomDiff && !first;
    strncpy(name_, v.name, kUiNameLen - 1);
    strncpy(room_, v.room, kUiRoomLen - 1);
    strncpy(previewRoom_, v.previewRoom, kUiRoomLen - 1);
  }
  phase_ = v.phase;
  return c;
}

uint8_t UiTracker::sessionNumber() const {
  if (phase_ == UiPhase::Idle)
    return 0;
  if (isBreak(phase_))
    return completed_ == 0
               ? 1
               : static_cast<uint8_t>((completed_ - 1) % perLong_ + 1);
  return static_cast<uint8_t>(completed_ % perLong_ + 1);
}
