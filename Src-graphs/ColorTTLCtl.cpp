
#include "ui_ColorTTLDialog.h"

#include "Util.h"
#include "DAQ.h"
#include "ColorTTLCtl.h"
#include "MGraph.h"

#include <QMessageBox>
#include <QSettings>


/* ---------------------------------------------------------------- */
/* ColorTTLCtl ---------------------------------------------------- */
/* ---------------------------------------------------------------- */

ColorTTLCtl::ColorTTLCtl( QObject *parent, const DAQ::Params &p )
    :   QObject(parent), p(p)
{
    resetState();
    loadSettings();

    dlg = new QDialog();

    cttlUI = new Ui::ColorTTLDialog;
    cttlUI->setupUi( dlg );

    UIN.ui1[0].GB   = cttlUI->C0GB;
    UIN.ui1[1].GB   = cttlUI->C1GB;
    UIN.ui1[2].GB   = cttlUI->C2GB;
    UIN.ui1[3].GB   = cttlUI->C3GB;

    UIN.ui1[0].streamCB = cttlUI->stream0CB;
    UIN.ui1[1].streamCB = cttlUI->stream1CB;
    UIN.ui1[2].streamCB = cttlUI->stream2CB;
    UIN.ui1[3].streamCB = cttlUI->stream3CB;

    UIN.ui1[0].analogCB = cttlUI->analog0CB;
    UIN.ui1[1].analogCB = cttlUI->analog1CB;
    UIN.ui1[2].analogCB = cttlUI->analog2CB;
    UIN.ui1[3].analogCB = cttlUI->analog3CB;

    UIN.ui1[0].chanSB   = cttlUI->chan0SB;
    UIN.ui1[1].chanSB   = cttlUI->chan1SB;
    UIN.ui1[2].chanSB   = cttlUI->chan2SB;
    UIN.ui1[3].chanSB   = cttlUI->chan3SB;

    UIN.ui1[0].TLbl = cttlUI->thresh0Lbl;
    UIN.ui1[1].TLbl = cttlUI->thresh1Lbl;
    UIN.ui1[2].TLbl = cttlUI->thresh2Lbl;
    UIN.ui1[3].TLbl = cttlUI->thresh3Lbl;

    UIN.ui1[0].TSB  = cttlUI->T0SB;
    UIN.ui1[1].TSB  = cttlUI->T1SB;
    UIN.ui1[2].TSB  = cttlUI->T2SB;
    UIN.ui1[3].TSB  = cttlUI->T3SB;

    for( int i = 0; i < 4; ++i )
        p.streamCB_fillRuntime( UIN.ui1[i].streamCB );

    UIN.minSecsSB = cttlUI->widthSB;
    UIN.inarowSB  = cttlUI->inarowSB;

    ConnectUI( cttlUI->C0GB, SIGNAL(clicked(bool)), this, SLOT(C0GBClicked()) );
    ConnectUI( cttlUI->C1GB, SIGNAL(clicked(bool)), this, SLOT(C1GBClicked()) );
    ConnectUI( cttlUI->C2GB, SIGNAL(clicked(bool)), this, SLOT(C2GBClicked()) );
    ConnectUI( cttlUI->C3GB, SIGNAL(clicked(bool)), this, SLOT(C3GBClicked()) );

    ConnectUI( cttlUI->analog0CB, SIGNAL(currentIndexChanged(int)), this, SLOT(ana0CBChanged()) );
    ConnectUI( cttlUI->analog1CB, SIGNAL(currentIndexChanged(int)), this, SLOT(ana1CBChanged()) );
    ConnectUI( cttlUI->analog2CB, SIGNAL(currentIndexChanged(int)), this, SLOT(ana2CBChanged()) );
    ConnectUI( cttlUI->analog3CB, SIGNAL(currentIndexChanged(int)), this, SLOT(ana3CBChanged()) );

    ConnectUI( cttlUI->helpBut, SIGNAL(clicked()), this, SLOT(helpBut()) );
    ConnectUI( cttlUI->buttonBox, SIGNAL(accepted()), this, SLOT(okBut()) );
}


ColorTTLCtl::~ColorTTLCtl()
{
    if( cttlUI ) {
        delete cttlUI;
        cttlUI = 0;
    }

    if( dlg ) {
        delete dlg;
        dlg = 0;
    }
}


