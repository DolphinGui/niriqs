#pragma once

#include <nlohmann/json.hpp>
#include <optional>
#include <variant>

struct WindowFocus {
  std::optional<uint32_t> id;
};

struct FocusResponse {
  uint32_t id, pid, workspace_id;
  std::string title, app_id;
};

using Event = std::variant<std::monostate, WindowFocus>;

inline Event parse_event(std::string const &s) {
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

template <typename T> std::optional<T> parse_response(std::string const &);

template <>
inline std::optional<FocusResponse>
parse_response<FocusResponse>(std::string const &s) {
  using js = nlohmann::json;
  auto json = js::parse(s);
  if (auto e = json["Ok"]; !e.is_null()) {
    auto window = e["FocusedWindow"];
    if (window.is_null())
      return {};
    uint32_t id = window["id"];
    std::string title = window["title"];
    std::string app_id = window["app_id"];
    uint32_t pid = window["pid"];
    uint32_t workspace_id = window["workspace_id"];
    return {FocusResponse{id, pid, workspace_id, std::move(title),
                          std::move(app_id)}};
  }
  return {};
}
