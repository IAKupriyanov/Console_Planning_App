/**
 * @file main.cpp
 * @brief Точка входа в консольный планировщик задач.
 * @details Файл содержит логику инициализации приложения, консольный интерфейс,
 * валидацию пользовательского ввода, чтение аргументов командной строки, а
 * также механизмы безопасной работы с путями к базе данных JSON.
 * @author Куприянов Илья БИБ255
 */

#include <conio.h>
#include <windows.h>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

#include "ScheduleManager.hpp"

/// @name Цветовые ANSI-коды и эффекты для ретро-интерфейса
/// @{
#define GREEN "\033[32m"   ///< Зеленый цвет текста
#define BRIGHT "\033[92m"  ///< Ярко-зеленый цвет текста
#define INVERT "\033[7m"   ///< Выделение
#define RESET "\033[0m"    ///< Сброс текстовых стилей к исходным
#define BLINK "\033[5m"    ///< Мигающий текст
/// @}

/// @name Коды клавиш для управления интерактивным меню
/// @{
#define KEY_UP 72     ///< Код стрелки «Вверх»
#define KEY_DOWN 80   ///< Код стрелки «Вниз»
#define KEY_ENTER 13  ///< Код клавиши «Enter»
/// @}

/**
 * @brief Очистка буфера стандартного ввода и сброс флагов ошибок cin.
 * @details Используется для предотвращения зацикливания программы при вводе
 * некорректных типов данных пользователем.
 */
void clearInputBuffer() {
  std::cin.clear();
  std::cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n');
}

/**
 * @brief Безопасное получение целочисленного значения от пользователя.
 * @details Функция работает до тех пор, пока пользователь не введет
 * целое число. Сопровождается звуковым сигналом при ошибке.
 * @return int Проверенное целое число, введенное пользователем.
 */
int getValidIntInput() {
  int value;
  while (!(std::cin >> value) || std::cin.peek() != '\n') {
    clearInputBuffer();
    std::cout << "\033[91m[ОШИБКА]: Некорректный ввод. Пожалуйста, введите "
                 "число: \033[0m";
    Beep(600, 80);
    Beep(600, 80);
    Beep(600, 80);
  }
  clearInputBuffer();
  return value;
}

/**
 * @brief Безопасное получение непустой строки от пользователя.
 * @details Функция считывает строку, автоматически удаляет начальные и конечные
 * пробелы. Если строка состоит только из пробелов или пуста, выдается
 * предупреждение и запрашивается повторный ввод.
 * @return std::string Очищенная от лишних пробелов непустая строка.
 */
std::string getValidStringInput() {
  std::string value;
  do {
    if (std::getline(std::cin, value)) {
      size_t first = value.find_first_not_of(" \t");
      if (first == std::string::npos) {
        value.clear();
      } else {
        size_t last = value.find_last_not_of(" \t");
        value = value.substr(first, (last - first + 1));
      }
      if (value.empty()) {
        std::cout << "\033[93m[ПРЕДУПРЕЖДЕНИЕ]: Поле не может быть пустым. "
                     "Введите значение: \033[0m";
        Beep(600, 80);
        Beep(600, 80);
        Beep(600, 80);
      }
    } else {
      clearInputBuffer();
    }
  } while (value.empty());

  return value;
}

/**
 * @brief Отрисовка интерактивного текстового меню.
 * @details Очищает экран, выводит графическую шапку планировщика и список
 * пунктов. Текущий выбранный пункт подсвечивается инверсией цвета и указателем
 * `►`.
 * @param[in] menuItems Вектор строк, содержащий названия всех пунктов меню.
 * @param[in] selected Индекс текущего выбранного элемента меню.
 */
