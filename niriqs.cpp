#include "niriqs.hpp"

#include "events.hpp"
#include "qtmetamacros.h"
#include <fcntl.h>
#include <optional>
#include <stdexcept>
#include <string>
#include <thread>
#include <unistd.h>
#include <unistdio.h>

void getline(int sock, std::string &buffer) {
  buffer.resize(256);
  int readlen = 0;
  while (true) {
    int r = read(sock, buffer.data() + readlen, buffer.size() - readlen);
    if (r < 0)
      throw std::runtime_error("Failed to read socket");
    readlen += r;
    if (r < buffer.size()) {
      break;
    }
    buffer.resize(buffer.size() * 2);
  };
  buffer.resize(readlen);
}

void post(int sock, std::string_view req) {
  int writelen = 0;
  do {
    int i = write(sock, req.data() + writelen, req.size() - writelen);
    if (i < 0)
      throw std::runtime_error("Failed to write to socket");
    writelen += i;
  } while (writelen < req.size());
}

void Niriqs::listen_events() {
  using namespace std::string_view_literals;
  std::string buf;
  buf.reserve(256);
  std::ofstream log("/tmp/niriqs.log");

  log << "sending eventstream" << std::endl;
  post(events, "\"EventStream\"");
  getline(events, buf);
  log << "Got event: " << buf << std::endl;

  for (;;) {
    getline(events, buf);
    auto event = parse_event(buf);
    if (auto _ = std::get_if<WindowFocus>(&event)) {
      int ts = open(std::getenv("NIRI_SOCKET"), 0);
      post(ts, "\"FocusedWindow\"");
      getline(ts, buf);
      close(ts);
      auto a = parse_response<FocusResponse>(buf);
      if (!a.has_value())
        continue;
      emit titleChanged(a->title.data());
    }
  }
}

Niriqs::Niriqs(QObject *parent) : QObject(parent) {
  log = std::ofstream("/tmp/niriqs0.log");
  auto socket_path = std::getenv("NIRI_SOCKET");
  if (!socket_path)
    throw std::runtime_error("Could not find niri socket");
  events = open(socket_path, 0);
  if (events < 0)
    throw std::runtime_error("Could not open event socket");
  actions = open(socket_path, 0);
  if (actions < 0)
    throw std::runtime_error("Could not open action socket");

  log << "opening socket of path " << socket_path << '\n';
  log.flush();

  emit titleChanged("Niri quickshell");
  worker = std::jthread([this] { listen_events(); });
}

Niriqs::~Niriqs() = default;

Q_INVOKABLE void Niriqs::quit() {
  log << "Quit requested\n";
  using namespace std::string_view_literals;
  constexpr auto quit = R"({"Action":{"Quit":{"skip_confirmation":true}}})"sv;
  write(actions, quit.data(), quit.size());
}

Q_INVOKABLE void Niriqs::spawn(QVector<QString>) {
  // TODO
}
