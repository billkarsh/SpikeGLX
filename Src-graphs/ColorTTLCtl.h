#ifndef COLORTTLCTL_H
#define COLORTTLCTL_H

#include "SGLTypes.h"
#include "Sync.h"
#include "TTLClr.h"

#include <QObject>
#include <QMutex>

namespace Ui {
class ColorTTLDialog;
}

class MGraphX;

class QDialog;

/* ---------------------------------------------------------------- */
/* Types ---------------------------------------------------------- */
/* ---------------------------------------------------------------- */

class ColorTTLCtl : public QObject
{
    Q_OBJECT

private:
    struct Stream : public SyncStream {
        MGraphX *X;

        Stream() : SyncStream(), X(0)   {}
        void init( MGraphX *X, const AIQ *Q, int js, int ip, const DAQ::Params &p )
            {this->X = X; SyncStream::init( Q, js, ip, p );}
    };

private:
    const DAQ::Params   &p;
    QDialog             *dlg;
    Ui::ColorTTLDialog  *cttlUI;
    Stream              A,
                        B;
    TTLClrUIN           UIN{4};
    TTLClrValN          wkSet{4},
                        uiSet{4};
    mutable QMutex      setMtx;
    int                 state[4];   // {0,1}=seek{high,low}

public:
    ColorTTLCtl( QObject *parent, const DAQ::Params &p );
    virtual ~ColorTTLCtl();

    void setClients(
        int         jsa,
        int         ipa,
        const AIQ   *Qa,
        MGraphX     *Xa,
        int         jsb,
        int         ipb,
        const AIQ   *Qb,
        MGraphX     *Xb );

    bool valid( QString &err );

    void showDialog();

    void scanBlock(
        const MGraphX   *X,
        const vec_i16   &data,
        quint64         headCt,
        int             nC,
        int             js,
        int             ip );

private slots:
    void C0GBClicked();
    void C1GBClicked();
    void C2GBClicked();
    void C3GBClicked();
    void ana0CBChanged();
    void ana1CBChanged();
    void ana2CBChanged();
    void ana3CBChanged();
    void helpBut();
    void okBut();

private:
    void loadSettings();
    void saveSettings() const;

    void resetState();

    int eventsScanningThisStream(
        const MGraphX       *X,
        std::vector<int>    &clr,
        int                 js,
        int                 ip ) const;

    bool getChan(
        int     &chan,
        int     &bit,
        int     &thresh,
        int     clr,
        int     js,
        int     ip ) const;

    bool findRisingEdge(
        int         &outCt,
        const short *data,
        int         ntpts,
        int         offset,
        int         nchans,
        int         chan,
        qint16      T ) const;

    bool findBitRisingEdge(
        int         &outCt,
        const short *data,
        int         ntpts,
        int         offset,
        int         nchans,
        int         chan,
        int         bit ) const;

    bool findFallingEdge(
        int         &outCt,
        const short *data,
        int         ntpts,
        int         offset,
        int         nchans,
        int         chan,
        qint16      T ) const;

    bool findBitFallingEdge(
        int         &outCt,
        const short *data,
        int         ntpts,
        int         offset,
        int         nchans,
        int         chan,
        int         bit ) const;

    void processEvents(
        const vec_i16       &data,
        quint64             headCt,
        int                 nC,
        std::vector<int>    &vClr,
        int                 js,
        int                 ip );
};

#endif  // COLORTTLCTL_H


