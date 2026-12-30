
#include "TSpikeSettings.h"

#include <QSettings>


/* ---------------------------------------------------------------- */
/* TSpikeSettings ------------------------------------------------- */
/* ---------------------------------------------------------------- */

void TSpikeSettings::loadSettings( QSettings &S, const QString &grp )
{
    S.beginGroup( grp );
    nFixT   = S.value( "nFixT", 75 ).toInt();
    pFixT   = S.value( "pFixT", 75 ).toInt();
    nMax    = S.value( "nMax", 500 ).toInt();
    pMax    = S.value( "pMax", 500 ).toInt();
    nDo     = S.value( "nDo", true ).toBool();
    pDo     = S.value( "pDo", false ).toBool();
    nFix    = S.value( "nFix", true ).toBool();
    pFix    = S.value( "pFix", true ).toBool();
    S.endGroup();
}


void TSpikeSettings::saveSettings( QSettings &S, const QString &grp ) const
{
    S.beginGroup( grp );
    S.setValue( "nFixT", nFixT );
    S.setValue( "pFixT", pFixT );
    S.setValue( "nMax", nMax );
    S.setValue( "pMax", pMax );
    S.setValue( "nDo", nDo );
    S.setValue( "pDo", pDo );
    S.setValue( "nFix", nFix );
    S.setValue( "pFix", pFix );
    S.endGroup();
}


