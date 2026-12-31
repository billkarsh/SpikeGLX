
#include "Util.h"
#include "MainApp.h"
#include "ConfigCtl.h"
#include "Run.h"
#include "DAQ.h"
#include "GraphsWindow.h"
#include "SVGrafsM.h"
#include "MNavbar.h"
#include "SVToolsM.h"
#include "SVShankCtl.h"
#include "ShankMap.h"
#include "Biquad.h"   // IWYU pragma: keep
#include "ColorTTLCtl.h"

#include <QRegularExpression>
#include <QSettings>
#include <QStatusBar>
#include <QVBoxLayout>


/* ---------------------------------------------------------------- */
/* class DCAve ---------------------------------------------------- */
/* ---------------------------------------------------------------- */

void SVGrafsM::DCAve::init( int nChannels, int c0, int cLim )
{
    nC  = nChannels;
    i0  = c0;
    nI  = cLim - c0;
    lvl.assign( nI, 0 );
    clock = 0.0;
}


void SVGrafsM::DCAve::setChecked( bool checked )
{
    sum.assign( nI, 0.0F );
    cnt = 0;

    if( !checked )
        lvl.assign( nI, 0 );
    else
        clock = 0.0;
}


// Every 5 seconds the level is updated, based
// upon averaging over the preceding 1 second.
//
void SVGrafsM::DCAve::updateLvl( const qint16 *d, int ntpts, int dwnSmp )
{
    if( nI <= 0 )
        return;

// -------------------
// Time to update lvl?
// -------------------

    double  T = getTime();

    if( !clock )
        clock = T - 4.0;

    if( T - clock >= 5.0 ) {

        clock = T;

        if( cnt ) {
            for( int i = 0; i < nI; ++i )
                lvl[i] = sum[i]/cnt;
        }

        sum.assign( nI, 0.0F );
        cnt = 0;
    }
    else if( T - clock >= 4.0 )
        updateSums( d, ntpts, dwnSmp );
}


// Apply level subtraction to range channels.
//
void SVGrafsM::DCAve::apply( qint16 *d, int ntpts, int dwnSmp )
{
    if( nI <= 0 )
        return;

    int *L      = &lvl[0];
    int dStep   = nC * dwnSmp;

    for( int it = 0; it < ntpts; it += dwnSmp, d += dStep ) {

        for( int i = 0; i < nI; ++i )
            d[i0 + i] -= L[i];
    }
}


// Apply level subtraction to second half of range channels.
//
void SVGrafsM::DCAve::applyLF( qint16 *d, int ntpts, int dwnSmp )
{
    if( nI <= 0 )
        return;

    int *L      = &lvl[0];
    int dStep   = nC * dwnSmp,
        ihf     = nI / 2;

    for( int it = 0; it < ntpts; it += dwnSmp, d += dStep ) {

        for( int i = ihf; i < nI; ++i )
            d[i0 + i] -= L[i];
    }
}


// Accumulate data into sum and cnt.
//
void SVGrafsM::DCAve::updateSums( const qint16 *d, int ntpts, int dwnSmp )
{
    if( nI <= 0 )
        return;

    float   *S      = &sum[0];
    int     dStep   = nC * dwnSmp;

    for( int it = 0; it < ntpts; it += dwnSmp, d += dStep ) {

        for( int i = 0; i < nI; ++i )
            S[i] += d[i0 + i];
    }

    cnt += (ntpts + dwnSmp - 1) / dwnSmp;
}

/* ---------------------------------------------------------------- */
/* class SVGrafsM ------------------------------------------------- */
/* ---------------------------------------------------------------- */

SVGrafsM::SVGrafsM(
    GraphsWindow        *gw,
    const DAQ::Params   &p,
    int                 js,
    int                 ip,
    int                 jpanel )
    :   gw(gw), shankCtl(0), p(p), hipass(0), lopass(0),
        timStatBar(250, this), js(js), ip(ip), jpanel(jpanel),
        lastMouseOverChan(-1), selected(-1), maximized(-1),
        externUpdateTimes(true), inConstructor(true), is_gw(true)
{
}


