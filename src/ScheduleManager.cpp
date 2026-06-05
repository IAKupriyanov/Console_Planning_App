#include "ScheduleManager.hpp"

#include <windows.h>

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace {
constexpr std::string_view RESET = "\033[0m";
constexpr std::string_view GREEN = "\033[32m";
constexpr std::string_view BRIGHT = "\033[92m";
constexpr std::string_view RED = "\033[91m";
constexpr std::string_view YELLOW = "\033[93m";
constexpr std::string_view BLUE = "\033[36m";
}  // namespace

ScheduleManager::ScheduleManager(std::filesystem::path path)
    : dataPath(std::move(path)) {}

std::string ScheduleManager::toLower(std::string str) const {
  std::transform(str.begin(), str.end(), str.begin(), [](unsigned char c) {
    return static_cast<char>(std::tolower(c));
  });
  return str;
}

void ScheduleManager::addTask(const Task& t) {
  for (const auto& existing_task : tasks) {
    if (existing_task.id == t.id) {
      std::cout << "\033[91m Задача с ID " << t.id << " уже существует! \n"
                << RESET;
      throw std::runtime_error("Измените ID!");
    }
  }
  auto it = std::upper_bound(
      tasks.begin(), tasks.end(), t,
      [](const Task& a, const Task& b) { return a.deadline < b.deadline; });
  tasks.insert(it, t);
}

void ScheduleManager::addEvent(const Event& e) {
  for (const auto& existing_event : events) {
    if (existing_event.title == e.title) {
      std::cout << "\033[91m Событие с названием " << e.title
                << " уже есть в расписании!\n"
                << RESET;
      throw std::runtime_error("Измените название!");
    }
  }
  auto it = std::upper_bound(events.begin(), events.end(), e,
                             [](const Event& a, const Event& b) {
                               return a.start_time < b.start_time;
                             });
  events.insert(it, e);
}

void ScheduleManager::loadFromFile() {
  tasks.clear();
  events.clear();
  if (!std::filesystem::exists(dataPath)) return;

  std::ifstream file(dataPath);
  nlohmann::json j;
  try {
    file >> j;
    if (j.contains("tasks")) {
      tasks = j.at("tasks").get<std::vector<Task>>();
    }
    if (j.contains("events")) {
      for (const auto& item : j["events"]) {
        Event e;
        e.title = item.at("title").get<std::string>();
        e.start_time = std::chrono::system_clock::from_time_t(
            item.at("start").get<std::time_t>());
        e.duration_hours = item.at("duration").get<int>();
        e.location = item.at("location").get<std::string>();
        events.push_back(e);
      }
    }
  } catch (...) {
    throw std::runtime_error("Ошибка формата файла JSON");
  }
}
std::vector<Task> ScheduleManager::getFilteredTasksByPriority(
    Priority p) const {
  std::vector<Task> result;
  for (const auto& t : tasks) {
    if (t.priority == p) result.push_back(t);
  }
  return result;
}
std::vector<Task> ScheduleManager::getFilteredTasksByTag(
    const std::string& targetTag) const {
  std::vector<Task> result;
  for (const auto& t : tasks) {
    if (t.tag == targetTag) result.push_back(t);
  }
  return result;
}

std::vector<Task> ScheduleManager::getFilteredTasksByComplexity(
    int minComp, int maxComp) const {
  std::vector<Task> result;

  for (const auto& t : tasks) {
    if (t.complexity >= minComp && t.complexity <= maxComp) {
      result.push_back(t);
    }
  }
  std::sort(result.begin(), result.end(),
            [](const Task& a, const Task& b) { return a.title < b.title; });

  return result;
}

std::vector<Task> ScheduleManager::getFilteredTasksByStatus(
    int statusChoice) const {
  std::vector<Task> result;

  for (const auto& t : tasks) {
    if (statusChoice == 1) {
      if (!t.is_done && !t.isOverdue()) {
        result.push_back(t);
      }
    } else if (statusChoice == 2) {
      if (t.is_done) {
        result.push_back(t);
      }
    } else if (statusChoice == 3) {
      if (!t.is_done && t.isOverdue()) {
        result.push_back(t);
      }
    }
  }
  std::sort(result.begin(), result.end(), [](const Task& a, const Task& b) {
    return a.deadline < b.deadline;
  });

  return result;
}

