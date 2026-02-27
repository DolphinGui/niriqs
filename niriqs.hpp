#pragma once

#include "qqmlextensionplugin.h"
#include <QObject>

#include <QQmlEngineExtensionPlugin>
#include <QtQmlIntegration/qqmlintegration.h>
#include <fstream>
#include <thread>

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
  void listen_events();

  QString _title;
  QString _notif;
  int events, actions;
  std::ofstream log;
  std::jthread worker;
};