void ColorTTLCtl::setClients(
    int         jsa,
    int         ipa,
    const AIQ   *Qa,
    MGraphX     *Xa,
    int         jsb,
    int         ipb,
    const AIQ   *Qb,
    MGraphX     *Xb )
{
    QMutexLocker    ml( &setMtx );
    resetState();
    A.init( Xa, Qa, jsa, ipa, p );
    B.init( Xb, Qb, jsb, ipb, p );
}


bool ColorTTLCtl::valid( QString &err )
{
    err.clear();

    TTLClrValN   &S      = uiSet;
    QString     clr[4]  = {"Green", "Magenta", "Cyan", "Orange"};

    for( int i = 0; i < 4; ++i ) {

        QString E;

        if( !S.clr[i].valid( E, clr[i], p ) ) {

            if( err.isEmpty() )
                err = E;
            else {
                err.append( "\n" );
                err.append( E );
            }
        }
    }

    return err.isEmpty();
}


void ColorTTLCtl::showDialog()
{
    UIN.toDlg( uiSet, p );
    dlg->adjustSize();
    dlg->exec();
    dlg->close();
}


void ColorTTLCtl::scanBlock(
    const MGraphX   *X,
    const vec_i16   &data,
    quint64         headCt,
    int             nC,
    int             js,
    int             ip )
{
    std::vector<int>    vClr;
    QMutexLocker        ml( &setMtx );

    if( eventsScanningThisStream( X, vClr, js, ip ) )
        processEvents( data, headCt, nC, vClr, js, ip );
}


void ColorTTLCtl::C0GBClicked()
{
    UIN.ui1[0].analogCBChanged( uiSet.clr[0], false );
}


void ColorTTLCtl::C1GBClicked()
{
    UIN.ui1[1].analogCBChanged( uiSet.clr[1], false );
}


void ColorTTLCtl::C2GBClicked()
{
    UIN.ui1[2].analogCBChanged( uiSet.clr[2], false );
}


void ColorTTLCtl::C3GBClicked()
{
    UIN.ui1[3].analogCBChanged( uiSet.clr[3], false );
}


void ColorTTLCtl::ana0CBChanged()
{
    UIN.ui1[0].analogCBChanged( uiSet.clr[0], true );
}


void ColorTTLCtl::ana1CBChanged()
{
    UIN.ui1[1].analogCBChanged( uiSet.clr[1], true );
}


void ColorTTLCtl::ana2CBChanged()
{
    UIN.ui1[2].analogCBChanged( uiSet.clr[2], true );
}


void ColorTTLCtl::ana3CBChanged()
{
    UIN.ui1[3].analogCBChanged( uiSet.clr[3], true );
}


void ColorTTLCtl::helpBut()
{
    showHelp( "ColorTTL_Help" );
}


void ColorTTLCtl::okBut()
{
    UIN.fromDlg( uiSet );

// Validate

    QString err;

    if( valid( err ) ) {

        // Enact new settings
        {
            QMutexLocker    ml( &setMtx );
            wkSet = uiSet;
            resetState();
            saveSettings();
        }

        dlg->accept();
    }
    else if( !err.isEmpty() )
        QMessageBox::critical( dlg, "TTL Parameter Error", err );
}


// Called only from ctor.
//
void ColorTTLCtl::loadSettings()
{
    STDSETTINGS( settings, "colorttl" );
    uiSet.loadSettings( settings, "TTL_%1", p );
}


void ColorTTLCtl::saveSettings() const
{
    STDSETTINGS( settings, "colorttl" );
    uiSet.saveSettings( settings, "TTL_%1" );
}


void ColorTTLCtl::resetState()
{
    memset( state, 0, 4*sizeof(int) );
}


int ColorTTLCtl::eventsScanningThisStream(
        const MGraphX       *X,
        std::vector<int>    &clr,
        int                 js,
        int                 ip ) const
{
// Scan only A if two views of same stream

    if( A.Q == B.Q && X == B.X )
        return 0;

    QString stream = p.jsip2stream( js, ip );

    for( int i = 0; i < 4; ++i ) {
        if( wkSet.clr[i].isOn && wkSet.clr[i].stream == stream )
            clr.push_back( i );
    }

    return (int)clr.size();
}


