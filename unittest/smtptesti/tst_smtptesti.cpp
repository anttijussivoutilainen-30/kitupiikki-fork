/*
   Copyright (C) 2026 voutilainenaj

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program. If not, see <http://www.gnu.org/licenses/>.
*/
#include <QtTest>
#include <QBuffer>

#include "smtpclient/SmtpMime"
#include "smtpclient/quotedprintable.h"

/**
 * @brief Laskujen sähköpostiviestin MIME-rakenteen testit
 *
 * Viesti kootaan samoin kuin SahkopostiToimittaja::lahetaSmtp()
 */
class SmtpTesti : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void vainCrlfRivinvaihtoja();
    void tekstinRivinvaihdotSailyvat();
    void multipartMixed();
    void liitteellaNimiJaKoko();
    void liitteenSisaltoSailyy();
    void eiAsciiTiedostonimi();
    void dateJaMessageId();
    void pisteetTuplataan();

private:
    QByteArray viesti_;
    QByteArray pdf_;
    QString teksti_;
};

void SmtpTesti::initTestCase()
{
    teksti_ = "Hei,\n\nOhessa lasku 123.\nEräpäivä 14.12.2026.\n.piste rivin alussa\n"
              "Pitkä rivi " + QString(100, 'x') + " loppuu tähän \n"
              "Ystävällisin terveisin\nHikari ry";
    pdf_ = QByteArray("%PDF-1.4\n") + QByteArray(5000, 'x');

    MimeMessage message;
    message.setHeaderEncoding(MimePart::QuotedPrintable);
    message.setSender(EmailAddress("laskutus@example.fi", "Hikari ry"));
    message.addRecipient(EmailAddress("asiakas@example.com", "Asiakas Oy"));
    message.setSubject("Lasku 123 Hikari ry");

    MimeText text(teksti_);
    message.addPart(&text);

    MimeByteArrayAttachment attachment("lasku123.pdf", pdf_);
    attachment.setContentType("application/pdf");
    message.addPart(&attachment);

    MimeByteArrayAttachment lisa("kuitti_ä.pdf", QByteArray("liite"));
    lisa.setContentType("application/pdf");
    message.addPart(&lisa);

    QBuffer puskuri;
    puskuri.open(QIODevice::WriteOnly);
    message.writeToDevice(puskuri);
    viesti_ = puskuri.data();
}

void SmtpTesti::vainCrlfRivinvaihtoja()
{
    // Jokaisen LF:n edellä pitää olla CR
    QCOMPARE( viesti_.count('\n'), viesti_.count("\r\n") );
    // Mikään rivi ei saa ylittää 998 merkkiä (RFC 5322)
    for(const QByteArray& rivi : viesti_.split('\n'))
        QVERIFY( rivi.length() <= 998 );
}

void SmtpTesti::tekstinRivinvaihdotSailyvat()
{
    QVERIFY( viesti_.contains("Content-Type: text/plain; charset=utf-8\r\n"
                              "Content-Transfer-Encoding: quoted-printable\r\n") );

    // Puretaan tekstiosa ja verrataan alkuperäiseen
    const int alku = viesti_.indexOf("quoted-printable\r\n\r\n") + 20;
    const int loppu = viesti_.indexOf("\r\n--", alku);
    QByteArray osa = viesti_.mid(alku, loppu - alku);
    osa.replace("=\r\n", "");      // pehmeät rivinvaihdot pois
    const QString purettu = QString::fromUtf8( QuotedPrintable::decode(QString::fromLatin1(osa)) );

    QString odotettu = teksti_;
    odotettu.replace("\n", "\r\n");
    QCOMPARE( purettu, odotettu );
}

void SmtpTesti::multipartMixed()
{
    QVERIFY( viesti_.contains("Content-Type: multipart/mixed;") );
    QVERIFY( !viesti_.contains("multipart/related") );
}

void SmtpTesti::liitteellaNimiJaKoko()
{
    QVERIFY( viesti_.contains("Content-Type: application/pdf; name=\"lasku123.pdf\"\r\n") );
    QVERIFY( viesti_.contains(QString("Content-Disposition: attachment; filename=\"lasku123.pdf\"; size=%1\r\n")
                              .arg(pdf_.size()).toLatin1()) );
}

void SmtpTesti::liitteenSisaltoSailyy()
{
    const QByteArray otsikko = QString("filename=\"lasku123.pdf\"; size=%1\r\n\r\n").arg(pdf_.size()).toLatin1();
    const int alku = viesti_.indexOf(otsikko) + otsikko.length();
    const int loppu = viesti_.indexOf("\r\n--", alku);
    QByteArray base64 = viesti_.mid(alku, loppu - alku);
    base64.replace("\r\n", "");
    QCOMPARE( QByteArray::fromBase64(base64), pdf_ );
}

void SmtpTesti::eiAsciiTiedostonimi()
{
    QVERIFY( viesti_.contains("name=\"=?utf-8?B?" + QByteArray("kuitti_ä.pdf").toBase64() + "?=\"") );
    QVERIFY( viesti_.contains("Content-Disposition: attachment; filename*=utf-8''kuitti_%C3%A4.pdf; size=5\r\n") );
}

void SmtpTesti::dateJaMessageId()
{
    QRegularExpression date("\r\nDate: \\w{3}, \\d{1,2} \\w{3} \\d{4} \\d{2}:\\d{2}:\\d{2} [+-]\\d{4}\r\n");
    QVERIFY2( date.match(QString::fromLatin1(viesti_)).hasMatch(), "Date-otsake puuttuu tai on väärässä muodossa" );
    QRegularExpression id("\r\nMessage-ID: <[0-9a-f-]{36}@example\\.fi>\r\n");
    QVERIFY2( id.match(QString::fromLatin1(viesti_)).hasMatch(), "Message-ID puuttuu tai on väärässä muodossa" );
}

void SmtpTesti::pisteetTuplataan()
{
    QCOMPARE( SmtpClient::dotStuff("a\r\n.b\r\n.\r\nc"), QByteArray("a\r\n..b\r\n..\r\nc") );
    QCOMPARE( SmtpClient::dotStuff(".alku"), QByteArray("..alku") );
    QCOMPARE( SmtpClient::dotStuff("ei pisteitä"), QByteArray("ei pisteitä") );
    // Viestin tekstiosan pisteellä alkava rivi tuplautuu lähetettäessä
    QVERIFY( SmtpClient::dotStuff(viesti_).contains("\r\n..piste rivin alussa") );
}

QTEST_APPLESS_MAIN(SmtpTesti)

#include "tst_smtptesti.moc"
