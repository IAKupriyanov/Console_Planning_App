/**
 * @file ScheduleManager.hpp
 * @brief Класс управления расписанием, задачами и календарными событиями.
 */

#ifndef SCHEDULE_MANAGER_HPP
#define SCHEDULE_MANAGER_HPP

#include <chrono>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "Models.hpp"
#include "TimeAnalyzer.hpp"

/**
 * @class ScheduleManager
 * @brief Класс для управления задачами и событиями.
 * @details Накапливает внутри себя векторы задач и событий, координирует их
 * автосортировку, фильтрацию, экспорт/импорт в JSON, проверку графа
 * зависимостей, а также вызов функций диагностики и анализа расписания.
 */
class ScheduleManager {
 private:
  std::vector<Task> tasks;    ///< Внутренний вектор зарегистрированных задач
  std::vector<Event> events;  ///< Внутренний вектор зарегистрированных событий
  std::filesystem::path
      dataPath;  ///< Путь к JSON файлу, в который сохраняется расписание

  /**
   * @brief Рекурсивная проверка наличия циклической (круговой) зависимости
   * между задачами. Метод использует алгоритм обхода графа в глубину. Он
   * проверяет цепочку зависимостей задачи currentId, пытаять найти в ней задачу
   * targetId. Если targetId обнаруживается, это означает, что добавление новой
   * связи приведёт к мертвой блокировке.
   * @param currentId Идентификатор задачи, с которой начинается проверка
   * (текущий узел графа).
   * @param targetId  Идентификатор исходной задачи, появление которой ищется в
   * цепочке (цель поиска).
   * @return true  Если обнаружен цикл (круговая зависимость).
   * @return false Если цепочка зависимостей чиста и не зациклена.
   */
  bool hasCyclicDependency(int currentId, int targetId) const;

  /**
   * @brief Вспомогательный метод для приведения строки к нижнему регистру.
   * @details Используется для обеспечения регистронезависимого поиска.
   * @param str Исходная строка.
   * @return Новая строка, приведенная к нижнему регистру.
   */
  std::string toLower(std::string str) const;

 public:
  /**
   * @brief Конструктор менеджера расписания с указанием пути к файлу данных.
   * @param path Путь к файлу формата JSON для сохранения и загрузки данных.
   */
  explicit ScheduleManager(std::filesystem::path path);

  /**
   * @brief Добавляет задание в расписание с автосортировкой по дедлайну (по
   * возрастанию).
   * @param t Ссылка на объект добавляемой задачи.
   * @throws std::runtime_error Если задача с таким ID уже существует.
   */
  void addTask(const Task& t);

  /**
   * @brief Добавляет событие в расписание с автосортировкой по времени начала
   * (по возрастанию).
   * @param e Ссылка на объект добавляемого события.
   * @throws std::runtime_error Если событие с таким названием уже существует.
   */
  void addEvent(const Event& e);

  /**
   * @brief Помечает задачу как выполненную с проверкой зависимостей.
   * @details Задача не может быть выполнена, если у неё есть незавершенные
   * родительские задачи.
   * @param id Уникальный идентификатор задачи, которую требуется завершить.
   * @throws std::runtime_error Если задача с указанным ID не найдена или
   * заблокирована зависимостями.
   */
  void completeTask(int id);

  /**
   * @brief Устанавливает связь: задача 'id' теперь зависит от задачи 'depId'.
   * @param id Идентификатор зависимой (дочерней) задачи.
   * @param depId Идентификатор родительской задачи, от которой идет
   * зависимость.
   * @throws std::runtime_error Если ID совпадают, задачи не найдены или связь
   * уже существует, или замечен цикл.
   */
  void addTaskDependency(int id, int depId);

  /**
   * @brief Удаление задачи по ID.
   * @param id Уникальный идентификатор удаляемой задачи.
   * @throws std::runtime_error Если задача с таким ID не найдена.
   */
  void deleteTask(int id);

  /**
   * @brief Удаление события по его точному названию.
   * @param titleToDelete Строка с названием события, которое необходимо
   * удалить.
   * @throws std::runtime_error Если событие с таким названием не найдено.
   */
  void deleteEventByTitle(const std::string& titleToDelete);

  /**
   * @brief Умное планирование события с проверкой на накладки.
   * @details Проверяет, не пересекается ли новое событие по времени с уже
   * существующими.
   * @param newEvent Ссылка на новое добавляемое событие.
   */
  void scheduleEventSmart(const Event& newEvent);

  /**
   * @brief Возвращает список задач, отфильтрованных по приоритету.
   * @param p Целевой приоритет (LOW, MEDIUM, HIGH, CRITICAL).
   * @return std::vector<Task> Вектор задач, соответствующих заданному
   * приоритету.
   */
  std::vector<Task> getFilteredTasksByPriority(Priority p) const;