// Return true if analog.
//
bool ColorTTLCtl::getChan(
    int     &chan,
    int     &bit,
    int     &thresh,
    int     clr,
    int     js,
    int     ip ) const
{
    const TTLClrVal1    &C = wkSet.clr[clr];

    if( C.isAnalog ) {

        chan    = C.chan;
        bit     = 0;

        switch( js ) {
            case jsNI: thresh = p.ni.vToInt16( C.T, chan ); break;
            case jsOB: thresh = p.im.get_iStrOneBox( ip ).vToInt16( C.T ); break;
            case jsIM: thresh = p.im.prbj[ip].vToInt( C.T, chan ); break;
        }
    }
    else {

        switch( js ) {
            case jsNI: chan = p.ni.niCumTypCnt[CniCfg::niSumAnalog] + C.bit/16; break;
            case jsOB: chan = p.im.get_iStrOneBox( ip ).obCumTypCnt[CimCfg::obSumAnalog]; break;
            case jsIM: chan = p.im.prbj[ip].imCumTypCnt[CimCfg::imSumNeural]; break;
        }

        bit     = C.bit % 16;
        thresh  = 0;
    }

    return C.isAnalog;
}


bool ColorTTLCtl::findRisingEdge(
    int         &outCt,
    const short *data,
    int         ntpts,
    int         offset,
    int         nchans,
    int         chan,
    qint16      T ) const
{
    const short *d      = &data[chan + offset*nchans],
                *dlim   = &data[chan +  ntpts*nchans];
    int         nok     = 0;

// -------------------
// Must start on a low
// -------------------

    if( *d >= T ) {

        while( (d += nchans) < dlim ) {

            if( *d < T )
                goto seek_edge;
        }

        return false;
    }

// -------------------
// Seek edge candidate
// -------------------

seek_edge:
    while( (d += nchans) < dlim ) {

        if( *d >= T ) {

            // Mark edge start
            outCt   = (d - &data[chan]) / nchans;
            nok     = 1;

            if( wkSet.inarow == 1 )
                return true;

            // Check extended run length
            while( (d += nchans) < dlim ) {

                if( *d >= T ) {

                    if( ++nok >= wkSet.inarow )
                        return true;
                }
                else
                    break;
            }
        }
    }

// ----
// Fail
// ----

    return false;
}


bool ColorTTLCtl::findBitRisingEdge(
    int         &outCt,
    const short *data,
    int         ntpts,
    int         offset,
    int         nchans,
    int         chan,
    int         bit ) const
{
    const short *d      = &data[chan + offset*nchans],
                *dlim   = &data[chan +  ntpts*nchans];
    int         nok     = 0;

// -------------------
// Must start on a low
// -------------------

    if( (*d >> bit) & 1 ) {

        while( (d += nchans) < dlim ) {

            if( !((*d >> bit) & 1))
                goto seek_edge;
        }

        return false;
    }

// -------------------
// Seek edge candidate
// -------------------

seek_edge:
    while( (d += nchans) < dlim ) {

        if( (*d >> bit) & 1 ) {

            // Mark edge start
            outCt   = (d - &data[chan]) / nchans;
            nok     = 1;

            if( wkSet.inarow == 1 )
                return true;

            // Check extended run length
            while( (d += nchans) < dlim ) {

                if( (*d >> bit) & 1 ) {

                    if( ++nok >= wkSet.inarow )
                        return true;
                }
                else
                    break;
            }
        }
    }

// ----
// Fail
// ----

    return false;
}


bool ColorTTLCtl::findFallingEdge(
    int         &outCt,
    const short *data,
    int         ntpts,
    int         offset,
    int         nchans,
    int         chan,
    qint16      T ) const
{
    const short *d      = &data[chan + offset*nchans],
                *dlim   = &data[chan +  ntpts*nchans];
    int         nok     = 0;

// -------------------
// Seek edge candidate
// -------------------

    while( (d += nchans) < dlim ) {

        if( *d < T ) {

            // Mark edge start
            outCt   = (d - &data[chan]) / nchans;
            nok     = 1;

            if( wkSet.inarow == 1 )
                return true;

            // Check extended run length
            while( (d += nchans) < dlim ) {

                if( *d < T ) {

                    if( ++nok >= wkSet.inarow )
                        return true;
                }
                else
                    break;
            }
        }
    }

// ----
// Fail
// ----

    return false;
}


