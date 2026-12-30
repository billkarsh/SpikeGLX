#ifndef TSPIKESETTINGS_H
#define TSPIKESETTINGS_H

class QSettings;
class QString;

/* ---------------------------------------------------------------- */
/* Types ---------------------------------------------------------- */
/* ---------------------------------------------------------------- */

struct TSpikeSettings {
    int     nFixT,
            pFixT,
            nMax,
            pMax;
    bool    nDo,
            pDo,
            nFix,
            pFix;

    void loadSettings( QSettings &S, const QString &grp );
    void saveSettings( QSettings &S, const QString &grp ) const;
};

#endif  // TSPIKESETTINGS_H


