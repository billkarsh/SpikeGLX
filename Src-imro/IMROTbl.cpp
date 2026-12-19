
#include "IMROTbl_T0.h"
#include "IMROTbl_T1020.h"
#include "IMROTbl_T1030.h"
#include "IMROTbl_T1100.h"
#include "IMROTbl_T1110.h"
#include "IMROTbl_T1120.h"
#include "IMROTbl_T1121.h"
#include "IMROTbl_T1122.h"
#include "IMROTbl_T1123.h"
#include "IMROTbl_T1200.h"
#include "IMROTbl_T1221.h"
#include "IMROTbl_T1300.h"
#include "IMROTbl_T21.h"
#include "IMROTbl_T24.h"
#include "IMROTbl_T2003.h"
#include "IMROTbl_T2013.h"
#include "IMROTbl_T2020.h"
#include "IMROTbl_T2022.h"
#include "IMROTbl_T3010.h"
#include "IMROTbl_T3020.h"
#include "IMROTbl_T3022.h"
#include "IMROTbl_T3A.h"
#include "GeomMap.h"
#include "ShankMap.h"
#include "Util.h"
#include "Version.h"

#ifdef HAVE_IMEC
#include "IMEC/API4/NeuropixAPI.h"
using namespace Neuropixels;
#endif

#include <QFileInfo>
#include <QThread>

/* ---------------------------------------------------------------- */
/* IMRO_Site ------------------------------------------------------ */
/* ---------------------------------------------------------------- */

bool IMRO_Site::operator<( const IMRO_Site &rhs ) const
{
    if( s < rhs.s )
        return true;
    if( s > rhs.s )
        return false;
    if( r < rhs.r )
        return true;
    if( r > rhs.r )
        return false;
    return c < rhs.c;
}

/* ---------------------------------------------------------------- */
/* IMRO_ROI ------------------------------------------------------- */
/* ---------------------------------------------------------------- */

bool IMRO_ROI::containsC( int c ) const
{
// Within left?

    if( c0 < 0 )
        ;
    else if( c < c0 )
        return false;

// Within right?

    if( cLim < 0 )
        return true;

    return c < cLim;
}


bool IMRO_ROI::operator==( const IMRO_ROI &rhs ) const
{
    return s==rhs.s
            && r0==rhs.r0 && rLim==rhs.rLim
            && c0==rhs.c0 && cLim==rhs.cLim;
}


bool IMRO_ROI::operator<( const IMRO_ROI &rhs ) const
{
    if( s < rhs.s )
        return true;
    if( s > rhs.s )
        return false;
    if( r0 < rhs.r0 )
        return true;
    if( r0 > rhs.r0 )
        return false;
    if( rLim < rhs.rLim )
        return true;
    if( rLim > rhs.rLim )
        return false;

    int cme = (c0 >= 0 ? c0 : 0);
    int crh = (rhs.c0 >= 0 ? rhs.c0 : 0);

    if( cme < crh )
        return true;
    if( cme > crh )
        return false;

    cme = (cLim >= 0 ? cLim : INT_MAX);
    crh = (rhs.cLim >= 0 ? rhs.cLim : INT_MAX);

    return cme < crh;
}

/* ---------------------------------------------------------------- */
/* IMROTbl -------------------------------------------------------- */
/* ---------------------------------------------------------------- */

