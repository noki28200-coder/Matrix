#pragma once
#include "game.h"
#include <QJsonObject>
#include <QString>
#include <vector>

bool readSnapshot(const QJsonObject &snapshot, std::vector<std::vector<double>> &matrix,
                  GraphResult &graph, QString &error);
bool exportReport(const QString &path, const QJsonObject &snapshot, QString &error);