  /**
   * @brief Возвращает список задач, отфильтрованных по текстовому тегу.
   * @param targetTag Имя тега для фильтрации.
   * @return std::vector<Task> Вектор задач, содержащих данный тег.
   */
  std::vector<Task> getFilteredTasksByTag(const std::string& targetTag) const;

  /**
   * @brief Возвращает список задач, трудоемкость которых попадает в заданный
   * диапазон.
   * @details Прошедшие фильтр задачи дополнительно сортируются по названию в
   * алфавитном порядке.
   * @param minComp Минимальная трудоемкость (от 1).
   * @param maxComp Максимальная трудоемкость (до 10).
   * @return std::vector<Task> Вектор отфильтрованных задач.
   */
  std::vector<Task> getFilteredTasksByComplexity(int minComp,
                                                 int maxComp) const;

  /**
   * @brief Возвращает список задач, отфильтрованных по статусу выполнения.
   * @details Результат выборки автоматически сортируется по возрастанию даты
   * дедлайна.
   * @param statusChoice Флаг выбора: 1 - активные, 2 - выполненные, 3 -
   * просроченные.
   * @return std::vector<Task> Вектор задач с выбранным статусом,
   * отсортированный по дедлайну.
   */
  std::vector<Task> getFilteredTasksByStatus(int statusChoice) const;

  /**
   * @brief Поиск задач и событий по вхождению подстроки в название.
   * @details Поиск является регистронезависимым и выводит результаты напрямую в
   * консоль.
   * @param query Поисковый запрос (подстрока).
   */
  void search(const std::string& query) const;

  /**
   * @brief Загрузка данных из JSON файла.
   * @details Считывает данные по пути `dataPath`, восстанавливает списки задач
   * и событий.
   * @throws std::runtime_error Если файл поврежден, не может быть открыт или
   * имеет неверную структуру.
   */
  void loadFromFile();

  /**
   * @brief Сохранение текущих списков задач и событий в JSON файл.
   * @details Перезаписывает файл по пути `dataPath`.
   */
  void saveToFile() const;

  /**
   * @brief Конвертирует строку формата "ДД.ММ.ГГГГ ЧЧ:ММ" в time_point.
   * @param dateTimeStr Входящая строка с датой и временем.
   * @return std::chrono::system_clock::time_point Точка времени,
   * соответствующая строке.
   * @throws std::runtime_error Если формат строки некорректен или указана
   * несуществующая дата.
   */
  std::chrono::system_clock::time_point parseDateTime(
      const std::string& dateTimeStr) const;

  /**
   * @brief Выводит расписание (задачи и события) на экран на daysAhead дней
   * вперед.
   * @param daysAhead Глубина отображения расписания в днях.
   */
  void printSchedule(int daysAhead) const;

  /**
   * @brief Выводит статистику на ближайшие 7 дней.
   * @details Отображает общее число задач, событий, количество выполненных,
   * просроченных, анализирует нагрузку.
   */
  void printStatistics() const;

  /**
   * @brief Запускает системную диагностику расписания.
   * @details Проверяет граф на циклические зависимости, выявляет накладки по
   * времени, предупреждает о ближайших задачах и событиях, о свободной неделе.
   */
  void runSystemDiagnostics() const;

  /**
   * @brief Предлагает свободные рабочие временные окна под задачу заданной
   * длительности.
   * @details Метод запрашивает у TimeAnalyzer общие пустые окна, а затем
   * нарезает их под указанную длительность, строго соблюдая рамки рабочего дня
   * (с 09:00 до 22:00)
   * @param duration_hours Требуемая длительность окна для задачи (в часах).
   * @param max_slots Максимальное количество генерируемых вариантов (по
   * умолчанию 3).
   */
  void suggestFreeSlots(int duration_hours, size_t max_slots = 3) const;

  /**
   * @brief Форматирует объект time_point в удобочитаемую строку.
   * @param tp Точка времени.
   * @return std::string Строка в формате "ДД.ММ.ГГГГ ЧЧ:ММ".
   */
  std::string formatTimePoint(std::chrono::system_clock::time_point tp) const;

  /**
   * @brief Конвертирует enum класс приоритета в его строковое представление.
   * @param p Значение приоритета.
   * @return std::string Текстовое название приортета для вывода.
   */
  std::string formatPriority(Priority p) const;

  /**
   * @brief Возвращает константную ссылку на внутренний вектор задач.
   * @return const std::vector<Task>& Ссылка на вектор задач.
   */
  const std::vector<Task>& getTasks() const noexcept { return tasks; }

  /**
   * @brief Возвращает константную ссылку на внутренний вектор событий.
   * @return const std::vector<Event>& Ссылка на вектор событий.
   */
  const std::vector<Event>& getEvents() const noexcept { return events; }
};

#endif  // SCHEDULE_MANAGER_HPP