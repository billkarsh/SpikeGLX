
#include "ui_RasEventEditor.h"

#include "RasEventEditor.h"
#include "DAQ.h"

#include <QMessageBox>




RasEventEditor::RasEventEditor( QWidget *parent, SVGrafsM *gr, const DAQ::Params &p )
    :   DlgEditor(parent), p(p), gr(gr), reUI(0)
{
    setWindowFlags( Qt::Popup );

    reUI = new Ui::RasEventEditor;
    reUI->setupUi( this );

    UIN.ui1[0].GB   = reUI->C0GB;
    UIN.ui1[1].GB   = reUI->C1GB;

    UIN.ui1[0].streamCB = reUI->stream0CB;
    UIN.ui1[1].streamCB = reUI->stream1CB;

    UIN.ui1[0].analogCB = reUI->analog0CB;
    UIN.ui1[1].analogCB = reUI->analog1CB;

    UIN.ui1[0].chanSB   = reUI->chan0SB;
    UIN.ui1[1].chanSB   = reUI->chan1SB;

    UIN.ui1[0].TLbl = reUI->thresh0Lbl;
    UIN.ui1[1].TLbl = reUI->thresh1Lbl;

    UIN.ui1[0].TSB  = reUI->T0SB;
    UIN.ui1[1].TSB  = reUI->T1SB;

    for( int i = 0; i < 2; ++i )
        p.streamCB_fillRuntime( UIN.ui1[i].streamCB );

    UIN.minSecsSB = reUI->widthSB;
    UIN.inarowSB  = reUI->inarowSB;

    gr->getTTLClr( T );
    UIN.toDlg( T, p );

    connect( UIN.ui1[0].GB, &QGroupBox::clicked, this, [this]() {
        UIN.ui1[0].analogCBChanged( T.clr[0], false );
    });

    connect( UIN.ui1[1].GB, &QGroupBox::clicked, this, [this]() {
        UIN.ui1[1].analogCBChanged( T.clr[1], false );
    });

    connect( UIN.ui1[0].analogCB, &QComboBox::currentIndexChanged, this, [this]() {
        UIN.ui1[0].analogCBChanged( T.clr[0], true );
    });

    connect( UIN.ui1[1].analogCB, &QComboBox::currentIndexChanged, this, [this]() {
        UIN.ui1[1].analogCBChanged( T.clr[1], true );
    });

    connect( reUI->doneBut, &QPushButton::clicked, this, [this]() {
        UIN.fromDlg( T );
        if( isTTLValid() ) {
            this->gr->setTTLClr( T );
            emit finished();
        }
    });
}


RasEventEditor::~RasEventEditor()
{
    if( reUI ) {
        delete reUI;
        reUI = 0;
    }
}


void RasEventEditor::init()
{
    show();
}


bool RasEventEditor::isTTLValid()
{
    QString err,
            clr[2] = {"Red", "Blue"};

    for( int i = 0; i < 2; ++i ) {

        QString E;

        if( !T.clr[i].valid( E, clr[i], p ) ) {

            UIN.ui1[i].GB->setChecked( false );

            if( err.isEmpty() )
                err = E;
            else {
                err.append( "\n" );
                err.append( E );
            }
        }
    }

    if( !err.isEmpty() ) {
        QMessageBox::warning( this, "TTL Trigger Error(s)", err );
        return false;
    }

    return true;
}


