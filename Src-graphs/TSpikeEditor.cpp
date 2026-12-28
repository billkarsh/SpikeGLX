
#include "ui_TSpikeEditor.h"

#include "TSpikeEditor.h"

#include <QButtonGroup>




TSpikeEditor::TSpikeEditor( QWidget *parent, SVGrafsM *gr )
    :   DlgEditor(parent), gr(gr), tsUI(0)
{
    setWindowFlags( Qt::Popup );

    tsUI = new Ui::TSpikeEditor;
    tsUI->setupUi( this );

    gr->getTspike( T );
    tsUI->nFixT->setValue( T.nFixT );
    tsUI->pFixT->setValue( T.pFixT );
    tsUI->negGB->setChecked( T.nDo );
    tsUI->posGB->setChecked( T.pDo );
    tsUI->nFixRadio->setChecked( T.nFix );
    tsUI->pFixRadio->setChecked( T.pFix );

    QButtonGroup    *bg;

    bg = new QButtonGroup( this );
    bg->addButton( tsUI->nFixRadio );

    bg = new QButtonGroup( this );
    bg->addButton( tsUI->pFixRadio );

    connect( tsUI->negGB, &QGroupBox::clicked, this, [this]() {
        T.nDo = tsUI->negGB->isChecked();
        this->gr->setTspike( T );
    });

    connect( tsUI->posGB, &QGroupBox::clicked, this, [this]() {
        T.pDo = tsUI->posGB->isChecked();
        this->gr->setTspike( T );
    });

    // connect( tsUI->nFixRadio, &QRadioButton::clicked, this, [this]() {
    //     bool fixed = tsUI->nFixRadio->isChecked();
    //     tsUI->nFixT->setEnabled( fixed );
    // });

    // connect( tsUI->pFixRadio, &QRadioButton::clicked, this, [this]() {
    //     bool fixed = tsUI->pFixRadio->isChecked();
    //     tsUI->pFixT->setEnabled( fixed );
    // });

    connect( tsUI->nFixT, &QSpinBox::valueChanged, this, [this]() {
        T.nFixT = tsUI->nFixT->value();
        this->gr->setTspike( T );
    });

    connect( tsUI->pFixT, &QSpinBox::valueChanged, this, [this]() {
        T.pFixT = tsUI->pFixT->value();
        this->gr->setTspike( T );
    });

    connect( tsUI->doneBut, &QPushButton::clicked, this, [this]() {
        emit finished();
    });
}


TSpikeEditor::~TSpikeEditor()
{
    if( tsUI ) {
        delete tsUI;
        tsUI = 0;
    }
}


void TSpikeEditor::init()
{
    show();
}


