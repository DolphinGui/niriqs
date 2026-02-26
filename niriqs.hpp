#pragma once

#include "qqmlextensionplugin.h"
#include <QObject>

#include <QQmlEngineExtensionPlugin>
#include <QtQmlIntegration/qqmlintegration.h>
#include <asio/awaitable.hpp>
#include <asio/io_context.hpp>
#include <asio/local/stream_protocol.hpp>
#include <fstream>
#include <thread>

using Socket = asio::local::stream_protocol::socket;
class Niriqs : public QObject {
  Q_OBJECT
  Q_PROPERTY(QString title MEMBER _title NOTIFY titleChanged)
  Q_PROPERTY(QString notificaiton MEMBER _notif NOTIFY notify)
  QML_ELEMENT
  QML_SINGLETON

public:
  explicit Niriqs(QObject *parent = nullptr);
  ~Niriqs();

  Q_INVOKABLE void quit();
  Q_INVOKABLE void spawn(QVector<QString>);

signals:
  void titleChanged(QString title);
  void notify(QString message);

private:
  asio::awaitable<void> listen_events();

  QString _title;
  QString _notif;
  std::jthread worker;
  asio::io_context context;
  Socket eventstream, requests;
  std::mutex lock;
  std::ofstream log;
};

class NiriqsPlugin : public QQmlEngineExtensionPlugin {
  Q_OBJECT
  Q_PLUGIN_METADATA(IID "mtx.NiriqsPlugin" FILE "@metadata_file@")
  void initializeEngine(QQmlEngine *engine, const char *uri) override;
};
