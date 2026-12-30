#ifndef SVTOOLSMR_H
#define SVTOOLSMR_H

#include "SVToolsM.h"

namespace DAQ {
struct Params;
}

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
private:
    const DAQ::Params   &p;
public:
    SVToolsMR( SVGrafsM *gr, const DAQ::Params &p ) : SVToolsM(gr), p(p)    {}
    virtual void init();

    virtual void setSelName( const QString &name );
    virtual void update();
};

#endif  // SVTOOLSMR_H


