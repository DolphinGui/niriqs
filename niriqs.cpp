#include "niriqs.hpp"

#include "events.hpp"
#include "qtmetamacros.h"
#include <QChronoTimer>
#include <asio/co_spawn.hpp>
#include <asio/completion_condition.hpp>
#include <asio/dispatch.hpp>
#include <asio/local/stream_protocol.hpp>
#include <asio/read_until.hpp>
#include <asio/steady_timer.hpp>
#include <asio/strand.hpp>
#include <bits/fs_fwd.h>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fmt/format.h>
#include <fstream>
#include <qchronotimer.h>
#include <stdexcept>
#include <string>

#include <asio.hpp>
#include <variant>

template <class... Ts> struct overloads : Ts... {
  using Ts::operator()...;
};

struct Niriqs::Internal {
  using Socket = asio::local::stream_protocol::socket;
  asio::io_context context;
  Socket actions, events;
  asio::streambuf action_buf;
  using Strand = asio::strand<
      asio::io_context::basic_executor_type<std::allocator<void>, 0>>;
  Strand action_strand;
  FILE *logfile = nullptr;
  QChronoTimer timer;

  Internal(QObject *parent)
      : actions(context), events(context),
        action_strand(asio::make_strand(context)), timer(parent) {
    logfile = fopen("/tmp/niriqs.log", "w");
    fprintf(logfile, "fdsafe\n");
    fflush(logfile);
  }

  template <typename... Args>
  void dbg(fmt::format_string<Args...> str, Args... args) {
    if (logfile) {
      fmt::println(logfile, str, std::forward<Args>(args)...);
      fflush(logfile);
    }
  }

  asio::awaitable<void> listen(Niriqs *n) {
    using namespace asio;
    streambuf buf;
    std::istream is(&buf);
    dbg("Starting event stream");
    co_await async_write(events, buffer("\"EventStream\"\n"), transfer_all());
    std::string line;
    line.reserve(256);
    for (;;) {
      try {
        line.clear();
        co_await async_read_until(events, buf, '\n');
        std::getline(is, line);
        dbg("Got line {}: ", line);
        auto event = parse_event(line);
        if (std::get_if<WindowFocus>(&event)) {
          co_await send("\"FocusedWindow\"");
        } else if (auto w = std::get_if<WindowOpenedOrChanged>(&event)) {
          n->send_title(QString::fromStdString(w->title));
        } else if (auto ws = std::get_if<WindowsChanged>(&event)) {
          for (auto const &w : *ws) {
            if (w.is_focused) {
              n->send_title(QString::fromStdString(w.title));
              break;
            }
          }
        }

      } catch (nlohmann::json::parse_error const &e) {
        dbg("Json parsing error \"{}\" error: {}", line, e.what());
      }
    }
  }

  [[nodiscard]]
  asio::awaitable<void> send(std::string req) {
    dbg("Sent {}", req);
    req += ('\n');
    co_await asio::dispatch(action_strand);
    co_await async_write(actions, asio::buffer(req), asio::transfer_all());
  }

  asio::awaitable<void> listen_responses(Niriqs *n) {
    using namespace asio;
    using namespace chrono;
    // for some reason niri needs a little time to wake up
    std::string line;
    for (;;) {
      auto len = co_await async_read_until(actions, action_buf, '\n');
      std::istream is(&action_buf);
      std::string result;
      result.reserve(len);
      std::getline(is, result);
      dbg("got response {}", result);
      auto response = parse_response(result);
      const auto visitor = overloads{
          [&](std::monostate) { dbg("Unknown response: {}", result); },
          [&](FocusResponse const &f) {
            if (f.null)
              n->send_title(QString());
            else
              n->send_title(QString::fromStdString(f.title));
          }};
      std::visit(visitor, response);
    }
  }

  asio::awaitable<void> start(Niriqs *n, const char *path) {
    co_await actions.async_connect(path);
    co_await events.async_connect(path);
    if (!actions.is_open())
      throw std::runtime_error("Could not open actions socket");
    if (!events.is_open())
      throw std::runtime_error("Could not open events socket");

    asio::co_spawn(context, listen(n), asio::detached);
    asio::co_spawn(context, listen_responses(n), asio::detached);
    asio::co_spawn(context, run_startup(), asio::detached);
  }

  asio::awaitable<void> run_startup() {
    using namespace std::chrono_literals;
    asio::steady_timer timer(context);
    timer.expires_after(1s);
    co_await timer.async_wait();

    namespace fs = std::filesystem;
    fs::path cfg;
    if (const char *cfg_dir = std::getenv("XDG_CONFIG_HOME")) {
      cfg = cfg_dir;
    } else {
      const char *home = std::getenv("HOME");
      cfg = home;
      cfg /= ".config";
    }
    auto autorun = fs::absolute(cfg / "niriqs" / "autorun.txt");
    if (!fs::exists(autorun)) {
      dbg("No autorun file at {}", autorun.c_str());
      co_return;
    }
    std::ifstream autorunf(autorun);
    std::string line;
    while (std::getline(autorunf, line)) {
      if (line.empty())
        continue;
      dbg("Executing {}", line);
      co_await send(ActionSpawnSh(line));
    }
  }
};

Niriqs::Niriqs(QObject *parent) : QObject(parent) {
  auto socket_path = std::getenv("NIRI_SOCKET");
  if (!socket_path)
    throw std::runtime_error("Could not find niri socket");
  s = std::make_unique<Internal>(this);
  s->dbg("Connecting to {}", socket_path);
  asio::co_spawn(s->context, s->start(this, socket_path), asio::detached);
  connect(&s->timer, &QChronoTimer::timeout, this, &Niriqs::poll);
  s->dbg("Attached timer");
  using namespace std::chrono_literals;
  s->timer.setInterval(10ms);
  s->timer.start();
  send_title("Niri Quickshell");
  s->dbg("Done with construction");
}

Niriqs::~Niriqs() = default;

void Niriqs::send_title(QString str) {
  if (str == _title)
    return;
  _title = std::move(str);
  emit titleChanged(str);
}

void Niriqs::poll() { this->s->context.poll(); }

Q_INVOKABLE void Niriqs::quit() {
  s->dbg("Quit requested");
  using namespace std::string_view_literals;
  constexpr auto quit = R"({"Action":{"Quit":{"skip_confirmation":true}}})";
  asio::co_spawn(s->context, s->send(quit), asio::use_future);
}

Q_INVOKABLE void Niriqs::spawn(QVector<QString>) {
  // TODO
}
Q_INVOKABLE void Niriqs::spawn_sh(QString cmd) {
  s->dbg("invoking {}", cmd.toStdString());
  asio::co_spawn(s->context, s->send(ActionSpawnSh(cmd.toStdString())),
                 asio::use_future);
}
