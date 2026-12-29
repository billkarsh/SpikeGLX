#ifndef TTLCLR_H
#define TTLCLR_H

#include <QString>

namespace DAQ {
struct Params;
}

class QSettings;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QGroupBox;
class QSpinBox;

/* ---------------------------------------------------------------- */
/* Types ---------------------------------------------------------- */
/* ---------------------------------------------------------------- */

struct TTLClrVal1
{
    double      T;
    QString     stream;
    int         chan,
                bit;
    bool        isAnalog,
                isOn;

private:
    bool validIm(
        QString             &err,
        const QString       &clr,
        const DAQ::Params   &p );
    bool validOb(
        QString             &err,
        const QString       &clr,
        const DAQ::Params   &p );
    bool validNi(
        QString             &err,
        const QString       &clr,
        const DAQ::Params   &p );

public:
    bool valid(
        QString             &err,
        const QString       &clr,
        const DAQ::Params   &p );
    void loadSettings( QSettings &S, const QString &grp, const DAQ::Params &p );
    void saveSettings( QSettings &S, const QString &grp ) const;
};

struct TTLClrValN {
    std::vector<TTLClrVal1> clr;
    double                  minSecs;
    int                     inarow;

    TTLClrValN() = default;
    TTLClrValN( int nclr ) : clr( nclr ) {}
    void loadSettings( QSettings &S, const QString &grpkey, const DAQ::Params &p );
    void saveSettings( QSettings &S, const QString &grpket ) const;
};

struct TTLClrUI1 {
    QGroupBox       *GB;
    QComboBox       *streamCB;
    QComboBox       *analogCB;
    QSpinBox        *chanSB;
    QLabel          *TLbl;
    QDoubleSpinBox  *TSB;

    void analogCBChanged( TTLClrVal1 &C, bool anlgCBChanged );
};

struct TTLClrUIN {
    std::vector<TTLClrUI1>  ui1;
    QDoubleSpinBox          *minSecsSB;
    QSpinBox                *inarowSB;

    TTLClrUIN() = default;
    TTLClrUIN( int nclr ) : ui1( nclr ) {}
    void toDlg( TTLClrValN &from, const DAQ::Params &p );
    void fromDlg( TTLClrValN &to );
};

#endif  // TTLCLR_H


