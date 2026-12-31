#ifndef SVGRAFSM_H
#define SVGRAFSM_H

#include "MGraph.h"
#include "CAR.h"
#include "GraphStats.h"
#include "TimedTextUpdate.h"
#include "TSpikeSettings.h"     // IWYU pragma: keep
#include "TTLClr.h"             // IWYU pragma: keep

#include <QWidget>

namespace DAQ {
struct Params;
}

class GraphsWindow;
class SVToolsM;
class MNavbar;
class SVShankCtl;
struct ShankMap;
class Biquad;

class QComboBox;

// Do update( int ip ) only if whole slot paused
//#define PAUSEWHOLESLOT

/* ---------------------------------------------------------------- */
/* Types ---------------------------------------------------------- */
/* ---------------------------------------------------------------- */

// This is a QWidget with a MNavbar above and a single MGraph below.
// As graph pages change we point the MGraphX.Y vector to the
// corresponding ic2Y entries.
//
class SVGrafsM : public QWidget
{
    Q_OBJECT

protected:
    struct UsrSettings {
    // Default settings:
    // All graphs get these settings initially.
    // Toolbar can change individual graphs.
    // Only applyAll saves new defaults.
    //
        double  secs,
                yscl0,      // AP
                yscl1,      // LF or Aux
                yscl2;      // Digital (always 1.0)
        QColor  clr0,       // AP
                clr1;       // LF or Aux
        int     navNChan,
                bandSel,    // {0=off, 1=AP, 2=LF, 3=AP+LF}
                sAveSel;    // {0=off, 1=lcl, 2=lcl', 3=gbl, 4=dmx}
        bool    magChkOn,
                blChkOn,
                tnChkOn,
                txChkOn,
                binMaxOn,
                usrOrder;
    };

    class DCAve {
    private:
        std::vector<float>  sum;
        double              clock;
        int                 cnt,
                            nC,
                            i0,
                            nI;
    public:
        std::vector<int>    lvl;
    public:
        void init( int nChannels, int c0, int cLim );
        void setChecked( bool checked );
        void updateLvl( const qint16 *d, int ntpts, int dwnSmp );
        void apply( qint16 *d, int ntpts, int dwnSmp );
        void applyLF( qint16 *d, int ntpts, int dwnSmp );
    private:
        void updateSums( const qint16 *d, int ntpts, int dwnSmp );
    };

protected:
    GraphsWindow            *gw;
    SVToolsM                *tb;
    MNavbar                 *nv;
    SVShankCtl              *shankCtl;
    const DAQ::Params       &p;
    MGraph                  *theM;
    MGraphX                 *theX;
    QAction                 *audioLAction,
                            *audioRAction,
                            *audioBAction,
                            *sortAction,
                            *saveAction,
                            *refreshAction,
                            *cTTLAction;
    Biquad                  *hipass,
                            *lopass;
    CAR                     car;
    std::vector<MGraphY>    ic2Y;
    std::vector<GraphStats> ic2stat;
    std::vector<QString>    vshana;
    QVector<int>            ic2iy,
                            ig2ic;
    mutable QRecursiveMutex drawMtx;
    mutable QMutex          fltMtx;
    UsrSettings             set;
    DCAve                   Tn,
                            Tx;
    TimedTextUpdate         timStatBar;
    int                     js,
                            ip,
                            jpanel,
                            digitalType,
                            lastMouseOverChan,
                            selected,
                            maximized;
    bool                    externUpdateTimes,
                            inConstructor,
                            is_gw;

public:
    SVGrafsM(
        GraphsWindow        *gw,
        const DAQ::Params   &p,
        int                 js,
        int                 ip,
        int                 jpanel );
    void init( SVToolsM *tb );
    virtual ~SVGrafsM();

    void setDeleting();
    QWidget *getGWWidget()  {return (QWidget*)gw;}
    MGraphX *getTheX()      {return theX;}

    void eraseGraphs();
    virtual void putSamps( vec_i16 &data, quint64 headCt ) = 0;
    virtual void updateRHSFlags() = 0;
    virtual void updateProbe( bool /*shankMap*/, bool /*chanMap*/ )         {}
    virtual void setAnatomyPP( const QString& /*elems*/, int /*sk*/ )       {}
    virtual void getAnatomyPP( std::vector<QString>& velems, int /*ip*/ )   {velems.clear();}

