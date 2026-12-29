#ifndef MODSTATION_XMLDOCUMENT_H
#define MODSTATION_XMLDOCUMENT_H

#include <QByteArray>
#include <QList>
#include <QPair>
#include <QString>

#include <windows.h>
#include <msxml6.h>
#include <wrl/client.h>

class XmlNode
{
public:
    XmlNode() = default;
    explicit XmlNode(Microsoft::WRL::ComPtr<IXMLDOMNode> node) : node(node) {}

    bool isNull() const { return !node; }
    bool isElement() const;
    bool isAttribute() const;
    QString name() const;
    QString text() const;
    QString xml() const;
    QString attribute(const QString &name) const;
    bool hasAttribute(const QString &name) const;
    QList<QPair<QString, QString>> attributes() const;

    XmlNode parent() const;
    QList<XmlNode> childElements() const;
    QList<XmlNode> select(const QString &xpath, bool *ok = nullptr) const;

    void setText(const QString &text);
    void setAttribute(const QString &name, const QString &value);
    XmlNode append(const XmlNode &child);
    XmlNode prepend(const XmlNode &child);
    XmlNode insertBefore(const XmlNode &sibling);
    XmlNode insertAfter(const XmlNode &sibling);
    XmlNode replaceWith(const XmlNode &replacement);
    void remove();

private:
    XmlNode insert(const XmlNode &child, const XmlNode &before);

    Microsoft::WRL::ComPtr<IXMLDOMNode> node;
};

class XmlDocument
{
public:
    bool load(const QByteArray &data, bool allowDtd = false);
    bool isNull() const { return !document; }
    QString error() const { return problem; }
    XmlNode root() const;
    QList<XmlNode> select(const QString &xpath, bool *ok = nullptr) const;

private:
    Microsoft::WRL::ComPtr<IXMLDOMDocument3> document;
    QString problem;
};

#endif
