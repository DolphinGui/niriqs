#include "events.hpp"
#include <cstdio>

static Window parse_window(nlohmann::json::value_type const &);

Event parse_event(std::string_view s) {
  using js = nlohmann::json;
  auto json = js::parse(s);
  printf("parsing event\n");
  if (auto e = json["WindowFocusChanged"]; !e.is_null()) {
    if (!e["id"].is_number())
      return {WindowFocus{.id = std::nullopt}};
    else
      return {WindowFocus{.id = e["id"]}};
  } else if (auto windows = json["WindowsChanged"]["windows"];
             not windows.is_null()) {
    if (not windows.is_array()) {
      std::println(stderr, "WindowsChanged is not an array!");
      return {};
    }
    return {WindowsChanged{windows | std::views::transform([](auto &p) {
                             return parse_window(p);
                           }) |
                           std::ranges::to<std::vector>()}};
  } else if (auto win = json["WindowOpenedOrChanged"]["window"];
             not win.is_null()) {
    return {WindowOpenedOrChanged{parse_window(win)}};
  }
  return {};
}

Response parse_response(std::string_view s) {
  using js = nlohmann::json;
  auto json = js::parse(s);
  auto e = json["Ok"];
  if (e.is_null()) {
    std::println(stderr, "ok null");
    return {};
  }
  if (auto window = e.find("FocusedWindow"); window != e.end()) {
    if (window->is_null()) {
      std::println(stderr, "FocusedWindow is null!");
      return {FocusResponse{{.null = true}}};
    }
    return {FocusResponse{parse_window(*window)}};
  } else {
    return {};
  }
}

Window parse_window(nlohmann::json::value_type const &window) {
  if (window.is_null()) {
    std::println(stderr, "window null");
    return {FocusResponse{{.null = true}}};
  }
  uint32_t id = window["id"];
  std::string title = window["title"];
  std::string app_id = window["app_id"];
  uint32_t pid = window["pid"];
  uint32_t workspace_id = window["workspace_id"];
  bool is_focused = window["is_focused"];
  bool is_floating = window["is_floating"];
  return Window{.id = id,
                .pid = pid,
                .workspace_id = workspace_id,
                .title = title,
                .app_id = app_id,
                .is_focused = is_focused,
                .is_floating = is_floating};
}
