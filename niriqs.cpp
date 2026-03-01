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
#include <fstream>
#include <optional>
#include <qchronotimer.h>
#include <stdexcept>
#include <string>
#include <thread>

#include <asio.hpp>

struct Niriqs::Internal {
  using Socket = asio::local::stream_protocol::socket;
  asio::io_context context;
  Socket actions, events;
  asio::streambuf action_buf;
  using Strand = asio::strand<
      asio::io_context::basic_executor_type<std::allocator<void>, 0>>;
  Strand action_strand;
  std::ofstream log0, log1;
  QChronoTimer timer;

  Internal(QObject *parent)
      : actions(context), events(context),
        action_strand(asio::make_strand(context)), timer(parent) {
    auto enable = std::string_view(std::getenv("NIRIQS_LOG"));
    if (!enable.empty()) {
      log0.open("/tmp/niriqs0.log");
      log1.open("/tmp/niriqs1.log");
    }
  }

  asio::awaitable<void> listen(Niriqs *n) {
    using namespace asio;
    streambuf buf;
    std::istream is(&buf);
    log1 << "starting event stream" << std::endl;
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
        log1 << "Json parsing \"" << line << "\" error: " << e.what()
             << std::endl;
      }
    }
  }

  asio::awaitable<void> listen_title(Niriqs *n) {
    using namespace asio;
    using namespace chrono;
    // for some reason niri needs a little time to wake up
    auto start = steady_clock::now();
    std::string line;
    for (;;) {
      try {
        auto time = steady_clock::now() - start;
        log1 << "polling title" << std::endl;
        line = co_await request("\"FocusedWindow\"\n");
        log1 << "got response " << line << std::endl;
        auto a = parse_response<FocusResponse>(line);
        if (!a.has_value()) {
          log1 << "No title" << std::endl;
          n->send_title("Niri");
        } else {
          log1 << duration_cast<seconds>(time) << ": got title " << a->title
               << std::endl;
          n->send_title(QString::fromStdString(a->title));
        }
        steady_timer t(context, milliseconds(100));
        co_await t.async_wait();
      } catch (...) {
        log1 << "Json parsing \"" << line << "\" error" << std::endl;
      }
    }
  }

  asio::awaitable<std::string> request(std::string req) {
    co_await asio::dispatch(action_strand, asio::use_awaitable);
    log1 << "writing " << req << std::endl;
    co_await async_write(actions, asio::buffer(req), asio::transfer_all());
    log1 << "reading response" << std::endl;
    co_await async_read_until(actions, action_buf, '\n');
    std::istream is(&action_buf);
    std::string result;
    result.reserve(50);
    std::getline(is, result);
    log1 << "response: " << result << std::endl;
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
  s->log0 << "connecting to " << socket_path << std::endl;
  asio::co_spawn(s->context, s->start(this, socket_path), asio::detached);
  connect(&s->timer, &QChronoTimer::timeout, this, &Niriqs::poll);
  s->log0 << "attached timer" << std::endl;
  using namespace std::chrono_literals;
  s->timer.setInterval(1ms);
  s->timer.start();
  send_title("Niri Quickshell");
  s->log0 << "done with construction" << std::endl;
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
  s->log0 << "Quit requested\n";
  using namespace std::string_view_literals;
  constexpr auto quit = R"({"Action":{"Quit":{"skip_confirmation":true}}})"
                        "\n"sv;
  asio::co_spawn(s->context, s->request(std::string(quit)), asio::use_future);
}

Q_INVOKABLE void Niriqs::spawn(QVector<QString>) {
  // TODO
}