std::string ScheduleManager::formatPriority(Priority p) const {
  switch (p) {
    case Priority::LOW:
      return "\033[94mLOW\033[0m";
    case Priority::MEDIUM:
      return "\033[92mMEDIUM\033[0m";
    case Priority::HIGH:
      return "\033[38;2;255;128;0mHIGH\033[0m";
    case Priority::CRITICAL:
      return "\033[5;91mCRITICAL\033[0m";
    default:
      return "UNKNOWN";
  }
}

std::string ScheduleManager::formatTimePoint(
    std::chrono::system_clock::time_point tp) const {
  std::time_t time = std::chrono::system_clock::to_time_t(tp);
  std::tm ltime;
  localtime_s(&ltime, &time);
  std::stringstream ss;
  ss << std::put_time(&ltime, "%d.%m.%Y %H:%M");
  return ss.str();
}

std::chrono::system_clock::time_point ScheduleManager::parseDateTime(
    const std::string& dateTimeStr) const {
  std::tm tm = {};
  std::stringstream ss(dateTimeStr);

  ss >> std::get_time(&tm, "%d.%m.%Y %H:%M");

  if (ss.fail()) {
    throw std::runtime_error(
        "Неверный формат даты! Используйте ДД.ММ.ГГГГ ЧЧ:ММ");
  }

  std::time_t time = std::mktime(&tm);
  if (time == -1) {
    throw std::runtime_error("Ошибка интерпретации системного времени.");
  }

  return std::chrono::system_clock::from_time_t(time);
}

void ScheduleManager::printSchedule(int daysAhead) const {
  auto now = std::chrono::system_clock::now();
  auto endPeriod = now + std::chrono::hours(daysAhead * 24);

  std::cout << BRIGHT << "\n=== РАСПИСАНИЕ НА "
            << (daysAhead == 1 ? "24 часа" : "7 дней") << " ===" << RESET
            << "\n";

  std::cout << "--- СОБЫТИЯ ---\n";
  bool hasEvents = false;
  for (const auto& e : events) {
    if (e.start_time >= now && e.start_time <= endPeriod) {
      std::cout << " • " << e.title << " | Длительность: " << e.duration_hours
                << " ч." << " | Дата: " << formatTimePoint(e.start_time)
                << " | Место: " << e.location << "\n";
      hasEvents = true;
    }
  }
  if (!hasEvents) std::cout << "   Нет запланированных событий.\n";

  std::cout << "\n--- НЕВЫПОЛНЕННЫЕ ЗАДАЧИ ---\n";
  bool hasTasks = false;
  for (const auto& t : tasks) {
    if (t.deadline >= now && t.deadline <= endPeriod && !t.is_done) {
      std::cout << " • ID:" << t.id << " -> " << t.title << " | Тег: " << t.tag
                << "| Трудоемкость: " << t.complexity
                << " | Время: " << t.duration_hours << " ч. "
                << "| Дедлайн: " << formatTimePoint(t.deadline)
                << "| Приоритет: " << formatPriority(t.priority) << RESET
                << "\n";
      hasTasks = true;
    }
  }
  if (!hasTasks) std::cout << "   Нет дедлайнов.\n";
}

