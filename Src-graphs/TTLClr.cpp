
#include "TTLClr.h"
#include "DAQ.h"
#include "SignalBlocker.h"
#include "Subset.h"

#include <QSettings>
#include <QComboBox>
#include <QGroupBox>
#include <QLabel>
#include <QSpinBox>


/* ---------------------------------------------------------------- */
/* TTLClrVal1 ----------------------------------------------------- */
/* ---------------------------------------------------------------- */

bool TTLClrVal1::validIm(
    QString             &err,
    const QString       &clr,
    const DAQ::Params   &p )
{
    int np = p.stream_nIM();

    if( !np ) {
        err = QString("%1 channel: Imec not enabled.").arg( clr );
        return false;
    }

    int ip = p.stream2ip( stream );

    if( ip >= np ) {

        err =
        QString(
        "Invalid %1 imec stream [%2]; must be in range [0..%3].")
        .arg( clr )
        .arg( stream )
        .arg( np - 1 );
        return false;
    }

    if( isAnalog ) {

        // Tests for analog channel and threshold

        const CimCfg::PrbEach   &E = p.im.prbj[ip];

        int nLegal = E.imCumTypCnt[CimCfg::imSumNeural],
            maxInt = E.roTbl->maxInt();

        if( chan < 0 || chan >= nLegal ) {

            err =
            QString(
            "Invalid %1 imec analog channel [%2]; must be in range [0..%3].")
            .arg( clr )
            .arg( chan )
            .arg( nLegal - 1 );
            return false;
        }

        double  Tmin = E.intToV( -maxInt, chan ),
                Tmax = E.intToV(  maxInt - 1, chan );

        if( T < Tmin || T > Tmax ) {

            err =
            QString(
            "%1 imec analog threshold [%2] must be in range (%3..%4) V.")
            .arg( clr )
            .arg( T )
            .arg( Tmin ).arg( Tmax );
            return false;
        }
    }
    else {

        // Tests for digital bit

        if( bit != 0 && bit != 6 ) {

            err =
            "Only imec bits {0=imec_event, 6=sync} are available.";
            return false;
        }
    }

    return true;
}


bool TTLClrVal1::validOb(
    QString             &err,
    const QString       &clr,
    const DAQ::Params   &p )
{
    int np = p.stream_nOB();

    if( !np ) {
        err = QString("%1 channel: obx not enabled.").arg( clr );
        return false;
    }

    int ip = p.stream2ip( stream );

    if( ip >= np ) {

        err =
        QString(
        "Invalid %1 obx stream [%2]; must be in range [0..%3].")
        .arg( clr )
        .arg( stream )
        .arg( np - 1 );
        return false;
    }

    const CimCfg::ObxEach   &E = p.im.get_iStrOneBox( ip );

    if( isAnalog ) {

        // Tests for analog channel and threshold

        int nLegal = E.obCumTypCnt[CimCfg::obSumAnalog];

        if( chan < 0 || chan >= nLegal ) {

            err =
            QString(
            "Invalid %1 obx analog channel [%2]; must be in range [0..%3].")
            .arg( clr )
            .arg( chan )
            .arg( nLegal - 1 );
            return false;
        }

        double  Tmin = E.int16ToV( -32768 ),
                Tmax = E.int16ToV(  32767 );

        if( T < Tmin || T > Tmax ) {

            err =
            QString(
            "%1 obx analog threshold [%2] must be in selected range (%3..%4) V.")
            .arg( clr )
            .arg( T )
            .arg( Tmin ).arg( Tmax );
            return false;
        }
    }
    else {

        // Tests for digital bit (XD + SY)

        int nL = 16 * E.isXD + 6;

        if( bit >= nL ) {

            err =
            QString(
            "Obx TTL bit [%1] must be in range [0..%2].")
            .arg( bit )
            .arg( nL - 1 );
            return false;
        }
    }

    return true;
}


bool TTLClrVal1::validNi(
    QString             &err,
    const QString       &clr,
    const DAQ::Params   &p )
{
    if( !p.stream_nNI() ) {
        err = QString("%1 channel: Nidq not enabled.").arg( clr );
        return false;
    }

    if( isAnalog ) {

        // Tests for analog channel and threshold

        int nLegal = p.ni.niCumTypCnt[CniCfg::niSumAnalog];

        if( chan < 0 || chan >= nLegal ) {

            err =
            QString(
            "Invalid %1 NI analog channel [%2]; must be in range [0..%3].")
            .arg( clr )
            .arg( chan )
            .arg( nLegal - 1 );
            return false;
        }

        double  Tmin = p.ni.int16ToV( -32768, chan ),
                Tmax = p.ni.int16ToV(  32767, chan );

        if( T < Tmin || T > Tmax ) {

            err =
            QString(
            "%1 NI analog threshold [%2] must be in selected range (%3..%4) V.")
            .arg( clr )
            .arg( T )
            .arg( Tmin ).arg( Tmax );
            return false;
        }
    }
    else {

        // Tests for digital bit

        QVector<uint>   vc1, vc2;

        if( !Subset::rngStr2Vec( vc1, p.ni.uiXDStr1 ) ) {

            err = "Primary NI device XD list has a format error.";
            return false;
        }

        if( !Subset::rngStr2Vec( vc2, p.ni.uiXDStr2() ) ) {

            err = "Secondary NI device XD list has a format error.";
            return false;
        }

        if( vc1.size() + vc2.size() == 0 ) {

            err = "No NI digital lines have been specified.";
            return false;
        }

        int xdbits1 = 8 * p.ni.xdBytes1;

        if( bit < xdbits1 && !vc1.contains( (uint)bit ) ) {

            err =
            QString(
            "NI TTL bit [%1] not in primary NI device"
            " XD chan list [%2].")
            .arg( bit )
            .arg( p.ni.uiXDStr1 );
            return false;
        }

        if( bit >= xdbits1 && !vc2.contains( (uint)(bit - xdbits1) ) ) {

            err =
            QString(
            "NI TTL bit [%1] (secondary bit %2)"
            " not in secondary NI device XD chan list [%3].")
            .arg( bit )
            .arg( bit - xdbits1 )
            .arg( p.ni.uiXDStr2() );
            return false;
        }
    }

    return true;
}


