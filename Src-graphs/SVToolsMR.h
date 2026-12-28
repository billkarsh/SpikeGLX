#ifndef SVTOOLSMR_H
#define SVTOOLSMR_H

#include "SVToolsM.h"

/* ---------------------------------------------------------------- */
/* SVToolsMR ------------------------------------------------------ */
/* ---------------------------------------------------------------- */

// Toolbar for SViewM:
//
// Sel Clr Max [secs^] [BL^] -<S> [T^] [N^] [P^]
//
class SVToolsMR : public SVToolsM
{
    Q_OBJECT

public:
    SVToolsMR( SVGrafsM *gr ) : SVToolsM(gr)    {}
    virtual void init();

    virtual void setSelName( const QString &name );
    virtual void update();
};

#endif  // SVTOOLSMR_H


