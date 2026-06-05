/**
 * @file Models.hpp
 * @brief Описание основных структур данных и моделей.
 */

#ifndef MODELS_HPP
#define MODELS_HPP

#include <chrono>
#include <cmath>
#include <nlohmann/json.hpp>
#include <string>
#include <vector>

/**
 * @struct TimeSlot
 * @brief Структура, которая описывает временной интервал.
 * * Используется для анализа свободного и рабочего времени в расписании.
 */
struct TimeSlot {
  std::chrono::system_clock::time_point
      start;  ///< Точка времени начала интервала
  std::chrono::system_clock::time_point
      end;  ///< Точка времени завершения интервала

  /**
   * @brief Проверяет пересечение с другим интервалом.
   * @param other Другой временной интервал.
   * @return true если интервалы пересекаются.
   */
  bool overlapsWith(const TimeSlot& other) const {
    return start < other.end && other.start < end;
  }
};

/**
 * @enum Priority
 * @brief Приоритет задачи.
 */
enum class Priority {
  LOW,      ///< Низкий приоритет
  MEDIUM,   ///< Средний приоритет
  HIGH,     ///< Высокий приоритет
  CRITICAL  ///< Очень высокий приоритет
};

/**
 * @struct Task
 * @brief Структура задачи.
 * @details Содержит полную информацию о задаче:
 * - Уникальный идентификатор и название
 * - Метрики приоритета, сложности и длительности
 * - Тег
 * - Дедлайн
 * - Вектор зависимостей от других задач
 */
struct Task {
  int id;             ///< Уникальный идентификатор задачи (ID)
  std::string title;  ///< Название задачи
  Priority priority;  ///< Приоритет задачи (от LOW до CRITICAL)
  std::chrono::system_clock::time_point
      deadline;        ///< Дедлайн задачи (дата и время)
  int duration_hours;  ///< Длительность в часах
  int complexity;      ///< Трудоемкость задачи по шкале от 1 до 10
  std::string tag;     ///< Короткое название или тег
  bool is_done =
      false;  ///< Флаг выполнения (true - выполнена, false - в процессе)
  std::vector<int>
      dependencies;  ///< Вектор из задач, от которых задача зависит

  /**
   * @brief Проверка адекватности соответствия трудоёмкости выделенному времени.
   * Минимальное допустимое время рассчитывается по формуле 2^((complexity - 1)
   * / 2).
   * @return false если задача слишком сложная для короткого срока.
   * @return true если все ОК.
   */
  bool checkComplexityAlignment() const {
    int checkedComplexity = std::max(1, std::min(complexity, 10));
    double MinimumHours = std::pow(2.0, (checkedComplexity - 1) / 2.0);
    int minHoursRequired = static_cast<int>(std::ceil(MinimumHours));
    if (duration_hours < minHoursRequired) {
      return false;
    }
    return true;
  }

  /**
   * @brief Проверка на просрочку.
   * @return true если текущее время больше дедлайна и задача не сделана.
   * @return false если все ОК.
   */
  bool isOverdue() const {
    return !is_done && (std::chrono::system_clock::now() > deadline);
  }
};

/**
 * @struct Event
 * @brief Структура календарного события.
 * @details Содержит полную информацию о событии:
 * - Название
 * - Дата и время начала
 * - Длительность
 * - Место проведения
 */
struct Event {
  std::string title;                                 ///< Название события
  std::chrono::system_clock::time_point start_time;  ///< Дата и время начала
  int duration_hours;                                ///< Длительность в часах
  std::string location;  ///< Название места проведения
};

/**
 * @brief Перевод в JSON формат.
 * @param j JSON, куда загружается задача.
 * @param t задача, которая загружается в JSON.
 */
void to_json(nlohmann::json& j, const Task& t);

/**
 * @brief Извлечение события из JSON.
 * @param j JSON, из которого извлекается задача.
 * @param t задача, которая извлекается из JSON.
 */
void from_json(const nlohmann::json& j, Task& t);

/**
 * @brief Перевод в JSON формат.
 * @param j JSON, куда загружается событие.
 * @param e событие, которое загружается в JSON.
 */
void to_json(nlohmann::json& j, const Event& e);

/**
 * @brief Извлечение события из JSON.
 * @param j JSON, из которого извлекается событие.
 * @param e событие, которое извлекается из JSON.
 */
void from_json(const nlohmann::json& j, Event& e);

#endif  // MODELS_HPP