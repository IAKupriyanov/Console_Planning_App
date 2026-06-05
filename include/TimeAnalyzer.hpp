/**
 * @file TimeAnalyzer.hpp
 * @brief Утилитарный класс для анализа временных интервалов и поиска свободных
 * окон.
 */

#ifndef TIME_ANALYZER_HPP
#define TIME_ANALYZER_HPP

#include <algorithm>
#include <chrono>
#include <vector>

#include "Models.hpp"

/**
 * @class TimeAnalyzer
 * @brief Класс-утилита для анализа расписания и поиска свободных окон.
 */
class TimeAnalyzer {
 public:
  /**
   * @brief Конструктор по умолчанию удален.
   * @details Запрещает создание экземпляров класса, так как он является
   * утилитарным.
   */
  TimeAnalyzer() = delete;

  /**
   * @brief Находит свободные слоты в заданном диапазоне.
   * @param busySlots Вектор уже занятых интервалов.
   * @param rangeStart Временная точка начала поиска.
   * @param rangeEnd Временная точка конца поиска.
   * @return std::vector<TimeSlot> Вектор свободных интервалов.
   */
  static std::vector<TimeSlot> findFreeSlots(
      const std::vector<TimeSlot>& busySlots,
      std::chrono::system_clock::time_point rangeStart,
      std::chrono::system_clock::time_point rangeEnd);
};

#endif  // TIME_ANALYZER_HPP