void renderRetroMenu(const std::vector<std::string>& menuItems, int selected) {
  std::system("cls");

  std::cout << GREEN;
  std::cout
      << "╔════════════════════════════════════════════════════════════════╗\n";
  std::cout
      << "║                  КОНСОЛЬНЫЙ ПЛАНИРОВЩИК ЗАДАЧ                  ║\n";
  std::cout
      << "╚════════════════════════════════════════════════════════════════╝\n";
  std::cout
      << " [Стрелки] - Навигация                        [Enter] - Выбрать   \n";
  std::cout << "═══════════════════════════════════════════════════════════════"
               "═══\n\n";

  for (size_t i = 0; i < menuItems.size(); ++i) {
    if (i == selected) {
      std::cout << "  " << INVERT << " ► " << menuItems[i] << " " << RESET
                << "\n";
    } else {
      std::cout << "    " << GREEN << menuItems[i] << RESET << GREEN << "\n";
    }
  }
  std::cout << GREEN
            << "\n═════════════════════════════════════════════════════════════"
               "═════\n"
            << RESET;
}

/**
 * @brief Главная управляющая функция приложения.
 * @details Выполняет:
 * 1. Инициализацию локали UTF-8 для корректного отображения кириллицы в консоли
 * Windows.
 * 2. Разбор аргументов командной строки (argv) или интерактивный запрос
 * кастомного пути к JSON.
 * 3. Валидацию корректности пути (проверка расширения `.json`, создание
 * директорий через `std::filesystem`).
 * 4. Загрузку данных с обработкой исключений `try/catch`.
 * 5. Запуск бесконечного цикла обработки клавиатурных событий для навигации по
 * меню и вызова функций `ScheduleManager`.
 * 6. Автоматическую синхронизацию данных (сохранение в файл) перед завершением
 * работы.
 * @param[in] argc Количество аргументов командной строки.
 * @param[in] argv Массив указателей на строки-аргументы командной строки.
 * @return int Код завершения программы (0 — успешный выход, без ошибок).
 */