void SVGrafsM::init( SVToolsM *tb )
{
    this->tb = tb;

    loadSettings();

// ----------------
// Top-level layout
// ----------------

    nv      = new MNavbar( this );
    theX    = new MGraphX( isRaster() );
    theM    = new MGraph( "gw", this, theX );

    QVBoxLayout *V = new QVBoxLayout( this );
    V->setSpacing( 0 );
    V->setContentsMargins( 0, 0, 0, 0 );
    V->addWidget( nv );
    V->addWidget( theM, 1 );

// -----------
// Size arrays
// -----------

    int n = chanCount();

    ic2Y.resize( n );
    if( !isRaster() )
        ic2stat.resize( n );
    ic2iy.resize( n );
    ig2ic.resize( n );

// ----------
// Init items
// ----------

    theX->drawBaseLines = set.blChkOn;

    tb->init();
    int nN = neurChanCount();

    if( !isRaster() ) {
        Tn.init( n, 0, nN );
        tnChkClicked( set.tnChkOn );
    }

    Tx.init( n, nN, analogChanCount() );
    txChkClicked( set.txChkOn );
    binMaxChkClicked( set.binMaxOn );
    bandSelChanged( set.bandSel );
    sAveSelChanged( set.sAveSel );

    ic2iy.fill( -1 );
    mySort_ig2ic();
    initGraphs();
    magSaveRestore( false );
    myInit();

    pageChange( 0 );
    selectChan( ig2ic[0] );

    if( shankCtl )
        shankCtl->selChan( selected, myChanName( selected ) );

    nv->update();

    ConnectUI( &timStatBar, SIGNAL(draw(QString,int)), this, SLOT(statBarDraw(QString)) );

// ----
// Done
// ----

    inConstructor = false;
}


// Note: Derived class dtors called before base class.
//
SVGrafsM::~SVGrafsM()
{
// Wait here until not drawing

    if( drawMtx.tryLock( 1000 ) )
        drawMtx.unlock();

// OK to destroy

#ifdef Q_OS_LINUX
    if( shankCtl )
        delete shankCtl;
#endif

    if( fltMtx.tryLock( 1000 ) )
        fltMtx.unlock();

    if( hipass )
        delete hipass;
    if( lopass )
        delete lopass;
}

/* ---------------------------------------------------------------- */
/* Public --------------------------------------------------------- */
/* ---------------------------------------------------------------- */

void SVGrafsM::setDeleting()
{
    magSaveRestore( true );
    is_gw = false;
}


void SVGrafsM::eraseGraphs()
{
    QMutexLocker    ml( &drawMtx );
    QMutexLocker    ml2( &theX->dataMtx );

    for( int ic = 0, nC = chanCount(); ic < nC; ++ic )
        ic2Y[ic].erase();
}


bool SVGrafsM::isMagChkOn() const
{
    return (js <= jsOB ? set.magChkOn : true);
}


bool SVGrafsM::isShankVis() const
{
    return shankCtl && shankCtl->isVisible();
}


void SVGrafsM::getSelScales( double &xSpn, double &yScl ) const
{
    xSpn = theX->spanSecs();
    yScl = ic2Y[selected].yscl;
}


QColor SVGrafsM::getSelColor() const
{
    return theX->yColor[ic2Y[selected].iclr];
}

/* ---------------------------------------------------------------- */
/* Public slots --------------------------------------------------- */
/* ---------------------------------------------------------------- */

void SVGrafsM::toggleSorting()
{
    setSorting( !set.usrOrder );
}


void SVGrafsM::showShanks()
{
    if( shankCtl )
        shankCtl->showDialog();
}


void SVGrafsM::closeShanks( bool force )
{
    {
        QMutexLocker    ml( &drawMtx );
        saveSettings();
    }

    if( shankCtl && (force || shankCtl->isVisible()) )
        shankCtl->close();
}


void SVGrafsM::nchanChanged( int val, int first )
{
    {
        QMutexLocker    ml( &drawMtx );
        set.navNChan = val;
        saveSettings();
    }

    pageChange( first );
    selectChan( selected );
}


void SVGrafsM::firstChanged( int first )
{
    pageChange( first );
}


void SVGrafsM::ensureSelectionVisible()
{
    ensureVisible();
    selectChan( selected );
}


void SVGrafsM::toggleMaximized()
{
    int first;

    if( maximized >= 0 ) {   // restore multi-graph view

        first = nv->first();
        nv->setEnabled( true );
        maximized = -1;
    }
    else {  // show only selected

        ensureVisible();
        first = nv->first();
        nv->setEnabled( false );
        maximized = selected;
    }

    pageChange( first, false );
    selectChan( selected );
    tb->update();
}


void SVGrafsM::graphSecsChanged( double d )
{
    {
        QMutexLocker    ml( &drawMtx );
        set.secs = d;
        {
            QMutexLocker    ml2( &theX->dataMtx );
            setGraphTimeSecs();
        }
        saveSettings();
    }

    theM->update();
}