void ScheduleManager::runSystemDiagnostics() const {
  auto now = std::chrono::system_clock::now();
  auto oneWeekAhead = now + std::chrono::hours(24 * 7);
  auto closeDeadline = now + std::chrono::hours(12);
  std::cout << "\n" << BRIGHT << "ВНИМАНИЕ" << RESET << "\n";
  std::cout << "--------------------------------------------------\n";

  bool alertTriggered = false;
  int tasksNextWeek = 0;
  int totalHoursNextWeek = 0;

  for (const auto& t : tasks) {
    if (t.deadline >= now && t.deadline <= oneWeekAhead) {
      tasksNextWeek++;
      if (!t.is_done) totalHoursNextWeek += t.duration_hours;
    }

    if (!t.is_done && t.deadline > now && t.deadline <= closeDeadline) {
      std::cout << "\033[5;91m[ВНИМАНИЕ]: Дедлайн задачи " << t.id << " ("
                << t.title << ") меньше чем через 12 часов!" << RESET << "\n";
      alertTriggered = true;
    }
  }

  for (const auto& e : events) {
    if (now <= e.start_time && e.start_time <= closeDeadline) {
      std::cout << "\033[5;94m[ВНИМАНИЕ]: Скоро событие " << e.title
                << " (Начнётся " << formatTimePoint(e.start_time)
                << " ) Не пропустите!" << RESET << "\n";
      alertTriggered = true;
    }
  }

  if (totalHoursNextWeek > 40) {
    std::cout << "\033[93m[ВНИМАНИЕ]: Суммарная нагрузка на 7 дней ("
              << totalHoursNextWeek << " ч.) превышает лимит в 40 ч.!" << RESET
              << "\n";
    alertTriggered = true;
  }

  if (tasksNextWeek == 0) {
    std::cout << "\033[36m[УВЕДОМЛЕНИЕ]: Грядущие 7 дней полностью свободны.\n"
              << RESET;
    alertTriggered = true;
  }

  if (!alertTriggered) {
    std::cout << GREEN << "[ОК]: Конфликтов и ошибок не обнаружено.\n" << RESET;
  }
  std::cout << "--------------------------------------------------\n";
}

void ScheduleManager::completeTask(int id) {
  for (auto& t : tasks) {
    if (t.id == id) {
      for (int depId : t.dependencies) {
        auto it =
            std::find_if(tasks.begin(), tasks.end(),
                         [depId](const Task& d) { return d.id == depId; });

        if (it != tasks.end() && !it->is_done) {
          throw std::runtime_error(
              "Нельзя выполнить задачу " + std::to_string(id) +
              ", пока не завершена задача " + std::to_string(depId));
        }
      }
      t.is_done = true;
      std::cout << GREEN << "Задача " << id << " отмечена как выполненная!"
                << RESET << "\n";
      return;
    }
  }
  throw std::runtime_error("Задача с ID " + std::to_string(id) +
                           " не найдена.");
}

