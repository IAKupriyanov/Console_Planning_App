#include "TimeAnalyzer.hpp"

#include <algorithm>

std::vector<TimeSlot> TimeAnalyzer::findFreeSlots(
    const std::vector<TimeSlot>& busySlots,
    std::chrono::system_clock::time_point rangeStart,
    std::chrono::system_clock::time_point rangeEnd) {
  std::vector<TimeSlot> freeSlots;

  if (rangeStart >= rangeEnd) return freeSlots;

  std::vector<TimeSlot> sortedBusy = busySlots;

  std::sort(sortedBusy.begin(), sortedBusy.end(),
            [](const TimeSlot& a, const TimeSlot& b) {
              if (a.start == b.start) return a.end < b.end;
              return a.start < b.start;
            });

  std::chrono::system_clock::time_point current = rangeStart;

  for (const auto& slot : sortedBusy) {
    if (slot.start >= rangeEnd) {
      break;
    }
    if (slot.end <= current) {
      continue;
    }

    if (slot.start > current) {
      std::chrono::system_clock::time_point windowStart =
          std::max(current, rangeStart);
      if (slot.start > windowStart) {
        freeSlots.push_back({windowStart, slot.start});
      }
    }

    current = std::max(current, slot.end);
  }

  if (current < rangeEnd) {
    freeSlots.push_back({current, rangeEnd});
  }

  return freeSlots;
}