#include "Models.hpp"

void to_json(nlohmann::json& j, const Task& t) {
  j = nlohmann::json{
      {"id", t.id},
      {"title", t.title},
      {"priority", static_cast<int>(t.priority)},
      {"duration_hours", t.duration_hours},
      {"complexity", t.complexity},
      {"tag", t.tag},
      {"is_done", t.is_done},
      {"dependencies", t.dependencies},
      {"deadline", std::chrono::system_clock::to_time_t(t.deadline)}};
}

void from_json(const nlohmann::json& j, Task& t) {
  j.at("id").get_to(t.id);
  j.at("title").get_to(t.title);
  int priorityVal;
  j.at("priority").get_to(priorityVal);
  t.priority = static_cast<Priority>(priorityVal);
  j.at("duration_hours").get_to(t.duration_hours);
  j.at("complexity").get_to(t.complexity);
  j.at("tag").get_to(t.tag);
  j.at("is_done").get_to(t.is_done);
  j.at("dependencies").get_to(t.dependencies);
  t.deadline = std::chrono::system_clock::from_time_t(
      j.at("deadline").get<std::time_t>());
}

void to_json(nlohmann::json& j, const Event& e) {
  j = nlohmann::json{
      {"title", e.title},
      {"start", std::chrono::system_clock::to_time_t(e.start_time)},
      {"duration", e.duration_hours},
      {"location", e.location}};
}

void from_json(const nlohmann::json& j, Event& e) {
  j.at("title").get_to(e.title);
  e.start_time =
      std::chrono::system_clock::from_time_t(j.at("start").get<std::time_t>());
  j.at("duration").get_to(e.duration_hours);
  j.at("location").get_to(e.location);
}