bool ColorTTLCtl::findBitFallingEdge(
    int         &outCt,
    const short *data,
    int         ntpts,
    int         offset,
    int         nchans,
    int         chan,
    int         bit ) const
{
    const short *d      = &data[chan + offset*nchans],
                *dlim   = &data[chan +  ntpts*nchans];
    int         nok     = 0;

// -------------------
// Seek edge candidate
// -------------------

    while( (d += nchans) < dlim ) {

        if( !((*d >> bit) & 1) ) {

            // Mark edge start
            outCt   = (d - &data[chan]) / nchans;
            nok     = 1;

            if( wkSet.inarow == 1 )
                return true;

            // Check extended run length
            while( (d += nchans) < dlim ) {

                if( !((*d >> bit) & 1) ) {

                    if( ++nok >= wkSet.inarow )
                        return true;
                }
                else
                    break;
            }
        }
    }

// ----
// Fail
// ----

    return false;
}


#define DST_TREL( ct )  (syncDstTAbs( ct, src, dst, p ) - dst->Q->tZero())


// On each call whole data block is scanned.
// The state[] variables bridge action across blocks.
//
void ColorTTLCtl::processEvents(
    const vec_i16       &data,
    quint64             headCt,
    int                 nC,
    std::vector<int>    &vClr,
    int                 js,
    int                 ip )
{
    const int ntpts = int(data.size()) / nC;

    Stream  *src,
            *dst = 0;

    if( js == A.js && ip == A.ip ) {
        src = &A;
        if( B.Q )
            dst = &B;
    }
    else {
        src = &B;
        if( A.Q )
            dst = &A;
    }

    for( int i = 0, ni = (int)vClr.size(); i < ni; ++i ) {

        int     clr     = vClr[i],
                nextCt  = 0,
                chan, bit, thresh;
        bool    isAnalog,
                found;

        isAnalog = getChan( chan, bit, thresh, clr, js, ip );

        while( nextCt < ntpts ) {

            if( !state[clr] ) {

                // Low, seeking high

                if( isAnalog ) {
                    found = findRisingEdge(
                                nextCt, &data[0], ntpts,
                                nextCt, nC, chan, thresh );
                }
                else {
                    found = findBitRisingEdge(
                                nextCt, &data[0], ntpts,
                                nextCt, nC, chan, bit );
                }

                if( found ) {

                    quint64 ct      = headCt + nextCt;
                    double  start   = ct / src->Q->sRate();

                    state[clr]  = 1;
                    nextCt     += wkSet.inarow;

                    {
                        QMutexLocker    ml( &src->X->spanMtx );
                        src->X->evQ[clr].push_back(
                            EvtSpan( start, start + wkSet.minSecs ) );
                    }

                    if( dst ) {
                        start = DST_TREL( ct );
                        QMutexLocker    ml( &dst->X->spanMtx );
                        dst->X->evQ[clr].push_back(
                            EvtSpan( start, start + wkSet.minSecs ) );
                    }
                }
                else
                    goto next_clr;
            }

            // high, seeking low

            if( isAnalog ) {
                found = findFallingEdge(
                            nextCt, &data[0], ntpts,
                            nextCt, nC, chan, thresh );
            }
            else {
                found = findBitFallingEdge(
                            nextCt, &data[0], ntpts,
                            nextCt, nC, chan, bit );
            }

            // always update painting

            quint64 ct  = headCt + (found ? nextCt : ntpts-1);
            double  end = ct / src->Q->sRate();

            {
                QMutexLocker    ml( &src->X->spanMtx );
                src->X->evQExtendLast( end, wkSet.minSecs, clr );
            }

            if( dst ) {
                end = DST_TREL( ct );
                QMutexLocker    ml( &dst->X->spanMtx );
                dst->X->evQExtendLast( end, wkSet.minSecs, clr );
            }

            if( found ) {
                nextCt     += wkSet.inarow;
                state[clr]  = 0;
            }
            else
                goto next_clr;
        }
next_clr:;
    }
}