void SVGrafsM::graphYScaleChanged( double d )
{
    bool    _applyAll = isMagChkOn();

    {
        QMutexLocker    ml( &drawMtx );
        {
            QMutexLocker    ml2( &theX->dataMtx );
            ic2Y[selected].yscl = d;
        }
        if( _applyAll )
           saveSettings();
    }

    if( _applyAll )
        applyAll();
    else
        theM->update();
}


void SVGrafsM::graphSetMagChk( Qt::CheckState state )
{
    QMutexLocker    ml( &drawMtx );
    switch( js ) {
        case jsOB:
        case jsNI: set.magChkOn = (state == Qt::Checked); break;
        default: return;
    }
    saveSettings();
}


void SVGrafsM::showColorDialog()
{
    MGraphY &Y  = ic2Y[selected];
    QColor  c   = tb->selectColor( theX->yColor[Y.iclr] );

    if( c.isValid() ) {

        int iclr = (int)theX->yColor.size();

        {
            QMutexLocker    ml( &drawMtx );
            {
                QMutexLocker    ml2( &theX->dataMtx );
                theX->yColor.push_back( c );
                Y.iclr = iclr;
            }
        }

        theM->update();
        tb->update();
    }
}


void SVGrafsM::applyAll()
{
// Copy settings to like usrType.

    {
        QMutexLocker    ml( &drawMtx );
        {
            QMutexLocker    ml2( &theX->dataMtx );
            const MGraphY   &Y = ic2Y[selected];
            for( int ic = 0, nC = (int)ic2Y.size(); ic < nC; ++ic ) {
                if( ic2Y[ic].usrType == Y.usrType )
                    ic2Y[ic].yscl = Y.yscl;
            }

            if( !Y.usrType )
                set.yscl0 = Y.yscl;
            else if( Y.usrType == 1 )
                set.yscl1 = Y.yscl;
            else
                set.yscl2 = Y.yscl;
        }
        saveSettings();
    }

    theM->update();
}


void SVGrafsM::blChkClicked( bool checked )
{
    QMutexLocker    ml( &drawMtx );
    set.blChkOn = checked;
    {
        QMutexLocker    ml2( &theX->dataMtx );
        theX->drawBaseLines = checked;
    }
    saveSettings();
}


void SVGrafsM::tnChkClicked( bool checked )
{
    QMutexLocker    ml( &drawMtx );
    set.tnChkOn = checked;
    Tn.setChecked( checked );
    saveSettings();
}


void SVGrafsM::txChkClicked( bool checked )
{
    QMutexLocker    ml( &drawMtx );
    set.txChkOn = checked;
    Tx.setChecked( checked );
    saveSettings();
}


void SVGrafsM::binMaxChkClicked( bool checked )
{
    {
        QMutexLocker    ml( &drawMtx );
        set.binMaxOn = checked;
        saveSettings();
    }

    eraseGraphs();
}


void SVGrafsM::refresh()
{
    mainApp()->getRun()->grfRefresh();
}


void SVGrafsM::colorTTL()
{
    gw->getTTLColorCtl()->showDialog();
}


void SVGrafsM::myMouseOverGraph( double x, double y, int iy )
{
    Q_UNUSED( x )

    if( iy < 0 || iy >= int(theX->Y.size()) ) {
        timStatBar.latestString( "" );
        return;
    }

    int ic  = lastMouseOverChan = theX->Y[iy]->usrChan;

    if( ic < 0 || ic >= chanCount() ) {
        timStatBar.latestString( "" );
        return;
    }

    QString     msg;

    if( ic < analogChanCount() ) {

        if( isRaster() )
            rasMouseOverMsg( msg, ic );
        else {
            double      vmax, mean, rms, stdev;
            const char  *unit;
            computeGraphMouseOverVars( ic, y, vmax, mean, stdev, rms, unit );
            msg = QString(
                "%1  Y= %2 / %3 %4 -- {mean, rms, stdv} %4: {%5, %6, %7}")
                .arg( myChanName( ic ) )
                .arg( y, 0, 'f', 3 )
                .arg( vmax, 0, 'f', 3 )
                .arg( unit )
                .arg( mean, 0, 'f', 3 )
                .arg( rms, 0, 'f', 3 )
                .arg( stdev, 0, 'f', 3 );
        }
    }

    timStatBar.latestString( msg );
}

/* ---------------------------------------------------------------- */
/* Private slots -------------------------------------------------- */
/* ---------------------------------------------------------------- */

void SVGrafsM::dblClickGraph( double x, double y, int iy )
{
    myClickGraph( x, y, iy );
    toggleMaximized();
}


void SVGrafsM::statBarDraw( QString s )
{
    if( is_gw )
        gw->statusBar()->showMessage( s );
}