IMROTbl::IMROTbl( const QString &pn, int type ) : pn(pn), type(type)
{
// Old codes ---------------------------------
    if( pn.startsWith( "PRB_1_4" ) ||
        pn.startsWith( "PRB_1_2" ) ) {
        // PRB_1_4_0480_1 (Silicon cap)
        // PRB_1_4_0480_1_C (Metal cap)
        // PRB_1_2_0480_2
        _ncolhwr    = 2;
        _ncolvis    = 4;
        _col2vis_ev = {1,3};
        _col2vis_od = {0,2};
        _shankpitch = 0;
        _shankwid   = 70;
        _tiplength  = 209;
        _x0_ev      = 27;
        _x0_od      = 11;
        _xpitch     = 32;
        _zpitch     = 20;
    }
    else if( pn.startsWith( "PRB2_1" ) ) {
        // PRB2_1_2_0640_0
        // NP 2.0 SS scrambled el 1280
        _ncolhwr    = 2;
        _ncolvis    = 2;
        _col2vis_ev = {0,1};
        _col2vis_od = {0,1};
        _shankpitch = 0;
        _shankwid   = 70;
        _tiplength  = 206;
        _x0_ev      = 27;
        _x0_od      = 27;
        _xpitch     = 32;
        _zpitch     = 15;
    }
    else if( pn.startsWith( "PRB2_4" ) ) {
        // PRB2_4_2_0640_0
        // NP 2.0 MS el 1280
        _ncolhwr    = 2;
        _ncolvis    = 2;
        _col2vis_ev = {0,1};
        _col2vis_od = {0,1};
        _shankpitch = 250;
        _shankwid   = 70;
        _tiplength  = 206;
        _x0_ev      = 27;
        _x0_od      = 27;
        _xpitch     = 32;
        _zpitch     = 15;
    }
// New codes ---------------------------------
    else if( pn.startsWith( "NP" ) ) {

        switch( pn.mid( 2 ).toInt() ) {
            case 1000:  // PRB_1_4_0480_1 (Silicon cap)
            case 1001:  // PRB_1_4_0480_1_C (Metal cap)
            case 1010:  // Sapiens (NHP 10mm SOI 125 with Metal cap)
            case 1011:  // 1.0 NHP short wired (with GND wire and tip sharpened)
            case 1012:  // 1.0 NHP short biocompatible packaging (parylene coating), cap
            case 1013:  // 1.0 NHP short biocompatible packaging (parylene coating) sterilized, cap
            case 1014:  // 1.0 NHP short biocompatible packaging sterilized, cap
                _ncolhwr    = 2;
                _ncolvis    = 4;
                _col2vis_ev = {1,3};
                _col2vis_od = {0,2};
                _shankpitch = 0;
                _shankwid   = 70;
                _tiplength  = 209;
                _x0_ev      = 27;
                _x0_od      = 11;
                _xpitch     = 32;
                _zpitch     = 20;
                break;
            case 1015:  // 1.0 NHP short linear, cap
            case 1016:  // 1.0 NHP short linear biocompatible packaging unsterilized, cap
            case 1017:  // 1.0 NHP short linear biocompatible packaging sterilized, cap
                _ncolhwr    = 2;
                _ncolvis    = 2;
                _col2vis_ev = {0,1};
                _col2vis_od = {0,1};
                _shankpitch = 0;
                _shankwid   = 70;
                _tiplength  = 209;
                _x0_ev      = 27;
                _x0_od      = 27;
                _xpitch     = 32;
                _zpitch     = 20;
                break;
            case 1020:  // NHP phase 2 (active) 25 mm, SOI35 el 2496
            case 1021:  // NHP phase 2 (active) 25 mm, SOI60 el 2496
                _ncolhwr    = 2;
                _ncolvis    = 4;
                _col2vis_ev = {1,3};
                _col2vis_od = {0,2};
                _shankpitch = 0;
                _shankwid   = 125;
                _tiplength  = 373;
                _x0_ev      = 27;
                _x0_od      = 11;
                _xpitch     = 87;
                _zpitch     = 20;
                break;
            case 1022:  // NHP phase 2 (active) 25 mm, SOI115 linear
                _ncolhwr    = 2;
                _ncolvis    = 2;
                _col2vis_ev = {0,1};
                _col2vis_od = {0,1};
                _shankpitch = 0;
                _shankwid   = 125;
                _tiplength  = 373;
                _x0_ev      = 11;
                _x0_od      = 11;
                _xpitch     = 103;
                _zpitch     = 20;
                break;
            case 1030:  // NHP phase 2 (active) 45 mm, SOI90 el 4416
            case 1031:  // NHP phase 2 (active) 45 mm, SOI125 el 4416
                _ncolhwr    = 2;
                _ncolvis    = 4;
                _col2vis_ev = {1,3};
                _col2vis_od = {0,2};
                _shankpitch = 0;
                _shankwid   = 125;
                _tiplength  = 373;
                _x0_ev      = 27;
                _x0_od      = 11;
                _xpitch     = 87;
                _zpitch     = 20;
                break;
            case 1032:  // NHP phase 2 (active) 45 mm, SOI115 / 125 linear, cap
            case 1033:  // NHP phase 2 (active) 45 mm, SOI115 / 125 linear sterilized, cap
            case 1040:  // Neuropixels 1.0 NHP MAX long, tube underneath shank, linear, probe with silicon cap, 35 um shank thickness
            case 1041:  // Neuropixels 1.0 NHP MAX long, tube underneath shank, linear, probe with 1.0 metal cap, 35 um shank thickness
            case 1042:  // Neuropixels 1.0 NHP MAX long, tube underneath shank, linear, probe with 2.0 metal cap, 35 um shank thickness
            case 1050:  // Neuropixels 1.0 NHP MAX long, tube around shank, linear, probe with 1.0 metal cap
            case 1051:  // Neuropixels 1.0 NHP MAX long, tube around shank, linear, probe with 2.0 metal cap
                _ncolhwr    = 2;
                _ncolvis    = 2;
                _col2vis_ev = {0,1};
                _col2vis_od = {0,1};
                _shankpitch = 0;
                _shankwid   = 125;
                _tiplength  = 373;
                _x0_ev      = 11;
                _x0_od      = 11;
                _xpitch     = 103;
                _zpitch     = 20;
                break;
            case 1100:  // UHD phase 1 el 384
                _ncolhwr    = 8;
                _ncolvis    = 8;
                _col2vis_ev = {0,1,2,3,4,5,6,7};
                _col2vis_od = {0,1,2,3,4,5,6,7};
                _shankpitch = 0;
                _shankwid   = 70;
                _tiplength  = 206.5;
                _x0_ev      = 14;
                _x0_od      = 14;
                _xpitch     = 6;
                _zpitch     = 6;
                break;
            case 1110:  // UHD phase 2 el 6144
                _ncolhwr    = 8;
                _ncolvis    = 8;
                _col2vis_ev = {0,1,2,3,4,5,6,7};
                _col2vis_od = {0,1,2,3,4,5,6,7};
                _shankpitch = 0;
                _shankwid   = 73;
                _tiplength  = 203.5;
                _x0_ev      = 15.5f;
                _x0_od      = 15.5f;
                _xpitch     = 6;
                _zpitch     = 6;
                break;
            case 1120:  // UHD phase 3 (layout 2) 2x192 (4.5um pitch)
                _ncolhwr    = 2;
                _ncolvis    = 14;
                _col2vis_ev = {0,1};
                _col2vis_od = {0,1};
                _shankpitch = 0;
                _shankwid   = 70;
                _tiplength  = 205.75;
                _x0_ev      = 6.75f;
                _x0_od      = 6.75f;
                _xpitch     = 4.5f;
                _zpitch     = 4.5f;
                break;
            case 1121:  // UHD phase 3 (layout 1) 1x384 (3um pitch)
                _ncolhwr    = 1;
                _ncolvis    = 21;
                _col2vis_ev = {0};
                _col2vis_od = {0};
                _shankpitch = 0;
                _shankwid   = 70;
                _tiplength  = 205.25;
                _x0_ev      = 6.25f;
                _x0_od      = 6.25f;
                _xpitch     = 3;
                _zpitch     = 3;
                break;
            case 1122:  // UHD phase 3 (layout 3) 16x24 (3um pitch)
                _ncolhwr    = 16;
                _ncolvis    = 16;
                _col2vis_ev = {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15};
                _col2vis_od = {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15};
                _shankpitch = 0;
                _shankwid   = 70;
                _tiplength  = 205.25;
                _x0_ev      = 12.5f;
                _x0_od      = 12.5f;
                _xpitch     = 3;
                _zpitch     = 3;
                break;
            case 1123:  // UHD phase 3 (layout 4) 12x32 (4.5um pitch)
                _ncolhwr    = 12;
                _ncolvis    = 12;
                _col2vis_ev = {0,1,2,3,4,5,6,7,8,9,10,11};
                _col2vis_od = {0,1,2,3,4,5,6,7,8,9,10,11};
                _shankpitch = 0;
                _shankwid   = 70;
                _tiplength  = 205.75;
                _x0_ev      = 10.25f;
                _x0_od      = 10.25f;
                _xpitch     = 4.5f;
                _zpitch     = 4.5f;
                break;
            case 1200:  // NHP 128 channel analog 25mm
            case 1210:  // NHP 128 channel analog 45mm
            case 1221:  // Custom layout defaults
                _ncolhwr    = 2;
                _ncolvis    = 4;
                _col2vis_ev = {1,3};
                _col2vis_od = {0,2};
                _shankpitch = 0;
                _shankwid   = 125;
                _tiplength  = 372;
                _x0_ev      = 56.5f;
                _x0_od      = 36.5f;
                _xpitch     = 32;
                _zpitch     = 31;
                break;
            case 1300:  // Optopix phase1
            case 1400:  // Opto-II pre-Alpha
                _ncolhwr    = 2;
                _ncolvis    = 2;
                _col2vis_ev = {0,1};
                _col2vis_od = {0,1};
                _shankpitch = 0;
                _shankwid   = 70;
                _tiplength  = 209;
                _x0_ev      = 11;
                _x0_od      = 11;
                _xpitch     = 48;
                _zpitch     = 20;
                break;
            case 2000:  // NP 2.0 SS scrambled el 1280
            case 2003:  // Neuropixels 2.0 single shank probe
            case 2004:  // Neuropixels 2.0 single shank probe with cap
            case 2005:  // Neuropixels 2.0 single shank NHP short linear probe with cap
                _ncolhwr    = 2;
                _ncolvis    = 2;
                _col2vis_ev = {0,1};
                _col2vis_od = {0,1};
                _shankpitch = 0;
                _shankwid   = 70;
                _tiplength  = 206;
                _x0_ev      = 27;
                _x0_od      = 27;
                _xpitch     = 32;
                _zpitch     = 15;
                break;
            case 2006:  // Neuropixels 2.0 single shank NHP short staggered sterilized, cap
                _ncolhwr    = 2;
                _ncolvis    = 4;
                _col2vis_ev = {1,3};
                _col2vis_od = {0,2};
                _shankpitch = 0;
                _shankwid   = 70;
                _tiplength  = 206;
                _x0_ev      = 27;
                _x0_od      = 11;
                _xpitch     = 32;
                _zpitch     = 15;
                break;
            case 2010:  // NP 2.0 MS el 1280
            case 2013:  // Neuropixels 2.0 multishank probe
            case 2014:  // Neuropixels 2.0 multishank probe with cap
                _ncolhwr    = 2;
                _ncolvis    = 2;
                _col2vis_ev = {0,1};
                _col2vis_od = {0,1};
                _shankpitch = 250;
                _shankwid   = 70;
                _tiplength  = 206;
                _x0_ev      = 27;
                _x0_od      = 27;
                _xpitch     = 32;
                _zpitch     = 15;
                break;
            case 2020:  // Neuropixels 2.0 multi shank probe quad base (Ph 2C)
            case 2021:  // Neuropixels 2.0 multi shank probe quad base with cap (Ph 2C)
                _ncolhwr    = 2;
                _ncolvis    = 2;
                _col2vis_ev = {0,1};
                _col2vis_od = {0,1};
                _shankpitch = 250;
                _shankwid   = 70;
                _tiplength  = 206;
                _x0_ev      = 27;
                _x0_od      = 27;
                _xpitch     = 32;
                _zpitch     = 15;
                break;
            case 2022:  // Neuropixels 2.0 multi shank probe quad base NHP with cap (Ph 2C), cabling, sharpened, sterile packaging
                _ncolhwr    = 2;
                _ncolvis    = 4;
                _col2vis_ev = {1,3};
                _col2vis_od = {0,2};
                _shankpitch = 2141.45f;
                _shankwid   = 70;
                _tiplength  = 206;
                _x0_ev      = 27;
                _x0_od      = 11;
                _xpitch     = 20;
                _zpitch     = 15;
                break;
            case 3000:  // Passive NP3 probe
                _ncolhwr    = 1;
                _ncolvis    = 4;
                _col2vis_ev = {3};
                _col2vis_od = {3};
                _shankpitch = 0;
                _shankwid   = 70;
                _tiplength  = 206;
                _x0_ev      = 59;
                _x0_od      = 59;
                _xpitch     = 15;
                _zpitch     = 15;
                break;
            case 3010:  // Neuropixels NP3 phase1B single shank silicon cap
            case 3011:  // Neuropixels NP3 phase1B single shank metal cap
                _ncolhwr    = 2;
                _ncolvis    = 2;
                _col2vis_ev = {0,1};
                _col2vis_od = {0,1};
                _shankpitch = 0;
                _shankwid   = 70;
                _tiplength  = 203;
                _x0_ev      = 27;
                _x0_od      = 27;
                _xpitch     = 32;
                _zpitch     = 15;
                break;
            case 3020:  // Neuropixels NP3 phase1B multishank silicon cap
            case 3021:  // Neuropixels NP3 phase1B multishank metal cap
            case 3022:  // Neuropixels NP3 pre-alpha multishank silicon cap
                _ncolhwr    = 2;
                _ncolvis    = 2;
                _col2vis_ev = {0,1};
                _col2vis_od = {0,1};
                _shankpitch = 250;
                _shankwid   = 70;
                _tiplength  = 204;
                _x0_ev      = 27;
                _x0_od      = 27;
                _xpitch     = 32;
                _zpitch     = 15;
                break;
            default:
                // likely early model 1.0
                _ncolhwr    = 2;
                _ncolvis    = 4;
                _col2vis_ev = {1,3};
                _col2vis_od = {0,2};
                _shankpitch = 0;
                _shankwid   = 70;
                _tiplength  = 209;
                _x0_ev      = 27;
                _x0_od      = 11;
                _xpitch     = 32;
                _zpitch     = 20;
                break;
        }
    }
    else if( pn == "Probe3A" ) {
        _ncolhwr    = 2;
        _ncolvis    = 4;
        _col2vis_ev = {1,3};
        _col2vis_od = {0,2};
        _shankpitch = 0;
        _shankwid   = 70;
        _tiplength  = 209;
        _x0_ev      = 27;
        _x0_od      = 11;
        _xpitch     = 32;
        _zpitch     = 20;
    }
    else {
        // likely early model 1.0
        _ncolhwr    = 2;
        _ncolvis    = 4;
        _col2vis_ev = {1,3};
        _col2vis_od = {0,2};
        _shankpitch = 0;
        _shankwid   = 70;
        _tiplength  = 209;
        _x0_ev      = 27;
        _x0_od      = 11;
        _xpitch     = 32;
        _zpitch     = 20;
    }
}


