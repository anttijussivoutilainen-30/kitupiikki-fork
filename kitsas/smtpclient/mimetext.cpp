/*
  Copyright (c) 2011-2012 - Tőkés Attila

  This file is part of SmtpClient for Qt.

  This library is free software; you can redistribute it and/or
  modify it under the terms of the GNU Lesser General Public
  License as published by the Free Software Foundation; either
  version 2.1 of the License, or (at your option) any later version.

  This library is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
  Lesser General Public License for more details.

  See the LICENSE file for more details.
*/

#include "mimetext.h"
#include "mimeqpencoder.h"
#include "mimeqpformatter.h"

#include <QStringList>

// #include <QStringEncoder> // Qt 6

/* [1] Constructors and Destructors */

MimeText::MimeText(const QString &txt)
{
    this->text = txt;
    this->cType = "text/plain";
    this->cCharset = "utf-8";
    // Quoted-printable pitää rivit lyhyinä eikä lähetä 8-bittisiä merkkejä
    // sellaisenaan, joten palvelimet eivät muokkaa tekstiä matkalla
    this->cEncoding = QuotedPrintable;
}

MimeText::~MimeText() { }

/* [1] --- */


/* [2] Getters and Setters */

void MimeText::setText(const QString & text)
{
    this->text = text;
}

const QString & MimeText::getText() const
{
    return text;
}

/* [2] --- */


/* [3] Protected Methods */

void MimeText::writeContent(QIODevice &device) const {
    // Sähköpostissa rivinvaihdon on oltava CRLF (RFC 5321). Tekstieditorista
    // tulee pelkkiä LF-merkkejä, joita moni palvelin poistaa tai yhdistää riveiksi.
    QString normalisoitu = text;
    normalisoitu.replace("\r\n", "\n");
    normalisoitu.replace('\r', '\n');

    if( cEncoding != QuotedPrintable) {
        normalisoitu.replace("\n", "\r\n");
        MimePart::writeContent( device, normalisoitu.toUtf8() );
        return;
    }

    // Quoted-printable: jokainen rivi koodataan erikseen ja rivinvaihdot
    // kirjoitetaan "kovina" CRLF-vaihtoina
    const QStringList rivit = normalisoitu.split('\n');
    for(const QString& rivi : rivit) {
        QByteArray koodattu = MimeQpEncoder().encode( rivi.toUtf8() );
        // Rivin lopun välilyönti on koodattava (RFC 2045, 6.7)
        if( koodattu.endsWith(' ')) {
            koodattu.chop(1);
            koodattu.append("=20");
        }
        MimeQPFormatter(&device).write(koodattu);
        device.write("\r\n");
    }
}

/* [3] --- */
