#include "niriqs.hpp"

#include "asio/awaitable.hpp"
#include "events.hpp"
#include "qtmetamacros.h"
#include <asio/buffer.hpp>
#include <asio/co_spawn.hpp>
#include <asio/defer.hpp>
#include <asio/detached.hpp>
#include <asio/read_until.hpp>
#include <asio/use_awaitable.hpp>
#include <asio/write.hpp>
#include <fstream>
#include <optional>
#include <stdexcept>
#include <thread>

asio::awaitable<void> Niriqs::listen_events() {
  std::string buf;
  buf.reserve(256);
  emit titleChanged("Titletitle");
  std::ofstream log("/tmp/niriqs.log");

  co_await asio::async_write(eventstream, asio::buffer("\"EventStream\""),
                             asio::use_awaitable);
  log << "Starting eventstream\n";
  for (;;) {
    co_await asio::async_read_until(eventstream, asio::dynamic_buffer(buf),
                                    '\n', asio::use_awaitable);
    log << "Got event: " << buf;
    auto event = parse_event(buf);
    if (auto _ = std::get_if<WindowFocus>(&event)) {
      buf.clear();
      Socket s(context);
      s.open();
      s.connect(eventstream.local_endpoint());
      co_await asio::async_write(s, asio::buffer("\"FocusedWindow\""),
                                 asio::use_awaitable);
      co_await asio::async_read_until(s, asio::dynamic_buffer(buf), '\n',
                                      asio::use_awaitable);
      auto a = parse_response<FocusResponse>(buf);
      if (!a.has_value())
        continue;
      emit titleChanged(a->title.data());
    }
  }
}

Niriqs::Niriqs(QObject *parent)
    : QObject(parent), eventstream(this->context), requests(this->context) {
  log = std::ofstream("/tmp/niriqs0.log");
  auto socket_path = std::getenv("NIRI_SOCKET");
  if (!socket_path)
    throw std::runtime_error("Could not find niri socket");
  log << "opening socket of path " << socket_path << '\n';
  log.flush();
  eventstream.open();
  eventstream.connect(socket_path);
  requests.open();
  requests.connect(socket_path);
  emit titleChanged("Niri quickshell");
  worker = std::jthread([this] {
    asio::co_spawn(context, listen_events(), asio::detached);
    this->context.run();
  });
}

Niriqs::~Niriqs() { this->context.stop(); }

Q_INVOKABLE void Niriqs::quit() {
  log << "Quit requested\n";
  asio::defer(this->context, [this] {
    std::string msg = R"({"Action":{"Quit":{"skip_confirmation":true}}})"
                      "\n";
    asio::write(this->requests, asio::buffer(msg));
  });
}

Q_INVOKABLE void Niriqs::spawn(QVector<QString>) {
  // TODO
}
