#ifndef MODSTATION_MODCHANGES_H
#define MODSTATION_MODCHANGES_H

#include "GameData.h"

#include <atomic>

struct ModChange
{
    QString kind;
    QString item;
    QString what;
    QString before;
    QString after;
    QString file;
    QString note;
    QString beforeCode;
    QString afterCode;
};

extern const QString notAppliedKind;

QList<ModChange> readModChanges(const GameData &game, const ModInfo &mod, const std::atomic_bool &cancelled);

#endif