/* ---------------------------------------------------------------- */
/* Protected ------------------------------------------------------ */
/* ---------------------------------------------------------------- */

QString SVGrafsM::clrToString( QColor c ) const
{
    return QString("%1").arg( c.rgb(), 0, 16 );
}


QColor SVGrafsM::clrFromString( QString s ) const
{
    return QColor::fromRgba( (QRgb)s.toUInt( 0, 16 ) );
}


void SVGrafsM::magSaveRestore( bool save )
{
    if( isMagChkOn() )
        return;

    QString fname;
    int     nAna = analogChanCount() - neurChanCount();

    if( !nAna )
        return;

    switch( js ) {
        case jsOB:
        {
            const CimCfg::ImProbeTable  &T  = mainApp()->cfgCtl()->prbTab;
            const CimCfg::ImProbeDat    &P  = T.get_iOneBox( p.im.obx_istr2isel( ip ) );
            fname = QString("fvw_ob_%1").arg( T.slot2Vers[P.adr.slot].bscsn );
        }
            break;
        case jsNI:
            fname = QString("fvw_ni_%1").arg( p.ni.dev1 );
            break;
        default:
            return;
    }

    STDSETTINGS( S, fname );
    S.beginGroup( "Analog_Mags" );

// im type: {0=AP, 1=LF, 2=SY}
// ob type: {      1=AN, 2=DG}
// ni type: {0=NU, 1=AN, 2=DG}

    if( save ) {

        QString sMags, m0;
        bool    diff = false;

        for( int ig = 0, nG = (int)ic2Y.size(); ig < nG; ++ig ) {
            if( ic2Y[ig].usrType == 1 ) {
                QString m = QString("%1").arg( ic2Y[ig].yscl );
                if( m0.isEmpty() )
                    sMags = m0 = m;
                else {
                    sMags += " " + m;
                    if( m != m0 )
                        diff = true;
                }
            }
        }

        if( diff ) {
            S.setValue( "nMags", nAna );
            S.setValue( "sMags", sMags.trimmed() );
        }
    }
    else {
        QString sMags;
        int     nMags = S.value( "nMags", 0 ).toInt();

        if( nMags == nAna ) {
            sMags = S.value( "sMags", "" ).toString();
            QStringList sl = sMags.split(
                                    QRegularExpression("\\s+"),
                                    Qt::SkipEmptyParts );
            if( sl.size() == nAna ) {
                int im = 0;
                for( int ig = 0, nG = (int)ic2Y.size(); ig < nG; ++ig ) {
                    if( ic2Y[ig].usrType == 1 )
                        ic2Y[ig].yscl = sl[im++].toDouble();
                }
            }
        }
    }

    S.endGroup();
}


void SVGrafsM::setSorting( bool userSorted )
{
    if( maximized >= 0 )
        toggleMaximized();

    {
        QMutexLocker    ml( &drawMtx );
        set.usrOrder = userSorted;
        mySort_ig2ic();
        externUpdateTimes = true;
        saveSettings();
    }

    ensureSelectionVisible();

    tb->update();
    nv->update();
}


void SVGrafsM::selectChan( int ic )
{
    if( ic < 0 )
        return;

    if( ic != selected ) {
        selected = ic;
        tb->setSelName( myChanName( ic ) );
        tb->update();
    }

    {
        QMutexLocker    ml( &theX->dataMtx );
        theX->setYSelByUsrChan( ic );
    }

    theM->update();
}


void SVGrafsM::ensureVisible()
{
// Find page with selected

    int page = nv->page();

    if( set.usrOrder ) {

        for( int ig = 0, nG = chanCount(); ig < nG; ++ig ) {

            if( ig2ic[ig] == selected ) {
                page = ig / set.navNChan;
                break;
            }
        }
    }
    else
        page = selected / set.navNChan;

// Select that page and redraw...
// However, pageChange won't get called if the
// current page isn't changing...so we call it.

    if( page != nv->page() )
        nv->setPage( page );
    else
        pageChange( page*set.navNChan, false );
}


// For each channel [0,nSpikeChan), calculate an 8-way
// neighborhood of indices into a timepoint's channels.
// - Annulus with {inner, outer} radii {self, 2} or {2, 8}.
// - The list is sorted for cache friendliness.
//
// Sel: {0=Off; 1=Loc 1,2; 2=Loc 2,8; 3=Glb All, 4=Glb Dmx}.
//
void SVGrafsM::sAveTable( const ShankMap &SM, int nSpikeChans, int sel )
{
    if( nSpikeChans > 0 && (sel == 1 || sel == 2) ) {

        int rin, rout;
        setLocalFilters( rin, rout, sel );
        car.lcl_init( &SM, rin, rout, false );
    }
}