void ScheduleManager::suggestFreeSlots(int duration_hours,
                                       size_t max_slots) const {
  if (duration_hours > 13) {
    std::cout << "\033[91m[ОШИБКА]: Запрошенная длительность ("
              << duration_hours
              << " ч.) превышает рамки одного рабочего дня (13 ч. с 09:00 до "
                 "22:00).\n"
              << "Разбейте задачу на несколько подзадач меньшей трудоемкости.\n"
              << RESET;
    Beep(600, 80);
    Beep(600, 80);
    Beep(600, 80);
    return;
  }
  std::vector<TimeSlot> busySlots;
  for (const auto& e : events) {
    busySlots.push_back(
        {e.start_time, e.start_time + std::chrono::hours(e.duration_hours)});
  }

  auto now = std::chrono::system_clock::now();
  auto suggestionEnd = now + std::chrono::hours(24 * 7);
  auto freeSlots = TimeAnalyzer::findFreeSlots(busySlots, now, suggestionEnd);

  std::vector<TimeSlot> validSuggestions;

  for (const auto& slot : freeSlots) {
    auto current_start = slot.start;

    while (current_start + std::chrono::hours(duration_hours) <= slot.end) {
      auto current_end = current_start + std::chrono::hours(duration_hours);

      std::time_t start_time_t =
          std::chrono::system_clock::to_time_t(current_start);
      std::time_t end_time_t =
          std::chrono::system_clock::to_time_t(current_end);

      std::tm tm_start, tm_end;
      localtime_s(&tm_start, &start_time_t);
      localtime_s(&tm_end, &end_time_t);

      if (tm_start.tm_hour >= 9 &&
          (tm_end.tm_hour < 22 ||
           (tm_end.tm_hour == 22 && tm_end.tm_min == 0)) &&
          tm_start.tm_mday == tm_end.tm_mday) {
        validSuggestions.push_back({current_start, current_end});

        current_start = current_end;
      } else {
        if (tm_start.tm_hour >= 22 || tm_start.tm_hour < 9) {
          int hours_to_add = (tm_start.tm_hour >= 22)
                                 ? (24 - tm_start.tm_hour + 9)
                                 : (9 - tm_start.tm_hour);
          current_start += std::chrono::hours(hours_to_add);
          std::time_t fix_t =
              std::chrono::system_clock::to_time_t(current_start);
          std::tm fix_tm;
          localtime_s(&fix_tm, &fix_t);
          current_start -= std::chrono::minutes(fix_tm.tm_min);
        } else {
          current_start += std::chrono::hours(1);
        }
      }

      if (validSuggestions.size() >= max_slots) break;
    }
    if (validSuggestions.size() >= max_slots) break;
  }
  if (!validSuggestions.empty()) {
    std::cout << BRIGHT
              << "\n[РЕКОМЕНДАЦИЯ]: Обнаружены свободные рабочие окна (09:00 - "
                 "22:00):\n";
    for (size_t i = 0; i < validSuggestions.size(); ++i) {
      std::time_t start_t =
          std::chrono::system_clock::to_time_t(validSuggestions[i].start);
      std::time_t end_t =
          std::chrono::system_clock::to_time_t(validSuggestions[i].end);
      std::tm tm_s, tm_e;
      localtime_s(&tm_s, &start_t);
      localtime_s(&tm_e, &end_t);

      std::cout << " \033[96mВариант " << i + 1 << ":\033[0m [ "
                << std::setfill('0') << std::setw(2) << tm_s.tm_mday << "."
                << std::setfill('0') << std::setw(2) << (tm_s.tm_mon + 1) << "."
                << (tm_s.tm_year + 1900) << " ] с " << std::setfill('0')
                << std::setw(2) << tm_s.tm_hour << ":" << std::setfill('0')
                << std::setw(2) << tm_s.tm_min << " до " << std::setfill('0')
                << std::setw(2) << tm_e.tm_hour << ":" << std::setfill('0')
                << std::setw(2) << tm_e.tm_min << "\n";
    }
    std::cout << RESET;
  } else {
    std::cout << "\033[91m[ОШИБКА]: В рабочее время (09:00-22:00) на ближайшие "
                 "7 дней свободных окон нет.\n"
              << RESET;
    Beep(600, 80);
    Beep(600, 80);
    Beep(600, 80);
  }
}

void ScheduleManager::saveToFile() const {
  nlohmann::json j;
  j["tasks"] = tasks;
  j["events"] = nlohmann::json::array();
  for (const auto& e : events) {
    j["events"].push_back(
        {{"title", e.title},
         {"start", std::chrono::system_clock::to_time_t(e.start_time)},
         {"duration", e.duration_hours},
         {"location", e.location}});
  }
  std::ofstream file(dataPath);
  if (file) file << j.dump(4);
}

bool ScheduleManager::hasCyclicDependency(int currentId, int targetId) const {
  auto it =
      std::find_if(tasks.begin(), tasks.end(),
                   [currentId](const Task& t) { return t.id == currentId; });
  if (it == tasks.end()) return false;
  for (int depId : it->dependencies) {
    if (depId == targetId) {
      return true;
    }
    if (hasCyclicDependency(depId, targetId)) {
      return true;
    }
  }

  return false;
}

