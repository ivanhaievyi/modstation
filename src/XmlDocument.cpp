#include "XmlDocument.h"

#include <shlwapi.h>

using Microsoft::WRL::ComPtr;

namespace {
class Bstr
{
public:
    Bstr() = default;
    explicit Bstr(const QString &text)
        : value(SysAllocStringLen(reinterpret_cast<const OLECHAR *>(text.utf16()), UINT(text.size()))) {}
    ~Bstr() { SysFreeString(value); }
    Bstr(const Bstr &) = delete;
    Bstr &operator=(const Bstr &) = delete;

    operator BSTR() const { return value; }
    BSTR *out() { return &value; }
    QString toString() const
    {
        return QString::fromUtf16(reinterpret_cast<const char16_t *>(value), SysStringLen(value));
    }

private:
    BSTR value = nullptr;
};

DOMNodeType typeOf(const ComPtr<IXMLDOMNode> &node)
{
    DOMNodeType type = NODE_INVALID;
    if (node)
        node->get_nodeType(&type);
    return type;
}
}

bool XmlNode::isElement() const
{
    return typeOf(node) == NODE_ELEMENT;
}

bool XmlNode::isAttribute() const
{
    return typeOf(node) == NODE_ATTRIBUTE;
}

QString XmlNode::name() const
{
    Bstr value;
    if (node)
        node->get_nodeName(value.out());
    return value.toString();
}

QString XmlNode::text() const
{
    Bstr value;
    if (node)
        node->get_text(value.out());
    return value.toString();
}

QString XmlNode::xml() const
{
    Bstr value;
    if (node)
        node->get_xml(value.out());
    return value.toString();
}

QList<QPair<QString, QString>> XmlNode::attributes() const
{
    QList<QPair<QString, QString>> result;
    ComPtr<IXMLDOMNamedNodeMap> map;
    if (!node || node->get_attributes(&map) != S_OK)
        return result;
    ComPtr<IXMLDOMNode> item;
    while (map->nextNode(&item) == S_OK) {
        const XmlNode attribute(item);
        result.append({attribute.name(), attribute.text()});
    }
    return result;
}

bool XmlNode::hasAttribute(const QString &name) const
{
    ComPtr<IXMLDOMNamedNodeMap> map;
    ComPtr<IXMLDOMNode> item;
    return node && node->get_attributes(&map) == S_OK && map->getNamedItem(Bstr(name), &item) == S_OK;
}

QString XmlNode::attribute(const QString &name) const
{
    ComPtr<IXMLDOMNamedNodeMap> map;
    ComPtr<IXMLDOMNode> item;
    if (!node || node->get_attributes(&map) != S_OK || map->getNamedItem(Bstr(name), &item) != S_OK)
        return {};
    return XmlNode(item).text();
}

XmlNode XmlNode::parent() const
{
    if (isAttribute())
        return select("..").value(0);
    ComPtr<IXMLDOMNode> result;
    if (node)
        node->get_parentNode(&result);
    return XmlNode(result);
}

QList<XmlNode> XmlNode::childElements() const
{
    QList<XmlNode> result;
    ComPtr<IXMLDOMNode> child;
    if (node)
        node->get_firstChild(&child);
    while (child) {
        if (typeOf(child) == NODE_ELEMENT)
            result << XmlNode(child);
        ComPtr<IXMLDOMNode> next;
        child->get_nextSibling(&next);
        child = next;
    }
    return result;
}

QList<XmlNode> XmlNode::select(const QString &xpath, bool *ok) const
{
    QList<XmlNode> result;
    ComPtr<IXMLDOMNodeList> list;
    const bool selected = node && SUCCEEDED(node->selectNodes(Bstr(xpath), &list)) && list;
    if (ok)
        *ok = selected;
    if (!selected)
        return result;
    ComPtr<IXMLDOMNode> item;
    while (list->nextNode(&item) == S_OK)
        result << XmlNode(item);
    return result;
}

void XmlNode::setText(const QString &text)
{
    if (node)
        node->put_text(Bstr(text));
}

void XmlNode::setAttribute(const QString &name, const QString &value)
{
    ComPtr<IXMLDOMElement> element;
    if (!node || FAILED(node.As(&element)))
        return;
    VARIANT variant;
    VariantInit(&variant);
    const Bstr text(value);
    variant.vt = VT_BSTR;
    variant.bstrVal = text;
    element->setAttribute(Bstr(name), variant);
}