// Return min row to graft into world-map, or,
// return -1 to keep all.
//
int IMROTbl::svy_minRow( int shank, int bank ) const
{
    Q_UNUSED( shank )

    int nFullBanks = nElecPerShank() / nChanPerBank();

    if( bank > nFullBanks - 1 )
        return nFullBanks * nChanPerBank() / nCol_hwr();

    return -1;
}


bool IMROTbl::loadFile( QString &msg, const QString &path )
{
    QFile       f( path );
    QFileInfo   fi( path );

    if( !fi.exists() ) {

        msg = QString("Can't find '%1'").arg( fi.fileName() );
        return false;
    }
    else if( f.open( QIODevice::ReadOnly | QIODevice::Text ) ) {

        QString reason;

        if( fromString( &reason, f.readAll() ) ) {

            msg = QString("Loaded (id=%1) file '%2'")
                    .arg( pn ).arg( fi.fileName() );
            return true;
        }
        else {
            msg = QString("Error: %1 in file '%2'")
                    .arg( reason ).arg( fi.fileName() );
            return false;
        }
    }
    else {
        msg = QString("File error <%1> opening(read) '%2'")
        .arg( f.errorString() ).arg( fi.fileName() );
        return false;
    }
}


bool IMROTbl::saveFile( QString &msg, const QString &path ) const
{
    QFile       f( path );
    QFileInfo   fi( path );

    if( f.open( QIODevice::WriteOnly | QIODevice::Text ) ) {

        int n = f.write( STR2CHR( toString() ) );

        if( n > 0 ) {

            msg = QString("Saved (pn=%1) file '%2'")
                    .arg( pn )
                    .arg( fi.fileName() );
            return true;
        }
        else {
            msg = QString("Error writing '%1'").arg( fi.fileName() );
            return false;
        }
    }
    else {
        msg = QString("File error <%1> opening(write) '%2'")
        .arg( f.errorString() ).arg( fi.fileName() );
        return false;
    }
}