int main(int argc, char* argv[]) {
  SetConsoleOutputCP(CP_UTF8);
  SetConsoleCP(CP_UTF8);
  std::system(" ");

  std::string dataPath = "data.json";

  /* --- БЛОК ОПРЕДЕЛЕНИЯ И ЧТЕНИЯ ПУТИ К ФАЙЛУ ДАННЫХ --- */
  if (argc > 1) {
    std::filesystem::path userPath(argv[1]);

    dataPath = userPath.generic_string();
  } else {
    std::cout << "\033[92m[СИСТЕМА]: По умолчанию используется файл: "
                 "data.json\033[0m\n";
    std::cout << "Хотите изменить путь к файлу? (y - ввести свой путь / Enter "
                 "- оставить по умолчанию): ";

    std::string choice;
    std::getline(std::cin, choice);

    if (choice == "y" || choice == "Y" || choice == "н" || choice == "Н") {
      std::cout << "Введите путь к файлу (обязательно .json, например: "
                   "my_folder/data.json): ";
      std::string customPath;
      std::getline(std::cin, customPath);

      if (!customPath.empty()) {
        std::filesystem::path userPath(customPath);

        if (userPath.extension() != ".json") {
          std::cout << "\033[91m[ОШИБКА]: Некорректное имя файла! Файл должен "
                       "иметь расширение .json\033[0m\n";
          std::cout << "\033[93m[СИСТЕМА]: Откат к стандартному файлу: "
                       "data.json\033[0m\n";
          Beep(600, 90);
          Beep(600, 90);
          Beep(600, 90);
          dataPath = "data.json";
          std::cout << "Нажмите любую клавишу для продолжения...";
          _getch();
        } else {
          std::string temporaryPath = userPath.generic_string();

          try {
            if (userPath.has_parent_path()) {
              std::filesystem::create_directories(userPath.parent_path());
            }

            std::ofstream testFile(temporaryPath, std::ios::app);
            if (!testFile.is_open()) {
              throw std::runtime_error(
                  "Доступ заблокирован или путь содержит запрещенные знаки");
            }
            testFile.close();
            dataPath = temporaryPath;
          } catch (const std::exception& e) {
            std::cout << "\033[91m[ОШИБКА]: Невозможно использовать этот путь ("
                      << e.what() << ")\033[0m\n";
            std::cout << "\033[93m[СИСТЕМА]: Откат к стандартному файлу: "
                         "data.json\033[0m\n";
            Beep(600, 90);
            Beep(600, 90);
            Beep(600, 90);
            dataPath = "data.json";
            std::cout << "Нажмите любую клавишу для продолжения...";
            _getch();
          }
        }
      }
    }
  }

  /* --- ИНИЦИАЛИЗАЦИЯ И ЗАГРУЗКА МЕНЕДЖЕРА РАСПИСАНИЯ --- */
  ScheduleManager manager(dataPath);

  try {
    manager.loadFromFile();
  } catch (const std::exception& e) {
    std::cout << "\033[93m[ПРЕДУПРЕЖДЕНИЕ]: Не удалось загрузить " << dataPath
              << " (" << e.what()
              << "). Или такого файла нет. Создано пустое расписание.\033[0m\n";
    Beep(600, 90);
    Beep(600, 90);
    std::cout << "Нажмите любую клавишу для продолжения...";
    _getch();
  }

  std::vector<std::string> menuItems = {
      "Показать все задачи и события",
      "Фильтрация по тегу",
      "Фильтрация по приоритету",
      "Фильтрация по статусу",
      "Фильтрация по трудоемкости",
      "Добавить новую задачу",
      "Добавить новое событие",
      "Вывести статистику за неделю",
      "Запустить диагностику рисков и дедлайнов",
      "Расписание на 24 часа / 7 дней",
      "Найти свободные окна (неделя)",
      "Поиск задач и событий по названию",
      "Удалить задачу или событие",
      "Отметить задачу как выполненную",
      "Установить зависимость задач",
      "Сохранить данные и выйти"};

  int selected = 0;
  bool keepRunning = true;

  /* --- ОСНОВНОЙ ЦИКЛ ОБРАБОТКИ КОМАНД МЕНЮ --- */
  while (keepRunning) {
    renderRetroMenu(menuItems, selected);

    int ch = _getch();
    if (ch == 0 || ch == 224) {
      ch = _getch();
    }

    if (ch == KEY_UP) {
      selected = (selected - 1 + menuItems.size()) % menuItems.size();
      Beep(800, 50);
    } else if (ch == KEY_DOWN) {
      selected = (selected + 1) % menuItems.size();
      Beep(900, 50);
    } else if (ch == KEY_ENTER) {
      std::system("cls");
      try {
        switch (selected) {
          case 0: {
            std::cout << BRIGHT << "[ЗАДАЧИ]:" << RESET << "\n\n";
            const auto& tasks = manager.getTasks();
            if (tasks.empty()) {
              std::cout << "\033[96m" << "  Задачи отсутствуют.\n" << RESET;
            } else {
              for (const auto& t : tasks) {
                std::string status =
                    t.is_done ? "[ЗАВЕРШЕНО]"
                              : (t.isOverdue() ? "[ПРОСРОЧЕНО]" : "[В РАБОТЕ]");
                std::string timeStr = manager.formatTimePoint(t.deadline);

                if (t.is_done)
                  std::cout << "\033[95m";
                else if (t.isOverdue())
                  std::cout << "\033[91m";
                else
                  std::cout << "\033[93m";

                std::cout << " " << status << " ID:" << t.id << " -> "
                          << t.title << " | Тег: " << t.tag
                          << " | Трудоемкость: " << t.complexity
                          << " | Время: " << t.duration_hours << " ч. "
                          << "| Дедлайн: " << timeStr << "| Приоритет: "
                          << manager.formatPriority(t.priority) << RESET
                          << "\n";

                if (!t.checkComplexityAlignment()) {
                  std::cout << "\033[5;91m   [ВНИМАНИЕ!]: Критическая нехватка "
                               "времени для такой трудоемкости!"
                            << RESET << "\n";
                }
              }
            }
            std::cout << "\n" << BRIGHT << "[СОБЫТИЯ]:" << RESET << "\n\n";
            std::cout << "\033[96m";
            const auto& events = manager.getEvents();
            if (events.empty()) {
              std::cout << "  Событий не запланировано.\n\n" << RESET;
            } else {
              for (const auto& e : events) {
                std::string timeStr = manager.formatTimePoint(e.start_time);
                std::cout << "\033[96m" << " " << e.title
                          << " | Длительность: " << e.duration_hours << " ч."
                          << " | Дата: " << timeStr
                          << " | Место: " << e.location << RESET << "\n";
              }
              std::cout << "\n";
            }
            break;
          }
          case 1: {
            std::cout << "[СИСТЕМА]: Введите тег для фильтрации: ";
            std::string userTag = getValidStringInput();

            std::vector<Task> filtered = manager.getFilteredTasksByTag(userTag);

            std::cout << "\n[РЕЗУЛЬТАТЫ ФИЛЬТРАЦИИ ДЛЯ ТЕГА " << userTag
                      << "]:\n";
            if (filtered.empty()) {
              std::cout << "   Задачи с таким тегом не обнаружены.\n";
            } else {
              for (const auto& t : filtered) {
                std::string status =
                    t.is_done ? "[ЗАВЕРШЕНО]"
                              : (t.isOverdue() ? "[ПРОСРОЧЕНО]" : "[В РАБОТЕ]");

                if (t.is_done)
                  std::cout << GREEN;
                else if (t.isOverdue())
                  std::cout << "\033[91m";
                else
                  std::cout << "\033[93m";

                std::cout << " | Тег: " << t.tag << " | " << status
                          << " ID:" << t.id << " | " << t.title << RESET;
                std::cout << " | Дедлайн: "
                          << manager.formatTimePoint(t.deadline) << "\n";
              }
            }
            break;
          }

          case 2: {
            std::cout << BRIGHT << "[ФИЛЬТРАЦИЯ ПО ПРИОРИТЕТУ]:" << RESET
                      << "\n";
            std::cout << " Выберите уровень важности задач:\n";
            std::cout << " 1 - LOW (Низкий)\n";
            std::cout << " 2 - MEDIUM (Средний)\n";
            std::cout << " 3 - HIGH (Высокий)\n";
            std::cout << " 4 - CRITICAL (Критический)\n";
            std::cout << " \nВведите цифру (1-4): ";

            int pChoice = getValidIntInput();
            if (pChoice < 1 || pChoice > 4) {
              std::cout << "\033[91m[ОШИБКА]: Некорректный номер.\n" << RESET;
              Beep(600, 80);
              Beep(600, 80);
              Beep(600, 80);
              break;
            }

            Priority selectedPriority;
            std::string priorityName;

            if (pChoice == 1) {
              selectedPriority = Priority::LOW;
              priorityName = "LOW";
            } else if (pChoice == 2) {
              selectedPriority = Priority::MEDIUM;
              priorityName = "MEDIUM";
            } else if (pChoice == 3) {
              selectedPriority = Priority::HIGH;
              priorityName = "HIGH";
            } else if (pChoice == 4) {
              selectedPriority = Priority::CRITICAL;
              priorityName = "CRITICAL";
            }

            std::vector<Task> filtered =
                manager.getFilteredTasksByPriority(selectedPriority);

            std::cout << "\n"
                      << BRIGHT << "[РЕЗУЛЬТАТЫ ДЛЯ ПРИОРИТЕТА " << priorityName
                      << "]:" << RESET << "\n";
            std::cout << "-----------------------------------------------------"
                         "-------------\n";

            if (filtered.empty()) {
              std::cout
                  << "   Задачи с таким уровнем приоритета не обнаружены.\n";
            } else {
              for (const auto& t : filtered) {
                std::string status =
                    t.is_done ? "[ЗАВЕРШЕНО]"
                              : (t.isOverdue() ? "[ПРОСРОЧЕНО]" : "[В РАБОТЕ]");

                if (t.is_done)
                  std::cout << GREEN;
                else if (t.isOverdue())
                  std::cout << "\033[91m";
                else
                  std::cout << "\033[93m";

                std::cout << " " << status << " ID:" << t.id << " | " << t.title
                          << " | Тег: " << t.tag << RESET;
                std::cout << " | Дедлайн: "
                          << manager.formatTimePoint(t.deadline) << "\n";
              }
            }
            std::cout << "-----------------------------------------------------"
                         "-------------\n";
            break;
          }

          case 3: {
            std::cout << BRIGHT << "[ФИЛЬТРАЦИЯ ПО ТЕКУЩЕМУ СТАТУСУ]:" << RESET
                      << "\n";
            std::cout << " Выберите интересующий статус задач:\n";
            std::cout << " 1 - В РАБОТЕ  (Активные задачи без просрочек)\n";
            std::cout << " 2 - ЗАВЕРШЕНО (Успешно закрытые задачи)\n";
            std::cout << " 3 - ПРОСРОЧЕНО (Требуют внимания)\n";
            std::cout << " \nВведите цифру (1-3): ";

            int sChoice = getValidIntInput();

            if (sChoice < 1 || sChoice > 3) {
              std::cout << "\033[91m[ОШИБКА]: Некорректный статус.\n" << RESET;
              Beep(600, 80);
              Beep(600, 80);
              Beep(600, 80);
              break;
            }

            std::string statusLabel =
                (sChoice == 1) ? "В РАБОТЕ"
                               : ((sChoice == 2) ? "ЗАВЕРШЕНО" : "ПРОСРОЧЕНО");

            std::vector<Task> filtered =
                manager.getFilteredTasksByStatus(sChoice);

            std::cout << "\n"
                      << BRIGHT
                      << "[РЕЗУЛЬТАТЫ СКАНИРОВАНИЯ ДЛЯ СТАТУСА: " << statusLabel
                      << "]:" << RESET << "\n";
            std::cout << "-----------------------------------------------------"
                         "-------------\n";

            if (filtered.empty()) {
              std::cout << "   Задачи с таким статусом не обнаружены.\n";
            } else {
              for (const auto& t : filtered) {
                std::string status =
                    t.is_done ? "[ЗАВЕРШЕНО]"
                              : (t.isOverdue() ? "[ПРОСРОЧЕНО]" : "[В РАБОТЕ]");

                if (t.is_done)
                  std::cout << GREEN;
                else if (t.isOverdue())
                  std::cout << "\033[91m";
                else
                  std::cout << "\033[93m";

                std::cout << " " << status << " ID:" << t.id << " | " << t.title
                          << " | Тег: " << t.tag << RESET;
                std::cout << " | Дедлайн: "
                          << manager.formatTimePoint(t.deadline) << "\n";
              }
            }
            std::cout << "-----------------------------------------------------"
                         "-------------\n";
            break;
          }

          case 4: {
            std::cout << BRIGHT
                      << "[ФИЛЬТРАЦИЯ ПО ТРУДОЕМКОСТИ ЗАДАЧ]:" << RESET << "\n";
            std::cout << " Выберите категорию трудоемкости:\n";
            std::cout << " 1 - Низкая трудоемкость (1 - 3 / 10)\n";
            std::cout << " 2 - Средняя трудоемкость (4 - 7 / 10)\n";
            std::cout << " 3 - Высокая трудоемкость (8 - 10 / 10)\n";
            std::cout << " \nВведите цифру (1-3): ";

            int compChoice = getValidIntInput();
            if (compChoice < 1 || compChoice > 3) {
              std::cout << "\033[91m[ОШИБКА]: Некорректная категория.\n"
                        << RESET;
              Beep(600, 80);
              Beep(600, 80);
              Beep(600, 80);
              break;
            }

            int minC = 1, maxC = 10;
            std::string categoryName;

            if (compChoice == 1) {
              minC = 1;
              maxC = 3;
              categoryName = "НИЗКАЯ (1-3)";
            } else if (compChoice == 2) {
              minC = 4;
              maxC = 7;
              categoryName = "СРЕДНЯЯ (4-7)";
            } else if (compChoice == 3) {
              minC = 8;
              maxC = 10;
              categoryName = "ВЫСОКАЯ (8-10)";
            }

            std::vector<Task> filtered =
                manager.getFilteredTasksByComplexity(minC, maxC);

            std::cout << "\n"
                      << BRIGHT << "[РЕЗУЛЬТАТЫ ДЛЯ КАТЕГОРИИ: " << categoryName
                      << "]:" << RESET << "\n";
            std::cout << "-----------------------------------------------------"
                         "-------------\n";

            if (filtered.empty()) {
              std::cout << "   Задачи диапазона трудоемкости не обнаружены.\n";
            } else {
              for (const auto& t : filtered) {
                std::string status =
                    t.is_done ? "[ЗАВЕРШЕНО]"
                              : (t.isOverdue() ? "[ПРОСРОЧЕНО]" : "[В РАБОТЕ]");

                if (t.is_done)
                  std::cout << GREEN;
                else if (t.isOverdue())
                  std::cout << "\033[91m";
                else
                  std::cout << "\033[93m";

                std::cout << " " << "Трудоёмкость: " << " | " << t.complexity
                          << " | " << status << " ID:" << t.id << " | "
                          << t.title << " | Тег: " << t.tag << RESET;
                std::cout << " | Дедлайн: "
                          << manager.formatTimePoint(t.deadline) << "\n";
              }
            }
            std::cout << "-----------------------------------------------------"
                         "-------------\n";
            break;
          }

          case 5: {
            try {
              Task newTask;
              std::cout << BRIGHT << "[ДОБАВЛЕНИЕ НОВОЙ ЗАДАЧИ]:" << RESET
                        << "\n";
              std::cout << "Введите индекс (ID): ";
              newTask.id = getValidIntInput();

              std::cout << "Спецификация (Название): ";
              newTask.title = getValidStringInput();

              std::cout << "Приоритет (1-LOW, 2-MEDIUM, 3-HIGH, 4-CRITICAL): ";
              int pChoice = getValidIntInput();
              if (pChoice == 1) {
                newTask.priority = Priority::LOW;
              } else if (pChoice == 2) {
                newTask.priority = Priority::MEDIUM;
              } else if (pChoice == 3) {
                newTask.priority = Priority::HIGH;
              } else if (pChoice == 4) {
                newTask.priority = Priority::CRITICAL;
              } else {
                throw std::runtime_error(
                    "Неверный выбор приоритета. Допускаются только значения от "
                    "1 до 4.");
              }

              std::cout << "Трудоемкость (1-10): ";
              int compInput = getValidIntInput();
              if (compInput < 1 || compInput > 10) {
                throw std::runtime_error(
                    "Сложность выходит за допустимые границы. Введите число от "
                    "1 до 10.");
              }
              newTask.complexity = compInput;

              std::cout << "Выделенное время (часы): ";
              newTask.duration_hours = getValidIntInput();

              std::cout << "Тег: ";
              newTask.tag = getValidStringInput();

              std::cout << "Введите дедлайн (ДД.ММ.ГГГГ ЧЧ:ММ):\n>> ";
              std::string deadlineStr = getValidStringInput();

              newTask.deadline = manager.parseDateTime(deadlineStr);
              newTask.is_done = false;

              manager.addTask(newTask);
              std::cout << BRIGHT << "\n Запись успешно добавлена." << RESET
                        << "\n";
            } catch (const std::exception& e) {
              std::cout << "\033[91m[ОШИБКА ИНИЦИАЛИЗАЦИИ]: " << e.what()
                        << RESET << "\n";
              Beep(600, 80);
              Beep(600, 80);
              Beep(600, 80);
            }
            break;
          }
          case 6: {
            try {
              Event newEvent;
              std::cout << BRIGHT << "[ДОБАВЛЕНИЕ НОВОГО СОБЫТИЯ]:" << RESET
                        << "\n";
              std::cout << "Название события: ";
              newEvent.title = getValidStringInput();
              std::cout << "Длительность (в часах): ";
              newEvent.duration_hours = getValidIntInput();
              std::cout << "Место проведения: ";
              newEvent.location = getValidStringInput();
              std::cout << "Введите время начала (ДД.ММ.ГГГГ ЧЧ:ММ)\n>> ";
              std::string startTimeStr = getValidStringInput();

              newEvent.start_time = manager.parseDateTime(startTimeStr);

              manager.scheduleEventSmart(newEvent);
            } catch (const std::exception& e) {
              std::cout << "\033[91m[ОШИБКА ИНИЦИАЛИЗАЦИИ]: " << e.what()
                        << RESET << "\n";
              Beep(600, 80);
              Beep(600, 80);
              Beep(600, 80);
            }
            break;
          }
          case 7: {
            manager.printStatistics();
            break;
          }
          case 8: {
            manager.runSystemDiagnostics();
            break;
          }
          case 9: {
            std::cout << "1. Расписание на 24 часа\n2. Расписание на 7 "
                         "дней\nВыберите режим: ";
            int mode = getValidIntInput();
            if (mode == 1)
              manager.printSchedule(1);
            else if (mode == 2)
              manager.printSchedule(7);
            else
              throw std::runtime_error("Неверное число");
            break;
          }
          case 10: {
            std::cout << "На сколько часов окна вы хотите найти?\n";
            int window = getValidIntInput();
            std::cout << "Сколько окон нужно?\n";
            int count = getValidIntInput();
            manager.suggestFreeSlots(window, count);
            break;
          }
          case 11: {
            std::cout << "Введите название: ";
            std::string q = getValidStringInput();
            manager.search(q);
            break;
          }
          case 12: {
            std::cout << BRIGHT << "[УДАЛЕНИЕ СОБЫТИЙ И ЗАДАЧ]:" << RESET
                      << "\n";
            std::cout << "Что вы хотите удалить?\n";
            std::cout << " 1 - ЗАДАЧУ (по ID)\n";
            std::cout << " 2 - СОБЫТИЕ (по точному названию)\n";
            std::cout << ">> ";
            int deleteChoice = getValidIntInput();

            try {
              if (deleteChoice == 1) {
                std::cout << "Введите ID задачи для удаления: ";
                int id = getValidIntInput();
                manager.deleteTask(id);
              } else if (deleteChoice == 2) {
                std::cout << "Введите точное название события для удаления: ";
                std::string eTitle = getValidStringInput();
                manager.deleteEventByTitle(eTitle);
              } else {
                std::cout
                    << "\033[91m[ОШИБКА]: Отмена операции. Неверный выбор.\n"
                    << RESET;
                Beep(600, 80);
                Beep(600, 80);
                Beep(600, 80);
              }
            } catch (const std::exception& e) {
              std::cerr << "\033[91m[ОШИБКА]: " << e.what() << RESET << "\n";
              Beep(600, 80);
              Beep(600, 80);
              Beep(600, 80);
            }
            break;
          }
          case 13: {
            std::cout << "Введите ID задачи для выполнения: ";
            int id = getValidIntInput();
            try {
              manager.completeTask(id);
            } catch (const std::exception& e) {
              std::cerr << "\033[91m[ОШИБКА]: " << e.what() << RESET << "\n";
              Beep(600, 80);
              Beep(600, 80);
              Beep(600, 80);
            }
            break;
          }
          case 14: {
            std::cout << BRIGHT << "[УСТАНОВКА ЗАВИСИМОСТЕЙ]:" << RESET << "\n";
            std::cout << "Введите ID задачи, которую нужно заблокировать: ";
            int targetId = getValidIntInput();

            std::cout << "Введите ID задачи, от которой она будет зависеть: ";
            int blockerId = getValidIntInput();

            try {
              manager.addTaskDependency(targetId, blockerId);
            } catch (const std::exception& e) {
              std::cout << "\033[91m[ОШИБКА]: " << e.what() << RESET << "\n";
              Beep(600, 80);
              Beep(600, 80);
              Beep(600, 80);
            }
            break;
          }
          case 15: {
            keepRunning = false;
            break;
          }
        }
      }

      catch (const std::exception& e) {
        std::cout << "\n\033[91m[ОШИБКА]: " << e.what() << RESET << "\n";
        Beep(600, 80);
        Beep(600, 80);
        Beep(600, 80);
      }

      if (keepRunning) {
        std::cout << GREEN
                  << "═════════════════════════════════════════════════════════"
                     "═════════\n";
        std::cout << "Нажмите любую клавишу для выхода в меню...";
        _getch();
      }
    }
  }
  /* --- СОХРАНЕНИЕ И ЗАВЕРШЕНИЕ РАБОТЫ --- */
  try {
    manager.saveToFile();
    std::system("cls");
    std::cout << BRIGHT << "[СИСТЕМА]: Данные синхронизированы с data.json."
              << RESET << std::endl;

  } catch (const std::exception& e) {
    std::cerr << "\033[91m[ОШИБКА СОХРАНЕНИЯ]: " << e.what() << RESET
              << std::endl;
    Beep(600, 80);
    Beep(600, 80);
    Beep(600, 80);
    std::cout << "Нажмите любую клавишу для экстренного завершения...";
    _getch();
  }

  return 0;
}