XmlNode XmlNode::insert(const XmlNode &child, const XmlNode &before)
{
    ComPtr<IXMLDOMNode> copy;
    ComPtr<IXMLDOMNode> inserted;
    if (!node || !child.node || FAILED(child.node->cloneNode(VARIANT_TRUE, &copy)))
        return {};
    VARIANT position;
    VariantInit(&position);
    if (before.node) {
        position.vt = VT_UNKNOWN;
        position.punkVal = before.node.Get();
    }
    node->insertBefore(copy.Get(), position, &inserted);
    return XmlNode(inserted);
}

XmlNode XmlNode::append(const XmlNode &child)
{
    return insert(child, {});
}

XmlNode XmlNode::prepend(const XmlNode &child)
{
    ComPtr<IXMLDOMNode> first;
    if (node)
        node->get_firstChild(&first);
    return insert(child, XmlNode(first));
}

XmlNode XmlNode::insertBefore(const XmlNode &sibling)
{
    return parent().insert(sibling, *this);
}

XmlNode XmlNode::insertAfter(const XmlNode &sibling)
{
    ComPtr<IXMLDOMNode> next;
    if (node)
        node->get_nextSibling(&next);
    return parent().insert(sibling, XmlNode(next));
}

XmlNode XmlNode::replaceWith(const XmlNode &replacement)
{
    const XmlNode result = insertBefore(replacement);
    if (!result.isNull())
        remove();
    return result;
}

void XmlNode::remove()
{
    const XmlNode owner = parent();
    if (owner.isNull())
        return;
    if (isAttribute()) {
        ComPtr<IXMLDOMElement> element;
        if (SUCCEEDED(owner.node.As(&element)))
            element->removeAttribute(Bstr(name()));
        return;
    }
    ComPtr<IXMLDOMNode> removed;
    owner.node->removeChild(node.Get(), &removed);
}

bool XmlDocument::load(const QByteArray &data, bool allowDtd)
{
    document.Reset();
    problem.clear();

    ComPtr<IXMLDOMDocument3> created;
    if (FAILED(CoCreateInstance(__uuidof(DOMDocument60), nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&created)))) {
        problem = "Windows could not start its XML reader";
        return false;
    }
    created->put_async(VARIANT_FALSE);
    created->put_validateOnParse(VARIANT_FALSE);
    created->put_resolveExternals(VARIANT_FALSE);
    created->put_preserveWhiteSpace(VARIANT_TRUE);
    if (allowDtd) {
        VARIANT prohibit;
        VariantInit(&prohibit);
        prohibit.vt = VT_BOOL;
        prohibit.boolVal = VARIANT_FALSE;
        created->setProperty(Bstr("ProhibitDTD"), prohibit);
    }

    ComPtr<IStream> stream;
    stream.Attach(SHCreateMemStream(reinterpret_cast<const BYTE *>(data.constData()), UINT(data.size())));
    VARIANT source;
    VariantInit(&source);
    source.vt = VT_UNKNOWN;
    source.punkVal = stream.Get();
    VARIANT_BOOL loaded = VARIANT_FALSE;
    if (!stream || created->load(source, &loaded) != S_OK || loaded != VARIANT_TRUE) {
        ComPtr<IXMLDOMParseError> parseError;
        long line = 0;
        Bstr reason;
        if (SUCCEEDED(created->get_parseError(&parseError)) && parseError) {
            parseError->get_line(&line);
            parseError->get_reason(reason.out());
        }
        problem = QString("line %1: %2").arg(line).arg(reason.toString().trimmed());
        return false;
    }
    document = created;
    return true;
}

XmlNode XmlDocument::root() const
{
    ComPtr<IXMLDOMElement> element;
    ComPtr<IXMLDOMNode> node;
    if (document && document->get_documentElement(&element) == S_OK)
        element.As(&node);
    return XmlNode(node);
}

QList<XmlNode> XmlDocument::select(const QString &xpath, bool *ok) const
{
    ComPtr<IXMLDOMNode> node;
    if (document)
        document.As(&node);
    return XmlNode(node).select(xpath, ok);
}