void IMROTbl::toShankMap_hwr( ShankMap &S ) const
{
    S.ns = nShank();
    S.nc = _ncolhwr;
    S.nr = nRow();
    S.e.clear();

    for( int ic = 0, nC = nAP(); ic < nC; ++ic ) {

        int sh, cl, rw, u;

        sh = elShankColRow( cl, rw, ic );
        u  = !chIsRef( ic );

        S.e.push_back( ShankMapDesc( sh, cl, rw, u ) );
    }
}


void IMROTbl::toShankMap_vis( ShankMap &S ) const
{
    S.ns = nShank();
    S.nc = _ncolvis;
    S.nr = nRow();
    S.e.clear();

    for( int ic = 0, nC = nAP(); ic < nC; ++ic ) {

        int sh, cl, rw, u;

        sh = elShankColRow( cl, rw, ic );
        u  = !chIsRef( ic );
        cl = (rw & 1 ? _col2vis_od[cl] : _col2vis_ev[cl]);

        S.e.push_back( ShankMapDesc( sh, cl, rw, u ) );
    }
}


void IMROTbl::toShankMap_snsFileChans(
    ShankMap            &S,
    const QVector<uint> &saved,
    int                 offset ) const
{
    S.ns = nShank();
    S.nc = _ncolvis;
    S.nr = nRow();
    S.e.clear();

    int nC  = nAP(),
        nI  = qMin( saved.size(), nC );

    for( int i = 0; i < nI; ++i ) {

        int ic, sh, cl, rw, u;

        ic = saved[i] - offset;

        if( ic >= nC )
            break;

        sh = elShankColRow( cl, rw, ic );
        u  = !chIsRef( ic );
        cl = (rw & 1 ? _col2vis_od[cl] : _col2vis_ev[cl]);

        S.e.push_back( ShankMapDesc( sh, cl, rw, u ) );
    }
}


void IMROTbl::toGeomMap_snsFileChans(
    GeomMap             &G,
    const QVector<uint> &saved,
    int                 offset ) const
{
    G.pn = pn;
    G.ns = nShank();
    G.ds = _shankpitch;
    G.wd = _shankwid;
    G.e.clear();

    int nC  = nAP(),
        nI  = qMin( saved.size(), nC );

    for( int i = 0; i < nI; ++i ) {

        float   x, z;
        int     ic, sh, cl, rw, u;

        ic = saved[i] - offset;

        if( ic >= nC )
            break;

        sh = elShankColRow( cl, rw, ic );
        u  = !chIsRef( ic );
        x  = (rw & 1 ? _x0_od : _x0_ev) + cl * _xpitch;
        z  = rw * _zpitch;

        G.e.push_back( GeomMapDesc( sh, x, z, u ) );
    }
}


int IMROTbl::maxBank( int ch, int shank ) const
{
    Q_UNUSED( shank )
    return (nElecPerShank() - 1 - ch % nChanPerBank()) / nChanPerBank();
}


QString IMROTbl::chan0Ref() const
{
#ifdef HAVE_IMEC
    int shank, bank, type = refTypeAndFields( shank, bank, 0 );

    switch( type ) {
        case EXT_REF: return "ext";
        case TIP_REF:
        {
            QString tipj = QString("tip%1").arg( shank );
            for( int ic = 1, nc = nShank(); ic < nc; ++ic ) {
                type = refTypeAndFields( shank, bank, ic );
                if( type != TIP_REF || shank != ic )
                    return tipj;
            }
            return "join_tips";
        }
        case INT_REF: return QString("shank%1_bank%2").arg( shank ).arg( bank );
        case GND_REF: return "gnd";
        default:      return "???";
    }
#else
    return QString();
#endif
}


bool IMROTbl::anyChanFullBand() const
{
    if( !nLF() )
        return true;

    for( int ic = 0, nC = nChan(); ic < nC; ++ic ) {
        if( !apFlt( ic ) )
            return true;
    }

    return false;
}


QString IMROTbl::muxTable_toString() const
{
    std::vector<int>    Tbl;
    int                 *T;
    int                 nADC, nGrp;

    muxTable( nADC, nGrp, Tbl );
    T = &Tbl[0];

    QString s = QString("(%1,%2)").arg( nADC ).arg( nGrp );

    for( int irow = 0; irow < nGrp; ++irow ) {

        s += QString("(%1").arg( *T++ );

        for( int icol = 1; icol < nADC; ++icol )
            s += QString(" %1").arg( *T++ );

        s += ")";
    }

    return s;
}

/* ---------------------------------------------------------------- */
/* Hardware ------------------------------------------------------- */
/* ---------------------------------------------------------------- */

// This method connects one electrode per channel.
//
int IMROTbl::selectSites4( const PAddr& adr, int writeMode ) const
{
#ifdef HAVE_IMEC
// ------------------------------------
// Connect all according to table banks
// ------------------------------------

    NP_ErrorCode    err;

    for( int ic = 0, nC = nChan(); ic < nC; ++ic ) {

        if( chIsRef( ic ) )
            continue;

        int bank, shank = elShankAndBank( bank, ic );

        err = np_selectElectrode(
                adr.slot, adr.port, adr.dock, ic, shank, bank );

        if( err != SUCCESS )
            return err;
    }

    if( writeMode ) {

        for( int itry = 1; itry <= 10; ++itry ) {

            err = np_writeProbeConfiguration(
                    adr.slot, adr.port, adr.dock, writeMode == 1 );

            if( err == SUCCESS ) {
                if( itry > 1 ) {
                    Warning() <<
                    QString("Probe(%1): writeConfig() took %2 tries.")
                    .arg( adr.tx_spd() ).arg( itry );
                }
                break;
            }

            QThread::msleep( 100 );
        }

        return err;
    }
#else
    Q_UNUSED( adr )
    Q_UNUSED( writeMode )
#endif

    return 0;
}


int IMROTbl::selectRefs4( const PAddr& adr ) const
{
#ifdef HAVE_IMEC
// -------------------------------
// Disconnect the 4 shank switches
// -------------------------------

    if( nShank() == 4 ) {

        for( int ic = 0; ic < 4; ++ic ) {

            NP_ErrorCode    err =
            np_setReference(
                adr.slot, adr.port, adr.dock, ic, ic, NONE_REF, 0 );

            if( err != SUCCESS )
                return err;
        }
    }

// ---------------------------------------
// Connect all according to table ref data
// ---------------------------------------

    for( int ic = 0, nC = nChan(); ic < nC; ++ic ) {

        int             type, shank, bank;
        NP_ErrorCode    err;

        type = refTypeAndFields( shank, bank, ic );

        err = np_setReference( adr.slot, adr.port, adr.dock, ic,
                shank, channelreference_t(type), bank );

        if( err != SUCCESS )
            return err;
    }
#else
    Q_UNUSED( adr )
#endif

    return 0;
}


