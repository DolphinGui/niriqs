#pragma once

#include <nlohmann/json.hpp>
#include <optional>
#include <print>
#include <variant>

struct WindowFocus {
  std::optional<uint32_t> id;
};

struct FocusResponse {
  uint32_t id, pid, workspace_id;
  std::string title, app_id;
  bool null = false;
};

using Event = std::variant<std::monostate, WindowFocus>;

using Response = std::variant<std::monostate, FocusResponse>;

inline Event parse_event(std::string_view s) {
  using js = nlohmann::json;
  auto json = js::parse(s);
  if (auto e = json["WindowFocusChanged"]; !e.is_null()) {
    if (!e["id"].is_number())
      return {WindowFocus{.id = std::nullopt}};
    else
      return {WindowFocus{.id = e["id"]}};
  }
  return {};
}

inline Response parse_response(std::string_view s) {
  using js = nlohmann::json;
  auto json = js::parse(s);
  auto e = json["Ok"];
  if (e.is_null()) {
    std::println(stderr, "ok null");
    return {};
  }
  if (e.contains("FocusedWindow")) {
    auto window = e["FocusedWindow"];
    if (window.is_null()) {
      std::println(stderr, "window null");
      return {FocusResponse{.null = true}};
    }
    uint32_t id = window["id"];
    std::string title = window["title"];
    std::string app_id = window["app_id"];
    uint32_t pid = window["pid"];
    uint32_t workspace_id = window["workspace_id"];
    return {FocusResponse{id, pid, workspace_id, std::move(title),
                          std::move(app_id)}};
  } else {
    return {};
  }
}

inline std::string ActionSpawnSh(std::string cmd) {
  return std::format(R"({{"Action":{{"SpawnSh":{{"command":"{}"}}}}}})"
                     "\n",
                     cmd);
}
