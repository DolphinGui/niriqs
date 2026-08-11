#pragma once

#include <nlohmann/json.hpp>
#include <optional>
#include <print>
#include <ranges>
#include <variant>

struct WindowFocus {
  std::optional<uint32_t> id;
};

struct Window {
  uint32_t id, pid, workspace_id;
  std::string title, app_id;
  bool is_focused;
  bool is_floating;
  bool null = false;
};

struct FocusResponse : public Window {};

struct WindowsChanged : public std::vector<Window> {};

struct WindowOpenedOrChanged : public Window{};

using Event = std::variant<std::monostate, WindowFocus, WindowsChanged, WindowOpenedOrChanged>;

using Response = std::variant<std::monostate, FocusResponse>;

Event parse_event(std::string_view s);

Response parse_response(std::string_view s);

inline std::string ActionSpawnSh(std::string cmd) {
  return std::format(R"({{"Action":{{"SpawnSh":{{"command":"{}"}}}}}})"
                     "\n",
                     cmd);
}
