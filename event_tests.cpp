#include "events.hpp"

#include <catch2/catch_test_macros.hpp>
#include <string_view>
#include <variant>

using namespace std::string_view_literals;

TEST_CASE("WindowFocus is parsed", "[WindowFocus]") {
  constexpr auto focus_json = R"({"WindowFocusChanged":{"id":2}})"
                              "\n"sv;
  auto event = parse_event(focus_json);
  REQUIRE(std::holds_alternative<WindowFocus>(event));
  auto focus = std::get<WindowFocus>(event);
  REQUIRE(focus.id == 2);
}

TEST_CASE("FocusResponse app_id is parsed", "[FocusResponse]") {
  constexpr auto focus_response_json =
      R"({"Ok":{"FocusedWindow":{"id":2,"title":"socat STDIO \"$NIRI_SOCKET\"","app_id":"kitty","pid":1256,"workspace_id":1,"is_focused":true,"is_floating":false,"is_urgent":false,"layout":{"pos_in_scrolling_layout":[1,1],"tile_size":[756.0,818.4],"window_size":[756,818],"tile_pos_in_workspace_view":null,"window_offset_in_tile":[0.0,0.0]},"focus_timestamp":{"secs":4216,"nanos":413858162}}}})"
      "\n"sv;
  auto res = parse_response(focus_response_json);
  REQUIRE(res.index() == 1);
  auto fres = std::get<1>(res);
  REQUIRE(fres.id == 2);
  REQUIRE(fres.app_id == "kitty");
}

TEST_CASE("FocusResponse can be null", "[FocusResponse]") {
  constexpr auto nullfocus = R"({"Ok":{"FocusedWindow":null}})";
  auto a = parse_response(std::string(nullfocus));
  REQUIRE(a.index() == 1);
  auto nres = std::get<FocusResponse>(a);
  REQUIRE(nres.null == true);
}

TEST_CASE("WindowsChanged is parsed", "[WindowFocus]") {
  constexpr auto windowchange =
      R"({"WindowsChanged":{"windows":[{"id":2,"title":"Passwords.kdbx [Locked] - KeePassXC","app_id":"org.keepassxc.KeePassXC","pid":1024,"workspace_id":1,"is_focused":false,"is_floating":false,"is_urgent":false,"layout":{"pos_in_scrolling_layout":[1,1],"tile_size":[800.0,818.4],"window_size":[800,818],"tile_pos_in_workspace_view":null,"window_offset_in_tile":[0.0,0.0]},"focus_timestamp":{"secs":13,"nanos":600552370}},{"id":7,"title":"Recipe Parameters - Just Programmer's Manual — Mozilla Firefox","app_id":"firefox","pid":19017,"workspace_id":1,"is_focused":false,"is_floating":false,"is_urgent":false,"layout":{"pos_in_scrolling_layout":[3,1],"tile_size":[1520.0,818.4],"window_size":[1520,818],"tile_pos_in_workspace_view":null,"window_offset_in_tile":[0.0,0.0]},"focus_timestamp":{"secs":1139,"nanos":252163687}},{"id":5,"title":"#random | SJSU Robotics - Discord","app_id":"discord","pid":1022,"workspace_id":1,"is_focused":false,"is_floating":false,"is_urgent":false,"layout":{"pos_in_scrolling_layout":[4,1],"tile_size":[800.0,818.4],"window_size":[800,818],"tile_pos_in_workspace_view":null,"window_offset_in_tile":[0.0,0.0]},"focus_timestamp":{"secs":527,"nanos":379256043}},{"id":4,"title":"socat STDIO $NIRI_SOCKET","app_id":"kitty","pid":1132,"workspace_id":1,"is_focused":true,"is_floating":false,"is_urgent":false,"layout":{"pos_in_scrolling_layout":[2,1],"tile_size":[1520.0,818.4],"window_size":[1520,818],"tile_pos_in_workspace_view":null,"window_offset_in_tile":[0.0,0.0]},"focus_timestamp":{"secs":1806,"nanos":755494672}}]}})";
  auto winchange = parse_event(windowchange);
  REQUIRE(std::holds_alternative<WindowsChanged>(winchange));
  auto change = std::get<WindowsChanged>(winchange);
  REQUIRE(change.size() == 4);
  REQUIRE(change[3].is_focused == true);
}

TEST_CASE("WindowChangeOrOpen is parsed", "[WindowChangeOrOpen]") {
  constexpr auto windowchangeoropen =
      R"({"WindowOpenedOrChanged":{"window":{"id":2,"title":"~/dev/niriqs","app_id":"kitty","pid":263604,"workspace_id":1,"is_focused":true,"is_floating":false,"is_urgent":false,"layout":{"pos_in_scrolling_layout":[1,1],"tile_size":[756.0,818.4],"window_size":[756,818],"tile_pos_in_workspace_view":null,"window_offset_in_tile":[0.0,0.0]},"focus_timestamp":{"secs":11039,"nanos":999368432}}}})";
  auto changeoropen = parse_event(windowchangeoropen);
  REQUIRE(std::holds_alternative<WindowOpenedOrChanged>(changeoropen));
  auto ch = std::get<WindowOpenedOrChanged>(changeoropen);
  REQUIRE(ch.title == "~/dev/niriqs");
}