int IMROTbl::selectGains4( const PAddr& adr ) const
{
#ifdef HAVE_IMEC
// --------------------------------
// Set all according to table gains
// --------------------------------

    for( int ic = 0, nC = nChan(); ic < nC; ++ic ) {

        NP_ErrorCode    err;

        err = np_setGain( adr.slot, adr.port, adr.dock, ic,
                gainToIdx( apGain( ic ) ),
                gainToIdx( lfGain( ic ) ) );

//---------------------------------------------------------
// Experiment to visualize LF scambling on shankviewer by
// setting every nth gain high and others low.
#if 0
        int apidx, lfidx;

        if( !(ic % 10) ) {
            apidx = R->gainToIdx( 3000 );
            lfidx = R->gainToIdx( 3000 );
        }
        else {
            apidx = R->gainToIdx( 50 );
            lfidx = R->gainToIdx( 50 );
        }

        err = np_setGain( P.adr.slot, P.adr.port, P.adr.dock, ic,
                apidx,
                lfidx );
#endif
//---------------------------------------------------------

        if( err != SUCCESS )
            return err;
    }
#else
    Q_UNUSED( adr )
#endif

    return 0;
}


int IMROTbl::selectAPFlts4( const PAddr& adr ) const
{
#ifdef HAVE_IMEC
// ----------------------------------
// Set all according to table filters
// ----------------------------------

    for( int ic = 0, nC = nChan(); ic < nC; ++ic ) {

        NP_ErrorCode    err;

        err = np_setAPCornerFrequency(
                adr.slot, adr.port, adr.dock, ic, !apFlt( ic ) );

        if( err != SUCCESS )
            return err;
    }
#else
    Q_UNUSED( adr )
#endif

    return 0;
}

/* ---------------------------------------------------------------- */
/* Edit ----------------------------------------------------------- */
/* ---------------------------------------------------------------- */

void IMROTbl::edit_defaultROI( tImroROIs vR ) const
{
    vR.clear();
    vR.push_back( IMRO_ROI( 0, 0, nAP() / _ncolhwr ) );
}


// - Boxes are whole- or half-shank width.
// - Boxes enclose all AP channels.
// - Canonical attributes all channels.
//
bool IMROTbl::edit_isCanonical( tImroROIs vR ) const
{
// Assess boxes

    int ne = 0;

    for( int ib = 0; ib < (int)vR.size(); ++ib ) {

        const IMRO_ROI  &B = vR[ib];
        int             w  = B.width( _ncolhwr );

        if( !(w == _ncolhwr || w == _ncolhwr/2) )
            return false;

        ne += B.area( _ncolhwr );
    }

    return ne == nAP() && edit_Attr_canonical();
}


void IMROTbl::edit_tbl2ROI( tImroROIs vR ) const
{
    ShankMap    M;
    toShankMap_hwr( M );
    edit_shankMap2ROI( vR, M, _ncolhwr );
}


void IMROTbl::edit_exclude( tImroSites vX, tconstImroROIs vR ) const
{
    vX.clear();

    for( int ib = 0, nb = (int)vR.size(); ib < nb; ++ib ) {

        const IMRO_ROI  &B = vR[ib];

        int c0 = B.c_0(),
            cL = B.c_lim( _ncolhwr );

        for( int r = B.r0; r < B.rLim; ++r ) {

            for( int c = c0; c < cL; ++c )
                edit_exclude_1( vX, IMRO_Site( B.s, c, r ) );
        }
    }

    std::sort( vX.begin(), vX.end() );
}


void IMROTbl::edit_ROI2Bits( QBitArray &b, tconstImroROIs vR ) const
{
    b.clear();
    b.resize( nAP() );

    for( int ib = 0, nb = (int)vR.size(); ib < nb; ++ib ) {

        const IMRO_ROI  &B = vR[ib];

        int c0 = B.c_0(),
            cL = B.c_lim( _ncolhwr );

        for( int r = B.r0; r < B.rLim; ++r ) {

            for( int c = c0; c < cL; ++c )
                b.setBit( edit_site2Chan( IMRO_Site( B.s, c, r ) ) );
        }
    }
}


// Scan up for ranges of consecutive like rows.
// Within range, scan across for contiguous 1s.
// That defines ROI boxes.
//
void IMROTbl::edit_shankMap2ROI( tImroROIs vR, ShankMap &M, int ncolhwr )
{
    vR.clear();

    std::sort( M.e.begin(), M.e.end() );    // s->r->c

    for( int ie = 0, ne = (int)M.e.size(); ie < ne; ) {

        // Start pat0 and box row-range
        ShankMapDesc    &B0     = M.e[ie++];
        quint32         pat0    = 1 << B0.c;
        int             nrow    = 1;

        // Complete pat0
        while( ie < ne ) {
            ShankMapDesc    E = M.e[ie];
            if( E.s == B0.s && E.r == B0.r ) {
                pat0 |= 1 << E.c;
                ++ie;
            }
            else
                break;
        }

        // ie not yet included

        // Extend consecutive row-range?

        while( ie < ne ) {

            // Consecutive row?
            ShankMapDesc    X0 = M.e[ie];
            int             ix = ie + 1;
            if( X0.s == B0.s && X0.r == B0.r + nrow ) {

                // Start new patX and extension row
                quint32 patX = 1 << X0.c;

                // Complete patX
                while( ix < ne ) {
                    ShankMapDesc    X = M.e[ix];
                    if( X.s == X0.s && X.r == X0.r ) {
                        patX |= 1 << X.c;
                        ++ix;
                    }
                    else
                        break;
                }

                // Successful extension?
                if( patX == pat0 ) {
                    ++nrow;
                    ie = ix;
                }
                else
                    break;
            }
            else
                break;
        }

        // End range extension

        // Split into boxes

        IMRO_ROI    roi( B0.s, B0.r, B0.r + nrow );

        // Note: c == nC kicks out last
        for( int c = 0; c <= ncolhwr; ++c ) {

            if( pat0 & (1 << c) ) {
                if( roi.c0 < 0 )
                    roi.c0 = c;
                roi.cLim = c;
            }
            else if( roi.c0 >= 0 ) {
                ++roi.cLim;
                vR.push_back( roi );
                roi.c0 = -1;
            }
        }
    }
}

/* ---------------------------------------------------------------- */
/* Allocate ------------------------------------------------------- */
/* ---------------------------------------------------------------- */

