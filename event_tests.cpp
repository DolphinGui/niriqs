#include "events.hpp"

#include <cassert>
#include <string_view>
#include <variant>

using namespace std::string_view_literals;

constexpr auto focus_json = "{\"WindowFocusChanged\":{\"id\":2}}\n"sv;
constexpr auto focus_response_json =
    R"({"Ok":{"FocusedWindow":{"id":2,"title":"socat STDIO \"$NIRI_SOCKET\"","app_id":"kitty","pid":1256,"workspace_id":1,"is_focused":true,"is_floating":false,"is_urgent":false,"layout":{"pos_in_scrolling_layout":[1,1],"tile_size":[756.0,818.4],"window_size":[756,818],"tile_pos_in_workspace_view":null,"window_offset_in_tile":[0.0,0.0]},"focus_timestamp":{"secs":4216,"nanos":413858162}}}})"
    "\n"sv;

constexpr auto nullfocus = R"({"Ok":{"FocusedWindow":null}})";

int main() {
  auto event = parse_event(std::string(focus_json));
  assert(std::holds_alternative<WindowFocus>(event));
  auto focus = std::get<WindowFocus>(event);
  assert(focus.id == 2);

  auto res = parse_response<FocusResponse>(std::string(focus_response_json));
  assert(res.has_value());
  auto fres = res.value();
  auto a = parse_response<FocusResponse>(std::string(nullfocus));
  assert(!a.has_value());
  assert(fres.id == 2 && fres.app_id == "kitty");
}