bool TTLClrVal1::valid(
    QString             &err,
    const QString       &clr,
    const DAQ::Params   &p )
{
    if( !isOn )
        return true;

    if( p.stream_isNI( stream ) )
        return validNi( err, clr, p );

    if( p.stream_isOB( stream ) )
        return validOb( err, clr, p );

    return validIm( err, clr, p );
}


void TTLClrVal1::loadSettings( QSettings &S, const QString &grp, const DAQ::Params &p )
{
    S.beginGroup( grp );
    T           = S.value( "thresh", 1.1 ).toDouble();
    stream      = S.value( "stream", p.jsip2stream( jsNI, 0 ) ).toString();
    chan        = S.value( "chan", 4 ).toInt();
    bit         = S.value( "bit", 0 ).toInt();
    isAnalog    = S.value( "isAnalog", true ).toBool();
    isOn        = S.value( "isOn", false ).toBool();
    S.endGroup();
}


void TTLClrVal1::saveSettings( QSettings &S, const QString &grp ) const
{
    S.beginGroup( grp );
    S.setValue( "thresh", T );
    S.setValue( "stream", stream );
    S.setValue( "chan", chan );
    S.setValue( "bit", bit );
    S.setValue( "isAnalog", isAnalog );
    S.setValue( "isOn", isOn );
    S.endGroup();
}

/* ---------------------------------------------------------------- */
/* TTLClrValN ----------------------------------------------------- */
/* ---------------------------------------------------------------- */

void TTLClrValN::loadSettings( QSettings &S, const QString &grpkey, const DAQ::Params &p )
{
    for( int i = 0, n = int(clr.size()); i < n; ++i )
        clr[i].loadSettings( S, QString(grpkey).arg( i ), p );

    S.beginGroup( QString(grpkey).arg( "All" ) );
    minSecs = S.value( "minSecs", 0.001 ).toDouble();
    inarow  = S.value( "inarow", 5 ).toInt();
    S.endGroup();
}


void TTLClrValN::saveSettings( QSettings &S, const QString &grpkey ) const
{
    for( int i = 0, n = int(clr.size()); i < n; ++i )
        clr[i].saveSettings( S, QString(grpkey).arg( i ) );

    S.beginGroup( QString(grpkey).arg( "All" ) );
    S.setValue( "minSecs", minSecs );
    S.setValue( "inarow", inarow );
    S.endGroup();
}

/* ---------------------------------------------------------------- */
/* TTLClrUI1 ------------------------------------------------------ */
/* ---------------------------------------------------------------- */

void TTLClrUI1::analogCBChanged( TTLClrVal1 &C, bool anlgCBChanged )
{
    if( anlgCBChanged ) {

        C.isAnalog = analogCB->currentIndex();

        if( C.isAnalog ) {
            C.bit = chanSB->value();
            chanSB->setValue( C.chan );
        }
        else {
            C.chan = chanSB->value();
            chanSB->setValue( C.bit );
        }
    }

    bool    enabled = GB->isChecked() && C.isAnalog;

    TLbl->setEnabled( enabled );
    TSB->setEnabled( enabled );
}

/* ---------------------------------------------------------------- */
/* TTLClrUIN ------------------------------------------------------ */
/* ---------------------------------------------------------------- */

void TTLClrUIN::toDlg( TTLClrValN &from, const DAQ::Params &p )
{
    for( int i = 0, n = int(ui1.size()); i < n; ++i ) {

        TTLClrVal1    &C = from.clr[i];

        p.streamCB_selItem( ui1[i].streamCB, C.stream, false );
        ui1[i].TSB->setValue( C.T );

        {
            SignalBlocker   b0(ui1[i].analogCB),
                            b1(ui1[i].GB);

            ui1[i].analogCB->setCurrentIndex( C.isAnalog );
            ui1[i].chanSB->setValue( C.isAnalog ? C.chan : C.bit );
            ui1[i].GB->setChecked( C.isOn );
        }

        ui1[i].analogCBChanged( C, false );
    }

    minSecsSB->setValue( from.minSecs );
    inarowSB->setValue( from.inarow );
}


void TTLClrUIN::fromDlg( TTLClrValN &to )
{
    for( int i = 0, n = int(ui1.size()); i < n; ++i ) {

        TTLClrVal1  &C = to.clr[i];

        C.isOn      = ui1[i].GB->isChecked();
        C.stream    = ui1[i].streamCB->currentText();
        C.isAnalog  = ui1[i].analogCB->currentIndex();
        C.T         = ui1[i].TSB->value();

        if( C.isAnalog )
            C.chan  = ui1[i].chanSB->value();
        else
            C.bit   = ui1[i].chanSB->value();
    }

    to.minSecs  = minSecsSB->value();
    to.inarow   = inarowSB->value();
}


