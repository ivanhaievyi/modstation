#ifndef MODSTATION_GAMEFOLDER_H
#define MODSTATION_GAMEFOLDER_H

#include <QString>

namespace GameFolder {
QString find();
bool isValid(const QString &folder);
void remember(const QString &folder);
}

#endif
