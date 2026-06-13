#include "niriqs.hpp"

#include "events.hpp"
#include "qtmetamacros.h"
#include <QChronoTimer>
#include <asio/co_spawn.hpp>
#include <asio/completion_condition.hpp>
#include <asio/local/stream_protocol.hpp>
#include <asio/read_until.hpp>
#include <asio/strand.hpp>
#include <chrono>
#include <fmt/format.h>
#include <optional>
#include <qchronotimer.h>
#include <stdexcept>
#include <string>

#include <asio.hpp>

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
    auto enable = std::getenv("NIRIQS_LOG");
    if (!enable) {
      fopen("/tmp/niriqs.log", "w");
    }
  }

  template <typename... Args>
  void dbg(fmt::format_string<Args...> str, Args... args) {
    if (logfile)
      fmt::println(logfile, str, std::forward<Args>(args)...);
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
        auto event = parse_event(line);
        if (std::get_if<WindowFocus>(&event)) {
          auto focus = co_await request("\"FocusedWindow\"\n");
          auto a = parse_response<FocusResponse>(focus);
          if (!a.has_value())
            continue;
          n->send_title(QString::fromStdString(a->title));
        }

      } catch (nlohmann::json::parse_error const &e) {
        dbg("Json parsing error \"{}\" error: {}", line, e.what());
      }
    }
  }

  asio::awaitable<void> listen_title(Niriqs *n) {
    using namespace asio;
    using namespace chrono;
    // for some reason niri needs a little time to wake up
    std::string line;
    for (;;) {
      try {
        dbg("Polling title");
        line = co_await request("\"FocusedWindow\"\n");
        dbg("Got response: {}", line);
        auto a = parse_response<FocusResponse>(line);
        if (!a.has_value()) {
          dbg("No title");
          n->send_title("Niri");
        } else {
          dbg("Got title {}", a->title);
          n->send_title(QString::fromStdString(a->title));
        }
        steady_timer t(context, milliseconds(100));
        co_await t.async_wait();
      } catch (...) {
        dbg("Json parsing error \"{}\"", line);
      }
    }
  }

  asio::awaitable<std::string> request(std::string req) {
    co_await asio::dispatch(action_strand, asio::use_awaitable);
    dbg("Writing {}", req);
    co_await async_write(actions, asio::buffer(req), asio::transfer_all());
    dbg("Reading response");
    co_await async_read_until(actions, action_buf, '\n');
    std::istream is(&action_buf);
    std::string result;
    result.reserve(50);
    std::getline(is, result);
    dbg("Read response: {}", result);
    co_return result;
  }

  asio::awaitable<void> start(Niriqs *n, const char *path) {
    co_await actions.async_connect(path);
    co_await events.async_connect(path);
    if (!actions.is_open())
      throw std::runtime_error("Could not open actions socket");
    if (!events.is_open())
      throw std::runtime_error("Could not open events socket");

    // asio::co_spawn(context, listen(n), asio::detached);
    asio::co_spawn(context, listen_title(n), asio::detached);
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
  s->timer.setInterval(1ms);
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
  constexpr auto quit = R"({"Action":{"Quit":{"skip_confirmation":true}}})"
                        "\n"sv;
  asio::co_spawn(s->context, s->request(std::string(quit)), asio::use_future);
}

Q_INVOKABLE void Niriqs::spawn(QVector<QString>) {
  // TODO
}