// How type value, per se, is consulted in the code:
// - CimCfg::ImProbeDat::setProbeType().
// - CimCfg::ImProbeDat::nHSDocks().
// - IMROTbl::default_imroLE().
// - CmdWorker::getStreamSN().
// - CimAcqImec::opto_XXX().
// - CimAcqImec::_xx_calibrateGain().
// - CimAcqImec::_xx_calibrateOpto().
// - IMROEditorLaunch().
// - Dev tab: Display in probe table.
// - IM tab: Copy probe.
//
// Return true if supported.
//
bool IMROTbl::pnToType( int &type, const QString &pn )
{
    bool    supp = false;

    type = -1;

// Old codes ---------------------------------
    if( pn.startsWith( "PRB_1_4" ) ||
        pn.startsWith( "PRB_1_2" ) ) {
        // PRB_1_4_0480_1 (Silicon cap)
        // PRB_1_4_0480_1_C (Metal cap)
        // PRB_1_2_0480_2
        type = 0;
        supp = true;
    }
    else if( pn.startsWith( "PRB2_1" ) ) {
        // PRB2_1_2_0640_0
        // NP 2.0 SS scrambled el 1280
        type = 21;
        supp = true;
    }
    else if( pn.startsWith( "PRB2_4" ) ) {
        // PRB2_4_2_0640_0
        // NP 2.0 MS el 1280
        type = 24;  // 2.0 MS
        supp = true;
    }
// New codes ---------------------------------
    else if( pn.startsWith( "NP" ) ) {

        switch( pn.mid( 2 ).toInt() ) {
            case 1000:  // PRB_1_4_0480_1 (Silicon cap)
            case 1001:  // PRB_1_4_0480_1_C (Metal cap)
            case 1010:  // Sapiens (NHP 10mm SOI 125 with Metal cap)
            case 1011:  // 1.0 NHP short wired (with GND wire and tip sharpened)
            case 1012:  // 1.0 NHP short biocompatible packaging (parylene coating), cap
            case 1013:  // 1.0 NHP short biocompatible packaging (parylene coating) sterilized, cap
            case 1014:  // 1.0 NHP short biocompatible packaging sterilized, cap
            case 1015:  // 1.0 NHP short linear, cap
            case 1016:  // 1.0 NHP short linear biocompatible packaging unsterilized, cap
            case 1017:  // 1.0 NHP short linear biocompatible packaging sterilized, cap
                type = 0;
                supp = true;
                break;
            case 1020:  // NHP phase 2 (active) 25 mm, SOI35 el 2496
            case 1021:  // NHP phase 2 (active) 25 mm, SOI60 el 2496
            case 1022:  // NHP phase 2 (active) 25 mm, SOI115 linear
                type = 1020;
                supp = true;
                break;
            case 1030:  // NHP phase 2 (active) 45 mm, SOI90 el 4416
            case 1031:  // NHP phase 2 (active) 45 mm, SOI125 el 4416
            case 1032:  // NHP phase 2 (active) 45 mm, SOI115 / 125 linear, cap
            case 1033:  // NHP phase 2 (active) 45 mm, SOI115 / 125 linear sterilized, cap
            case 1040:  // Neuropixels 1.0 NHP MAX long, tube underneath shank, linear, probe with silicon cap, 35 um shank thickness
            case 1041:  // Neuropixels 1.0 NHP MAX long, tube underneath shank, linear, probe with 1.0 metal cap, 35 um shank thickness
            case 1042:  // Neuropixels 1.0 NHP MAX long, tube underneath shank, linear, probe with 2.0 metal cap, 35 um shank thickness
            case 1050:  // Neuropixels 1.0 NHP MAX long, tube around shank, linear, probe with 1.0 metal cap
            case 1051:  // Neuropixels 1.0 NHP MAX long, tube around shank, linear, probe with 2.0 metal cap
                type = 1030;
                supp = true;
                break;
            case 1100:  // UHD phase 1 el 384
                type = 1100;
                supp = true;
                break;
            case 1110:  // UHD phase 2 el 6144
                type = 1110;
                supp = true;
                break;
            case 1120:  // UHD phase 3 (layout 2) 2x192 (4.5um pitch)
                type = 1120;
                supp = true;
                break;
            case 1121:  // UHD phase 3 (layout 1) 1x384 (3um pitch)
                type = 1121;
                supp = true;
                break;
            case 1122:  // UHD phase 3 (layout 3) 16x24 (3um pitch)
                type = 1122;
                supp = true;
                break;
            case 1123:  // UHD phase 3 (layout 4) 12x32 (4.5um pitch)
                type = 1123;
                supp = true;
                break;
            case 1200:  // NHP 128 channel analog 25mm
            case 1210:  // NHP 128 channel analog 45mm
            case 1221:  // Custom layout
                type = 1200;
                supp = true;
                break;
            case 1300:  // Optopix phase1
            case 1400:  // Opto-II pre-Alpha
                type = 1300;
                supp = true;
                break;
            case 2000:  // NP 2.0 SS scrambled el 1280
                type = 21;
                supp = true;
                break;
            case 2003:  // Neuropixels 2.0 single shank probe
            case 2004:  // Neuropixels 2.0 single shank probe with cap
            case 2005:  // Neuropixels 2.0 single shank NHP short linear probe with cap
            case 2006:  // Neuropixels 2.0 single shank NHP short staggered sterilized, cap
                type = 2003;
                supp = true;
                break;
            case 2010:  // NP 2.0 MS el 1280
                type = 24;
                supp = true;
                break;
            case 2013:  // Neuropixels 2.0 multishank probe
            case 2014:  // Neuropixels 2.0 multishank probe with cap
                type = 2013;
                supp = true;
                break;
            case 2020:  // Neuropixels 2.0 multi shank probe quad base (Ph 2C)
            case 2021:  // Neuropixels 2.0 multi shank probe quad base with cap (Ph 2C)
                type = 2020;
                supp = true;
                break;
            case 2022:  // Neuropixels 2.0 multi shank probe quad base NHP with cap (Ph 2C), cabling, sharpened, sterile packaging
                type = 2022;
                supp = true;
                break;
            case 3000:  // Passive NP3 probe
                type = 1200;
                supp = true;
                break;
            case 3010:  // Neuropixels NP3 phase1B single shank silicon cap
            case 3011:  // Neuropixels NP3 phase1B single shank metal cap
                type = 3010;
                supp = true;
                break;
            case 3020:  // Neuropixels NP3 phase1B multishank silicon cap
            case 3021:  // Neuropixels NP3 phase1B multishank metal cap
                type = 3020;
                supp = true;
                break;
            case 3022:  // Neuropixels NP3 pre-alpha multishank silicon cap
                type = 3022;
                supp = true;
                break;
            default:
                break;
        }
    }

    return supp;
}


