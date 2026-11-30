#include "mimebytearrayattachment.h"

#include <QUrl>

namespace {

// Kelpaako nimi sellaisenaan lainausmerkkeihin otsikkoriville
bool tavallinenNimi(const QString& nimi)
{
    for(const QChar& merkki : nimi) {
        const ushort koodi = merkki.unicode();
        if( koodi < 32 || koodi > 126 || merkki == '"' || merkki == '\\')
            return false;
    }
    return true;
}

}

MimeByteArrayAttachment::MimeByteArrayAttachment(const QString& name, const QByteArray &content) :
    MimePart()
{
    this->cType = "application/octet-stream";
    this->cEncoding = Base64;
    this->content = content;

    // Content-Disposition kertoo vastaanottajan ohjelmalle, että osa on
    // liitetiedosto, sekä sen nimen ja koon (RFC 2183). Muut kuin ASCII-nimet
    // koodataan (RFC 2231 tiedostonimelle, RFC 2047 Content-Typen nimelle).
    if( tavallinenNimi(name)) {
        this->cName = name;
        addHeaderLine(QString("Content-Disposition: attachment; filename=\"%1\"; size=%2")
                      .arg(name).arg(content.size()));
    } else {
        this->cName = QString("=?utf-8?B?%1?=").arg(QString::fromLatin1(name.toUtf8().toBase64()));
        addHeaderLine(QString("Content-Disposition: attachment; filename*=utf-8''%1; size=%2")
                      .arg(QString::fromLatin1(QUrl::toPercentEncoding(name)))
                      .arg(content.size()));
    }
}

MimeByteArrayAttachment::~MimeByteArrayAttachment() {}

