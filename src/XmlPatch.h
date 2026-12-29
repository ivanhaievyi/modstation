#ifndef MODSTATION_XMLPATCH_H
#define MODSTATION_XMLPATCH_H

#include "XmlDocument.h"

struct PatchTarget
{
    XmlNode node;
    QString problem;
    bool optional = false;
};

bool isPatch(const XmlDocument &document);
PatchTarget findTarget(const XmlDocument &document, const XmlNode &operation);
QList<XmlNode> applyOperation(XmlNode target, const XmlNode &operation);
void applyPatch(XmlDocument &document, const XmlDocument &patch);
void mergeCollection(XmlDocument &document, const XmlDocument &addition);

#endif
