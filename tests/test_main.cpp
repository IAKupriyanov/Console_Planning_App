#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include "Models.hpp"
#include "ScheduleManager.hpp"
#include "TimeAnalyzer.hpp"

TEST_CASE("Тест адекватности задачи") {
  Task t;

  t.complexity = 4;
  t.duration_hours = 2;
  CHECK(t.checkComplexityAlignment() == false);
  t.complexity = 4;
  t.duration_hours = 3;
  CHECK(t.checkComplexityAlignment() == true);

  t.complexity = 8;
  t.duration_hours = 11;
  CHECK(t.checkComplexityAlignment() == false);
  t.complexity = 8;
  t.duration_hours = 12;
  CHECK(t.checkComplexityAlignment() == true);

  t.complexity = 10;
  t.duration_hours = 22;
  CHECK(t.checkComplexityAlignment() == false);
  t.complexity = 10;
  t.duration_hours = 23;
  CHECK(t.checkComplexityAlignment() == true);

  t.complexity = 1;
  t.duration_hours = 1;
  CHECK(t.checkComplexityAlignment() == true);
}
TEST_CASE("Тест просроченности") {
  Task t;
  t.is_done = false;

  t.deadline = std::chrono::system_clock::now() - std::chrono::hours(6);
  CHECK(t.isOverdue() == true);

  t.deadline = std::chrono::system_clock::now() - std::chrono::hours(1);
  CHECK(t.isOverdue() == true);

  t.deadline = std::chrono::system_clock::now() + std::chrono::hours(6);
  CHECK(t.isOverdue() == false);

  t.deadline = std::chrono::system_clock::now() + std::chrono::hours(1);
  CHECK(t.isOverdue() == false);

  t.is_done = true;

  t.deadline = std::chrono::system_clock::now() - std::chrono::hours(6);
  CHECK(t.isOverdue() == false);

  t.deadline = std::chrono::system_clock::now() - std::chrono::hours(1);
  CHECK(t.isOverdue() == false);

  t.deadline = std::chrono::system_clock::now() - std::chrono::hours(0);
  CHECK(t.isOverdue() == false);
}
TEST_CASE("Тестирование алгоритма поиска свободных временных окон") {
  auto now = std::chrono::system_clock::now();
  auto boundaryEnd = now + std::chrono::hours(11);

  std::vector<TimeSlot> BusyList;
  auto freeSlots = TimeAnalyzer::findFreeSlots(BusyList, now, boundaryEnd);

  REQUIRE(freeSlots.size() == 1);
  CHECK(freeSlots[0].start == now);
  CHECK(freeSlots[0].end == boundaryEnd);

  auto busyStart = now + std::chrono::hours(2);
  auto busyEnd = now + std::chrono::hours(4);
  BusyList.push_back({busyStart, busyEnd});

  auto freeSlotsWithMeeting =
      TimeAnalyzer::findFreeSlots(BusyList, now, boundaryEnd);

  REQUIRE(freeSlotsWithMeeting.size() == 2);

  CHECK(freeSlotsWithMeeting[0].start == now);
  CHECK(freeSlotsWithMeeting[0].end == busyStart);

  CHECK(freeSlotsWithMeeting[1].start == busyEnd);
  CHECK(freeSlotsWithMeeting[1].end == boundaryEnd);

  BusyList.clear();
  auto busyStart1 = now + std::chrono::hours(1);
  auto busyEnd1 = now + std::chrono::hours(3);
  BusyList.push_back({busyStart1, busyEnd1});
  auto busyStart2 = now + std::chrono::hours(5);
  auto busyEnd2 = now + std::chrono::hours(8);
  BusyList.push_back({busyStart2, busyEnd2});

  freeSlotsWithMeeting =
      TimeAnalyzer::findFreeSlots(BusyList, now, boundaryEnd);

  REQUIRE(freeSlotsWithMeeting.size() == 3);

  CHECK(freeSlotsWithMeeting[0].start == now);
  CHECK(freeSlotsWithMeeting[0].end == busyStart1);

  CHECK(freeSlotsWithMeeting[1].start == busyEnd1);
  CHECK(freeSlotsWithMeeting[1].end == busyStart2);

  CHECK(freeSlotsWithMeeting[2].start == busyEnd2);
  CHECK(freeSlotsWithMeeting[2].end == boundaryEnd);
}