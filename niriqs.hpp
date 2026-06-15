#pragma once

#include "qqmlextensionplugin.h"
#include <QObject>

#include <QQmlEngineExtensionPlugin>
#include <QtQmlIntegration/qqmlintegration.h>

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
  Q_INVOKABLE void spawn_sh(QString);

signals:
  void titleChanged(QString title);
  void notify(QString message);

private slots:
  void poll();

private:
  void send_title(QString s);
  QString _title;
  QString _notif;
  struct Internal;
  std::unique_ptr<Internal> s;
};