    virtual int chanCount()       const = 0;
    virtual int neurChanCount()   const = 0;
    virtual int analogChanCount() const = 0;
    virtual bool isImec()         const = 0;
    virtual bool isRaster() const   {return false;}
    int  navNChan()         const   {return set.navNChan;}
    int  curSel()           const   {return selected;}
    int  curBandSel()       const   {return set.bandSel;}
    int  curSAveSel()       const   {return set.sAveSel;}
    bool isMagChkOn()       const;
    bool isBlChkOn()        const   {return set.blChkOn;}
    bool isTnChkOn()        const   {return set.tnChkOn;}
    bool isTxChkOn()        const   {return set.txChkOn;}
    bool isBinMaxOn()       const   {return set.binMaxOn;}
    bool isUsrOrder()       const   {return set.usrOrder;}
    bool isMaximized()      const   {return maximized > -1;}
    bool isShankVis() const;
    void getSelScales( double &xSpn, double &yScl ) const;
    QColor getSelColor() const;
    virtual bool isSelAnalog() const = 0;
    virtual void setRecordingEnabled( bool checked ) = 0;
    virtual void nameLocalFilters( QComboBox* /*CB*/ ) const    {}
    virtual void setLocalFilters( int &rin, int &rout, int iflt ) = 0;

    virtual void setTspike( const TSpikeSettings& /*T*/ )       {}
    virtual void getTspike( TSpikeSettings& /*T*/ ) const       {}
    virtual void setTTLClr( const TTLClrValN& /*T*/ )           {}
    virtual void getTTLClr( TTLClrValN& /*T*/ ) const           {}

public slots:
    // Navbar
    void toggleSorting();
    void showShanks();
    void closeShanks( bool force );
    void nchanChanged( int val, int first );
    void firstChanged( int first );
    // SVTools
    void ensureSelectionVisible();
    void toggleMaximized();
    void graphSecsChanged( double d );
    void graphYScaleChanged( double d );
    void graphSetMagChk( Qt::CheckState state );
    void showColorDialog();
    void applyAll();
    void blChkClicked( bool checked );
    void tnChkClicked( bool checked );
    void txChkClicked( bool checked );
    void binMaxChkClicked( bool checked );
    virtual void bandSelChanged( int /*sel*/ )  {}
    virtual void sAveSelChanged( int /*sel*/ )  {}
    virtual void rasNMaxChanged( int /*val*/ )  {}
    virtual void rasPMaxChanged( int /*val*/ )  {}
    // Right-click
    void refresh();
    void colorTTL();
    void myMouseOverGraph( double x, double y, int iy );

private slots:
    virtual void myClickGraph( double x, double y, int iy ) = 0;
    void dblClickGraph( double x, double y, int iy );
    virtual void myRClickGraph( double x, double y, int iy ) = 0;
    void statBarDraw( QString s );

protected:
    QString clrToString( QColor c ) const;
    QColor clrFromString( QString s ) const;

    virtual void myInit() = 0;
    virtual double mySampRate() const = 0;
    virtual void mySort_ig2ic() = 0;
    virtual QString myChanName( int ic ) const = 0;
    virtual const QBitArray mySaveBits() const = 0;
    virtual int mySetUsrTypes() = 0;
    virtual void computeGraphMouseOverVars(
        int             /*ic*/,
        double&         /*y*/,
        double&         /*vmax*/,
        double&         /*mean*/,
        double&         /*stdev*/,
        double&         /*rms*/,
        const char*&    /*unit*/ ) const                                {}
    virtual void rasMouseOverMsg( QString& /*msg*/, int /*ic*/ ) const  {}

    virtual void loadSettings() = 0;
    virtual void saveSettings() const = 0;
    void magSaveRestore( bool save );

    void setSorting( bool userSorted );
    void selectChan( int ic );
    void ensureVisible();

    void sAveTable( const ShankMap &SM, int nSpikeChans, int sel );

private:
    void initGraphs();

    void pageChange( int first, bool internUpdateTimes = true );
    void setGraphTimeSecs();
    void update_ic2iy( int first );
};

#endif  // SVGRAFSM_H