IMROTbl* IMROTbl::alloc( const QString &pn )
{
// Old codes ---------------------------------
    if( pn.startsWith( "PRB_1_4" ) ||
        pn.startsWith( "PRB_1_2" ) ) {
        // PRB_1_4_0480_1 (Silicon cap)
        // PRB_1_4_0480_1_C (Metal cap)
        // PRB_1_2_0480_2
        return new IMROTbl_T0( pn );
    }
    else if( pn.startsWith( "PRB2_1" ) ) {
        // PRB2_1_2_0640_0
        // NP 2.0 SS scrambled el 1280
        return new IMROTbl_T21( pn );
    }
    else if( pn.startsWith( "PRB2_4" ) ) {
        // PRB2_4_2_0640_0
        // NP 2.0 MS el 1280
        return new IMROTbl_T24( pn );
    }
// New codes ---------------------------------
    else if( pn.startsWith( "NP" ) ) {

        switch( pn.mid( 2 ).toInt() ) {
            case 1000:  // PRB_1_4_0480_1 (Silicon cap)
            case 1001:  // PRB_1_4_0480_1_C (Metal cap)
            case 1010:  // Sapiens (NHP 10mm SOI 125 with Metal cap)
            case 1011:  // 1.0 NHP short wired (with GND wire and tip sharpened)
            case 1012:  // 1.0 NHP short biocompatible packaging (parylene coating), cap
            case 1013:  // 1.0 NHP short biocompatible packaging (parylene coating) sterilized, cap
            case 1014:  // 1.0 NHP short biocompatible packaging sterilized, cap
            case 1015:  // 1.0 NHP short linear, cap
            case 1016:  // 1.0 NHP short linear biocompatible packaging unsterilized, cap
            case 1017:  // 1.0 NHP short linear biocompatible packaging sterilized, cap
                return new IMROTbl_T0( pn );
            case 1020:  // NHP phase 2 (active) 25 mm, SOI35 el 2496
            case 1021:  // NHP phase 2 (active) 25 mm, SOI60 el 2496
            case 1022:  // NHP phase 2 (active) 25 mm, SOI115 linear
                return new IMROTbl_T1020( pn );
            case 1030:  // NHP phase 2 (active) 45 mm, SOI90 el 4416
            case 1031:  // NHP phase 2 (active) 45 mm, SOI125 el 4416
            case 1032:  // NHP phase 2 (active) 45 mm, SOI115 / 125 linear, cap
            case 1033:  // NHP phase 2 (active) 45 mm, SOI115 / 125 linear sterilized, cap
            case 1040:  // Neuropixels 1.0 NHP MAX long, tube underneath shank, linear, probe with silicon cap, 35 um shank thickness
            case 1041:  // Neuropixels 1.0 NHP MAX long, tube underneath shank, linear, probe with 1.0 metal cap, 35 um shank thickness
            case 1042:  // Neuropixels 1.0 NHP MAX long, tube underneath shank, linear, probe with 2.0 metal cap, 35 um shank thickness
            case 1050:  // Neuropixels 1.0 NHP MAX long, tube around shank, linear, probe with 1.0 metal cap
            case 1051:  // Neuropixels 1.0 NHP MAX long, tube around shank, linear, probe with 2.0 metal cap
                return new IMROTbl_T1030( pn );
            case 1100:  // UHD phase 1 el 384
                return new IMROTbl_T1100( pn );
            case 1110:  // UHD phase 2 el 6144
                return new IMROTbl_T1110( pn );
            case 1120:  // UHD phase 3 (layout 2) 2x192 (4.5um pitch)
                return new IMROTbl_T1120( pn );
            case 1121:  // UHD phase 3 (layout 1) 1x384 (3um pitch)
                return new IMROTbl_T1121( pn );
            case 1122:  // UHD phase 3 (layout 3) 16x24 (3um pitch)
                return new IMROTbl_T1122( pn );
            case 1123:  // UHD phase 3 (layout 4) 12x32 (4.5um pitch)
                return new IMROTbl_T1123( pn );
            case 1200:  // NHP 128 channel analog 25mm
            case 1210:  // NHP 128 channel analog 45mm
            case 3000:  // Passive NP3 probe
                return new IMROTbl_T1200( pn );
            case 1221:  // Custom layout
                return new IMROTbl_T1221( pn );
            case 1300:  // Optopix phase1
            case 1400:  // Opto-II pre-Alpha
                return new IMROTbl_T1300( pn );
            case 2000:  // NP 2.0 SS scrambled el 1280
                return new IMROTbl_T21( pn );
            case 2003:  // Neuropixels 2.0 single shank probe
            case 2004:  // Neuropixels 2.0 single shank probe with cap
            case 2005:  // Neuropixels 2.0 single shank NHP short linear probe with cap
            case 2006:  // Neuropixels 2.0 single shank NHP short staggered sterilized, cap
                return new IMROTbl_T2003( pn );
            case 2010:  // NP 2.0 MS el 1280
                return new IMROTbl_T24( pn );
            case 2013:  // Neuropixels 2.0 multishank probe
            case 2014:  // Neuropixels 2.0 multishank probe with cap
                return new IMROTbl_T2013( pn );
            case 2020:  // Neuropixels 2.0 multi shank probe quad base (Ph 2C)
            case 2021:  // Neuropixels 2.0 multi shank probe quad base with cap (Ph 2C)
                return new IMROTbl_T2020( pn );
            case 2022:  // Neuropixels 2.0 multi shank probe quad base NHP with cap (Ph 2C), cabling, sharpened, sterile packaging
                return new IMROTbl_T2022( pn );
            case 3010:  // Neuropixels NP3 phase1B single shank silicon cap
            case 3011:  // Neuropixels NP3 phase1B single shank metal cap
                return new IMROTbl_T3010( pn );
            case 3020:  // Neuropixels NP3 phase1B multishank silicon cap
            case 3021:  // Neuropixels NP3 phase1B multishank metal cap
                return new IMROTbl_T3020( pn );
            case 3022:  // Neuropixels NP3 pre-alpha multishank silicon cap
                return new IMROTbl_T3022( pn );
            default:
                return 0;
        }
    }
    else if( pn == "Probe3A" )
        return new IMROTbl_T3A( pn );

    return 0;
}


QString IMROTbl::default_imroLE( int type )
{
    switch( type ) {
        case 21:
        case 2003:
        case 2020:
        case 2022:
        case 3010:  return "*Default (bank 0, ref ext)";
        case 24:
        case 2013:  return "*Default (shnk 0, bank 0, ref ext)";
        case 3020:
        case 3022:  return "*Default (shnk 0+1, bank 0, ref ext)";
        case -3:    return "*Default (bank 0, ref ext, gain 500/250)";
        default:    return "*Default (bank 0, ref ext, gain 500/250, flt on)";
    }
}


int IMROTbl::bscpnToTech( const QString &pn )
{
    if( pn == "sim" )
        return t_tech_sim;
    else if( pn == "NPOPTO_BS_00" || pn.isEmpty() || pn == "" || pn == "<empty>" )
        return t_tech_opto_p1;
    else if( pn == "NPNXT_QBSC_01" )
        return t_tech_np3_pa;

    return t_tech_std;  // "NP2_QBSC_00", OneBox
}


