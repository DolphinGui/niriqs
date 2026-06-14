#include "events.hpp"

#include <print>
#include <stdexcept>
#include <string_view>
#include <variant>

using namespace std::string_view_literals;

constexpr auto focus_json = R"({"WindowFocusChanged":{"id":2}})"
                            "\n"sv;
constexpr auto focus_response_json =
    R"({"Ok":{"FocusedWindow":{"id":2,"title":"socat STDIO \"$NIRI_SOCKET\"","app_id":"kitty","pid":1256,"workspace_id":1,"is_focused":true,"is_floating":false,"is_urgent":false,"layout":{"pos_in_scrolling_layout":[1,1],"tile_size":[756.0,818.4],"window_size":[756,818],"tile_pos_in_workspace_view":null,"window_offset_in_tile":[0.0,0.0]},"focus_timestamp":{"secs":4216,"nanos":413858162}}}})"
    "\n"sv;

constexpr auto nullfocus = R"({"Ok":{"FocusedWindow":null}})";

void ASSERT(bool b) {
  if (!b)
    throw std::runtime_error("assert failed");
}

int main() {
  auto event = parse_event(focus_json);
  ASSERT(std::holds_alternative<WindowFocus>(event));
  auto focus = std::get<WindowFocus>(event);

  ASSERT(focus.id == 2);
  auto res = parse_response(focus_response_json);
  ASSERT(res.index() == 1);
  auto fres = std::get<1>(res);
  ASSERT(fres.id == 2 && fres.app_id == "kitty");

  auto a = parse_response(std::string(nullfocus));
  ASSERT(a.index() == 1);
  auto nres = std::get<1>(a);
  ASSERT(nres.null == true);
}