/* ---------------------------------------------------------------- */
/* Private -------------------------------------------------------- */
/* ---------------------------------------------------------------- */

void SVGrafsM::initGraphs()
{
    ConnectUI( theM, SIGNAL(cursorOver(double,double,int)), this, SLOT(myMouseOverGraph(double,double,int)) );
    ConnectUI( theM, SIGNAL(lbutClicked(double,double,int)), this, SLOT(myClickGraph(double,double,int)) );
    ConnectUI( theM, SIGNAL(lbutDoubleClicked(double,double,int)), this, SLOT(dblClickGraph(double,double,int)) );
    ConnectUI( theM, SIGNAL(rbutClicked(double,double,int)), this, SLOT(myRClickGraph(double,double,int)) );

    theX->Y.clear();
    theX->yColor.clear();
    theX->yColor.push_back( set.clr0 );
    theX->yColor.push_back( set.clr1 );

    digitalType = mySetUsrTypes();

    const IMROTbl   *R  = 0;
    int             nAP = 0;

    if( js == jsIM ) {
        R   = p.im.prbj[ip].roTbl;
        nAP = R->nAP();
    }

    for( int ic = 0, nC = (int)ic2Y.size(); ic < nC; ++ic ) {

        MGraphY &Y = ic2Y[ic];
        int     idum;

        switch( Y.usrType ) {
            case 0:
                Y.yscl = set.yscl0;
                if( R )
                    Y.anashank = R->elShankColRow( idum, Y.anarow, ic );
                break;
            case 1:
                Y.yscl = set.yscl1;
                if( R )
                    Y.anashank = R->elShankColRow( idum, Y.anarow, ic - nAP );
                break;
            default:
                Y.yscl = set.yscl2;
                break;
        }

        Y.lhsLabel      = myChanName( ic );
        Y.usrChan       = ic;
        Y.iclr          = (Y.usrType < 2 ? Y.usrType : 1);
        // Y.anaclr        = -1;
        // Y.rasFlags      = 0;
        // Y.drawBinMax    = false;
        Y.isDigType     = Y.usrType == digitalType;
    }

    updateRHSFlags();
}


// This is where Mgraph is pointed to the active channels.
//
void SVGrafsM::pageChange( int first, bool internUpdateTimes )
{
    {
        QMutexLocker    ml( &drawMtx );
        {
            QMutexLocker    ml2( &theX->dataMtx );

            theX->Y.clear();

            if( maximized >= 0 ) {

                theX->fixedNGrf = 1;
                theX->Y.push_back( &ic2Y[maximized] );
            }
            else {

                theX->fixedNGrf = 0;

                for( int ig = first, nG = (int)ic2Y.size(); ig < nG; ++ig ) {

                    theX->Y.push_back( &ic2Y[ig2ic[ig]] );

                    if( ++theX->fixedNGrf >= set.navNChan )
                        break;
                }
            }

            update_ic2iy( first );

            theX->calcYpxPerGrf();
            theX->setYSelByUsrChan( selected );

            if( internUpdateTimes || externUpdateTimes ) {
                setGraphTimeSecs();
                externUpdateTimes = false;
            }
        }
    }

    theM->update();
}


void SVGrafsM::setGraphTimeSecs()
{
    theX->setSpanSecs( set.secs, mySampRate() );
    theX->setVGridLinesAuto();

// setSpanSecs will automatically propagate changes
// to all theX->Y[], but, if we're maximized we've
// got to propagate the change to all other graphs
// on this page manually.

    int nC = chanCount();

    if( maximized >= 0 ) {

        int newSize = ic2Y[maximized].yval.capacity();

        for( int ic = 0; ic < nC; ++ic ) {
            if( ic2iy[ic] > -1 )
                ic2Y[ic].resize( newSize );
        }
    }

// -----------
// Reset stats
// -----------

    if( !isRaster() ) {
        for( int ic = 0; ic < nC; ++ic ) {
            if( ic2iy[ic] > -1 )
                ic2stat[ic].clear();
        }
    }
}


// Same emplacement algorithm as pageChange().
//
void SVGrafsM::update_ic2iy( int first )
{
    int nG  = (int)ic2Y.size(),
        nY  = 0;

    ic2iy.fill( -1 );

    for( int ig = first; ig < nG; ++ig ) {

        ic2iy[ig2ic[ig]] = nY++;

        if( nY >= set.navNChan )
            break;
    }
}