// Headstages: phase 3B2 and later
//
// NP2_HS_30        // 1.0
// NPNH_HS_30       // 128-channel
// NPNH_HS_31       // 128-channel
//
// NPM_HS_01        // precommercial 2.0
// NPM_HS_30        // precommercial 2.0
// NPM_HS_31        //    commercial 2.0
// NPM_HS_32        // quad-base primary
// NPM_HS_32_ext    // quad-base extension
// NPM_HSTC_ext     // quad-base extension (deprecated)
//
// OPTO_HS_00       // OPTO-1
//
// NPNXT_HS_03      // NP3 pre-pre-alpha (2-dock, OBX-only)
// NPNXT_HS_04      // NP3 pre-alpha (1-dock, PXI-only)
//
int IMROTbl::hspnToTech( const QString &pn )
{
    if( pn == "sim" )
        return t_tech_sim;
    else if( pn == "NPM_HS_32" || pn == "NPM_HS_32_ext" || pn == "NPM_HSTC_ext" )
        return t_tech_qb;
    else if( pn == "OPTO_HS_00" )
        return t_tech_opto_p1;
    else if( pn == "NPNXT_HS_03" )
        return t_tech_np3_ppa;
    else if( pn == "NPNXT_HS_04" )
        return t_tech_np3_pa;

    return t_tech_std;
}


int IMROTbl::prbpnToTech( const QString &pn )
{
    IMROTbl *R      = alloc( pn );
    int     tech    = t_tech_std;

    if( R ) {
        tech = R->probeTech();
        delete R;
    }

    return tech;
}


QString IMROTbl::strTech( int tech )
{
    switch( tech ) {
        case t_tech_sim:        return "sim";
        case t_tech_std:        return "std";
        case t_tech_qb:         return "qb";
        case t_tech_opto_p1:    return "opto";
        case t_tech_np3_ppa:
        case t_tech_np3_pa:     return "np3";
        default:                return "unknown";
    }
}


// t_tech_opto_p1:
// - type 1300
// - Originally only NP1300
// - NP1400 functionally same as NP1300
// - NP1400, NP1300 use same HS
// - NP1400 requires newer OPTO firmware, but...
// - That new firmware also handles NP1300
// - So both remain opto_p1
//
// t_tech_np3_ppa:
// - type 3010, 3020
// - OneBox-only
// - API 4.0.0, 4.0.2
// - Only {Janelia, JHU}
//
// t_tech_np3_pa:
// - type 3022
// - PXI-only
// - API 4.1.0 - 4.1.3
// - Only {Janelia, JHU, Princeton}
//
void IMROTbl::bscReqVers( QString &bsreq, QString &bscreq, int bsctech )
{
    switch( bsctech ) {
        case t_tech_std:
            bsreq  = VERS_PXI_STD_BS;
            bscreq = VERS_PXI_STD_BSC;
            break;
        case t_tech_opto_p1:
            bsreq  = VERS_PXI_OPTO_P1_BS;
            bscreq = VERS_PXI_OPTO_P1_BSC;
            break;
        case t_tech_np3_pa:
            bsreq  = VERS_PXI_NP3_PA_BS;
            bscreq = VERS_PXI_NP3_PA_BSC;
            break;
        default:
            return;
    }
}


void IMROTbl::bscCheckTech(
    QStringList     &bs_bsc,
    const QString   &bsfw,
    const QString   &bscfw,
    int             bsctech,
    int             slot )
{
#ifdef HAVE_IMEC
    if( bsctech == t_tech_sim )
        return;

    QString bsreq,
            bscreq;

    bscReqVers( bsreq, bscreq, bsctech );

    if( bsfw != bsreq ) {
        bs_bsc.append(
            QString("   - BS(slot %1) Has: %2 Requires: %3")
            .arg( slot ).arg( bsfw ).arg( bsreq ) );
    }

    if( bscfw != bscreq ) {
        bs_bsc.append(
            QString("   - BSC(slot %1) Has: %2 Requires: %3")
            .arg( slot ).arg( bscfw ).arg( bscreq ) );
    }

#else
    Q_UNUSED( bs_bsc )
    Q_UNUSED( bsfw )
    Q_UNUSED( bscfw )
    Q_UNUSED( bsctech )
    Q_UNUSED( slot )
#endif
}


QString IMROTbl::hsCompatTech(
    int             hstech,
    int             bsctech,
    const PAddr&    adr )
{
    QString msg;

    if( bsctech == t_tech_sim )
        ;
    else if( hstech == t_tech_std )
        ;
    else if( hstech != bsctech ) {

        if( hstech == t_tech_qb ) {
            if( bsctech != t_tech_std ) {
                msg = QString(
                "Quad headstage(%1) can only run in a STD PXI module.")
                .arg( adr.tx_sp() );
            }
        }
        else if( hstech == t_tech_opto_p1 ) {
            msg = QString(
            "OPTO_P1 headstage(%1) can only run in an OPTO_P1 PXI module.")
            .arg( adr.tx_sp() );
        }
        else if( hstech == t_tech_np3_ppa ) {
            if( bsctech != t_tech_std ) {
                msg = QString(
                "NP3-PPA headstage(%1) can only run in OneBox.")
                .arg( adr.tx_sp() );
            }
        }
        else {  // t_tech_np3_pa
            msg = QString(
            "NP3-PA headstage(%1) can only run in NP3-PA PXI module.")
            .arg( adr.tx_sp() );
        }
    }

    return msg;
}


QString IMROTbl::prbCompatTech(
    int             prbtech,
    int             bsctech,
    const PAddr&    adr )
{
    QString msg;

    if( prbtech == t_tech_sim || bsctech == t_tech_sim )
        ;
    else if( prbtech == t_tech_std )
        ;
    else if( prbtech != bsctech ) {

        if( prbtech == t_tech_qb ) {
            if( bsctech != t_tech_std ) {
                msg = QString(
                "Quad probe(%1) can only run in a STD PXI module.")
                .arg( adr.tx_spd() );
            }
        }
        else if( prbtech == t_tech_opto_p1 ) {
            msg = QString(
            "OPTO_P1 probe(%1) can only run in an OPTO_P1 PXI module.")
            .arg( adr.tx_spd() );
        }
        else if( prbtech == t_tech_np3_ppa ) {
            if( bsctech != t_tech_std ) {
                msg = QString(
                "NP3-PPA probe(%1) can only run in OneBox.")
                .arg( adr.tx_spd() );
            }
        }
        else {  // t_tech_np3_pa
            msg = QString(
            "NP3-PA probe(%1) can only run in NP3-PA PXI module.")
            .arg( adr.tx_spd() );
        }
    }

    return msg;
}


