/*
   Copyright (C) 2019 Arto Hyvättinen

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
#include "ryhmalaskudialogi.h"
#include "../ryhmalasku/ryhmalaskutab.h"

#include "ui_laskudialogi.h"

#include "model/tosite.h"
#include "model/tositerivit.h"
#include "db/kirjanpito.h"
#include "laskutus/tuotemodel.h"
#include "laskutus/tuote.h"
#include "rivivientigeneroija.h"

#include <QMessageBox>
#include <QTimer>

RyhmaLaskuDialogi::RyhmaLaskuDialogi(Tosite *tosite, QWidget *parent) :
    RivillinenLaskuDialogi(tosite, parent),
    ryhmalaskuTab_(new RyhmalaskuTab),
    tallennusTosite_(new Tosite(this))
{
    setWindowTitle(tr("Ryhmälasku"));

    int toistoIndex = ui->tabWidget->indexOf( ui->tabWidget->findChild<QWidget*>("toisto") );
    ui->tabWidget->removeTab(toistoIndex);

    ui->tabWidget->addTab( ryhmalaskuTab_, QIcon(":/pic/asiakkaat.png"), tr("Laskutettavat"));

    ui->asiakasLabel->hide();
    ui->asiakas->hide();
    ui->osoiteLabel->hide();
    ui->osoiteEdit->hide();
    ui->emailLabel->hide();
    ui->email->hide();
    ui->asviiteLabel->hide();
    ui->asViiteEdit->hide();
    ui->kieliCombo->hide();
    ui->valmisNappi->hide();
    ui->laskutusCombo->hide();

    ui->luonnosNappi->hide();

}

void RyhmaLaskuDialogi::tallenna(int /* tilaan */)
{
    if( !tarkasta()) return;

    jono_ = ryhmalaskuTab_->model()->laskutettavat();
    if( jono_.isEmpty()) {
        QMessageBox::information(this, tr("Ryhmälasku"),
                                 tr("Lisää ensin laskun saajat Laskutettavat-välilehdelle."));
    } else {
        ui->tallennaNappi->setEnabled(false);
        tositteelle();
        connect( tallennusTosite_, &Tosite::laskuTallennettu, this, &RyhmaLaskuDialogi::tallennaSeuraava);
        tallennaSeuraava();
    }
}

void RyhmaLaskuDialogi::tallennaSeuraava()
{
    if( jono_.isEmpty()) {
        // Kaikki tallennettu
        emit kp()->onni(tr("Laskut tallennettu Lähtevät-kansioon"));
        emit kp()->kirjanpitoaMuokattu();
        QTimer::singleShot(1500, this, [] { emit kp()->kirjanpitoaMuokattu();});
        QDialog::accept();
        return;
    }
    LaskutettavatModel::Laskutettava nykyinen = jono_.takeLast();

    tallennusTosite_->lataa(tosite()->tallennettava());

    // Dialogin tekstit ovat dialogin kielellä; käännetään asiakkaan kielelle
    const QString lahdekieli = tallennusTosite_->lasku().kieli().toLower();
    const QString kohdekieli = nykyinen.kieli().toLower();

    tallennusTosite_->lasku().setLahetystapa(nykyinen.lahetystapa());
    tallennusTosite_->lasku().setKieli( nykyinen.kieli() );
    if( !kohdekieli.isEmpty() && lahdekieli != kohdekieli)
        kaannaKielelle(lahdekieli, kohdekieli);
    tallennusTosite_->asetaKumppani( nykyinen.map() );
    tallennusTosite_->lasku().setEmail( nykyinen.email() );
    tallennusTosite_->lasku().setOsoite( nykyinen.osoite() );

    RiviVientiGeneroija rivigeneroija(kp());
    rivigeneroija.generoiViennit(tallennusTosite_);

    tallennusTosite_->tallennaLasku(Tosite::VALMISLASKU);
}

void RyhmaLaskuDialogi::kaannaKielelle(const QString &lahdekieli, const QString &kohdekieli)
{
    Lasku& lasku = tallennusTosite_->lasku();

    // Saate ja lisätiedot käännetään, jos ne ovat muokkaamattomat oletustekstit.
    // Puuttuva käännös ei tyhjennä tekstiä.
    const QStringList kaannetyt = KantaLaskuDialogi::oletustekstitKielella(
                { lasku.saateOtsikko(), lasku.saate(), lasku.lisatiedot() }, kohdekieli);
    if( !kaannetyt.isEmpty()) {
        if( !kaannetyt.at(0).isEmpty()) lasku.setSaateOtsikko( kaannetyt.at(0) );
        if( !kaannetyt.at(1).isEmpty()) lasku.setSaate( kaannetyt.at(1) );
        if( !kaannetyt.at(2).isEmpty()) lasku.setLisatiedot( kaannetyt.at(2) );
    }

    // Tuoterivien nimikkeet käännetään, jos nimikettä ei ole muutettu
    // tuotteen dialogin kieliseen nimikkeeseen verrattuna
    TositeRivit* rivit = tallennusTosite_->rivit();
    for(int i = 0; i < rivit->rowCount(); i++) {
        TositeRivi rivi = rivit->rivi(i);
        if( !rivi.tuote())
            continue;
        const Tuote tuote = kp()->tuotteet()->tuote( rivi.tuote() );
        if( rivi.nimike() != tuote.nimike(lahdekieli))
            continue;
        const QString uusiNimike = tuote.nimike(kohdekieli);
        if( !uusiNimike.isEmpty() && uusiNimike != rivi.nimike()) {
            rivi.setNimike(uusiNimike);
            rivit->asetaRivi(i, rivi);
        }
    }
}

