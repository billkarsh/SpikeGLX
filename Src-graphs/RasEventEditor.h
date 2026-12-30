#ifndef RASEVENTEDITOR_H
#define RASEVENTEDITOR_H

#include "SVGrafsM.h"
#include "ToolBut.h"

namespace Ui {
class RasEventEditor;
}

/* ---------------------------------------------------------------- */
/* Types ---------------------------------------------------------- */
/* ---------------------------------------------------------------- */

class RasEventEditor : public DlgEditor {
    Q_OBJECT
private:
    const DAQ::Params   &p;
    SVGrafsM            *gr;
    Ui::RasEventEditor  *reUI;
    TTLClrUIN           UIN{2};
    TTLClrValN          T;
public:
    RasEventEditor( QWidget *parent, SVGrafsM *gr, const DAQ::Params &p );
    virtual ~RasEventEditor();
public slots:
    virtual void init();
private:
    bool isTTLValid();
};

#endif  // RASEVENTEDITOR_H