void ScheduleManager::addTaskDependency(int id, int depId) {
  if (id == depId) {
    throw std::runtime_error("Задача не может зависеть от самой себя!");
  }

  auto taskIt = std::find_if(tasks.begin(), tasks.end(),
                             [id](const Task& t) { return t.id == id; });
  auto depIt = std::find_if(tasks.begin(), tasks.end(),
                            [depId](const Task& t) { return t.id == depId; });

  if (taskIt == tasks.end()) {
    throw std::runtime_error("Целевая задача с ID " + std::to_string(id) +
                             " не найдена.");
  }
  if (depIt == tasks.end()) {
    throw std::runtime_error("Родительская задача с ID " +
                             std::to_string(depId) + " не найдена.");
  }

  auto& dVec = taskIt->dependencies;
  if (std::find(dVec.begin(), dVec.end(), depId) != dVec.end()) {
    throw std::runtime_error("Эта зависимость уже установлена!");
  }

  if (hasCyclicDependency(depId, id)) {
    throw std::runtime_error(
        "Ошибка! Невозможно добавить зависимость, так как возникает цикл:"
        " Задача " +
        std::to_string(depId) + " уже зависит от Задачи " + std::to_string(id) +
        ".");
  }

  dVec.push_back(depId);
  std::cout << GREEN << "Задача " << id
            << " заблокирована до выполнения задачи " << depId << ".\n"
            << RESET;
}

void ScheduleManager::printStatistics() const {
  auto now = std::chrono::system_clock::now();
  auto oneWeekLater = now + std::chrono::hours(24 * 7);

  size_t total_tasks = 0;
  size_t completed_tasks = 0;
  size_t overdue_tasks = 0;
  int total_task_workload = 0;

  for (const auto& t : tasks) {
    if (!t.is_done && now > t.deadline) {
      overdue_tasks++;
      total_task_workload += t.duration_hours;
    } else if (t.deadline >= now && t.deadline <= oneWeekLater) {
      total_tasks++;
      if (t.is_done) {
        completed_tasks++;
      } else {
        total_task_workload += t.duration_hours;
      }
    }
  }

  int total_event_hours = 0;
  size_t events_this_week = 0;

  for (const auto& e : events) {
    if (e.start_time >= now && e.start_time <= oneWeekLater) {
      events_this_week++;
      total_event_hours += e.duration_hours;
    }
  }

  int total_busy_hours = total_task_workload + total_event_hours;
  int standard_week_limit = 40;
  int free_hours = std::max(0, standard_week_limit - total_busy_hours);

  std::cout << BRIGHT
            << "\n┌────────────────────────────────────────────────────────┐"
            << RESET << "\n";
  std::cout << BRIGHT
            << "│                СТАТИСТИКА НА 7 ДНЕЙ                    │"
            << RESET << "\n";
  std::cout << BRIGHT
            << "└────────────────────────────────────────────────────────┘"
            << RESET << "\n";

  std::cout << GREEN << "  Всего задач:     " << RESET
            << total_tasks + overdue_tasks << "\n";
  std::cout << GREEN << "  Успешно закрыто:    " << BRIGHT << completed_tasks
            << RESET << "\n";

  std::cout << GREEN << "  Просрочено дедлайнов:      " << RESET;
  if (overdue_tasks > 0) {
    std::cout << "\033[91m" << overdue_tasks << " [ПРОСРОЧЕНО]" << RESET
              << "\n";
  } else {
    std::cout << "0\n";
  }

  std::cout << GREEN << "  Запланировано событий:     " << RESET
            << events_this_week << " (занимают " << total_event_hours
            << " ч.)\n";
  std::cout << GREEN << "  Нужно сделать задач:     " << RESET
            << total_tasks + overdue_tasks - completed_tasks << " (занимают "
            << total_task_workload << " ч.)\n";
  std::cout << "  ────────────────────────────────────────────────────────\n";
  std::cout << GREEN << "  Суммарная занятость:       " << RESET
            << total_busy_hours << " ч. / " << standard_week_limit << " ч.\n";

  std::cout << GREEN << "  Доступно свободных часов:  " << RESET;
  if (free_hours < 10) {
    std::cout << "\033[93m" << free_hours << " ч. [ЗАГРУЖЕННЫЕ 7 ДНЕЙ]" << RESET
              << "\n";
  } else {
    std::cout << BRIGHT << free_hours << " ч. [НАГРУЗКА В ПРЕДЕЛАХ НОРМЫ]"
              << RESET << "\n";
  }

  if (total_busy_hours > standard_week_limit) {
    std::cout << "\033[5;91m\n  ВНИМАНИЕ! Нагрузка превышает недельный лимит "
                 "времени!\n"
              << RESET;
    Beep(600, 80);
    Beep(600, 80);
    Beep(600, 80);
  }
  if (overdue_tasks > 0) {
    std::cout << "\033[91m  ЕСТЬ ПРОСРОЧЕННЫЕ ЗАДАЧИ!\n" << RESET;
    Beep(600, 80);
    Beep(600, 80);
    Beep(600, 80);
  }
  std::cout << GREEN
            << "──────────────────────────────────────────────────────────\n"
            << RESET;
}

