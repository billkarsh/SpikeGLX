#ifndef RASSTATS_H
#define RASSTATS_H

#include <qglobal.h>

/* ---------------------------------------------------------------- */
/* Types ---------------------------------------------------------- */
/* ---------------------------------------------------------------- */

class RasStats
{
public:
    int pmax,
        pmin,
        nmax,
        nmin;

public:
    RasStats()                  {clear();}
    void clear()                {nmax = pmax = 0; nmin = -(pmin = 32768);}
    inline void addp( int val )
        {pmax=qMax(pmax,val); pmin=qMin(pmin,val);}
    inline void addn( int val )
        {nmax=qMin(nmax,val); nmin=qMax(nmin,val);}
};

#endif  // RASSTATS_H


