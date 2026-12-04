#pragma once
#include <QString>

bool usesLocalKeychain(const QString &host, int port, const QString &database, const QString &user);
bool readLocalPassword(QString &password, QString &error);