void ScheduleManager::deleteTask(int id) {
  auto it = std::find_if(tasks.begin(), tasks.end(),
                         [id](const Task& t) { return t.id == id; });
  if (it != tasks.end()) {
    tasks.erase(it);
    std::cout << GREEN << "Задача удалена." << RESET << "\n";
  } else {
    throw std::runtime_error("Задача с таким ID не найдена.");
  }
}

void ScheduleManager::deleteEventByTitle(const std::string& titleToDelete) {
  auto it = std::remove_if(
      events.begin(), events.end(),
      [&titleToDelete](const Event& e) { return e.title == titleToDelete; });

  if (it != events.end()) {
    events.erase(it, events.end());
    std::cout << GREEN << "[ОК]: Событие \"" << titleToDelete
              << "\" успешно удалено из расписания.\n"
              << RESET;
  } else {
    throw std::runtime_error("Событие с названием \"" + titleToDelete +
                             "\" не найдено.");
  }
}

void ScheduleManager::search(const std::string& query) const {
  std::string lowerQuery = toLower(query);
  std::cout << "\n"
            << BRIGHT << "[РЕЗУЛЬТАТЫ ПОИСКА ПО ЗАПРОСУ: \"" << query << "\"]"
            << RESET << "\n";
  std::cout
      << "==================================================================\n";

  std::cout << "\033[93m[НАЙДЕННЫЕ ЗАДАЧИ]:\033[0m\n";
  bool taskFound = false;
  for (const auto& t : tasks) {
    if (toLower(t.title).find(lowerQuery) != std::string::npos) {
      std::cout << "  • [ЗАДАЧА] ID:" << t.id << " | " << t.title
                << (t.is_done ? " \033[32m[ЗАВЕРШЕНА]\033[0m"
                              : " \033[33m[В РАБОТЕ]\033[0m")
                << "\n";
      taskFound = true;
    }
  }
  if (!taskFound) std::cout << "    Таких задач не найдено.\n";

  std::cout
      << "------------------------------------------------------------------\n";

  std::cout << "\033[36m[НАЙДЕННЫЕ СОБЫТИЯ]:\033[0m\n";
  bool eventFound = false;
  for (const auto& e : events) {
    if (toLower(e.title).find(lowerQuery) != std::string::npos) {
      std::cout << "  • [СОБЫТИЕ] Локация: " << e.location << " | \"" << e.title
                << "\" | Начало: " << formatTimePoint(e.start_time) << "\n";
      eventFound = true;
    }
  }
  if (!eventFound) std::cout << "    Таких событий не найдено.\n";

  std::cout
      << "==================================================================\n";
}

void ScheduleManager::scheduleEventSmart(const Event& newEvent) {
  auto newEnd =
      newEvent.start_time + std::chrono::hours(newEvent.duration_hours);
  bool conflict = false;

  for (const auto& e : events) {
    auto e_end = e.start_time + std::chrono::hours(e.duration_hours);
    if (newEvent.start_time < e_end && newEnd > e.start_time) {
      conflict = true;
      std::cout << "\033[91m[КОНФЛИКТ]: Событие '" << newEvent.title
                << "' пересекается с событием '" << e.title << "'.\n"
                << RESET;
      Beep(600, 80);
      Beep(600, 80);
      Beep(600, 80);
      break;
    }
  }

  if (!conflict) {
    addEvent(newEvent);
    std::cout << GREEN << "Событие успешно добавлено.\n" << RESET;
  } else {
    std::cout << GREEN << "Поиск подходящего рабочего времени...\n";
    suggestFreeSlots(newEvent.duration_hours);
  }
}