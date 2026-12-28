#ifndef TSPIKEEDITOR_H
#define TSPIKEEDITOR_H

#include "SVGrafsM.h"
#include "ToolBut.h"

namespace Ui {
class TSpikeEditor;
}

/* ---------------------------------------------------------------- */
/* Types ---------------------------------------------------------- */
/* ---------------------------------------------------------------- */

class TSpikeEditor : public DlgEditor {
    Q_OBJECT
private:
    SVGrafsM            *gr;
    Ui::TSpikeEditor    *tsUI;
    TSpikeSettings      T;
public:
    TSpikeEditor( QWidget *parent, SVGrafsM *gr );
    virtual ~TSpikeEditor();
public slots:
    virtual void init();
};

#endif  // TSPIKEEDITOR_H


