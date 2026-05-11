#ifndef CWORKER_SERVER_PROCESSCOMMBUF_H
#define CWORKER_SERVER_PROCESSCOMMBUF_H

#include <QObject>
#include <QThread>
#include <QTimer>
#include "comm_protocol.h"
#include "cqueue.h"

class CWorker_Server_ProcessCommbuf : public QObject
{
    Q_OBJECT
public:
    CWorker_Server_ProcessCommbuf(CQueue* queue);
    ~CWorker_Server_ProcessCommbuf();

signals:
    void RecvData(const STC_COMM_HDLC_RECV recvData);

public slots:
    void onStartProcessCommbuf();
    void onStopProcessCommbuf();
    void onTimer_ProcessCommbuf();

private:     // member
    CQueue* m_Queue;

    uint8_t m_TempBuf[MAXBUFSIZE]; // Temp Data array
    uint8_t m_ByteStuffingBuf[MAXBUFSIZE]; // ByteStuffingBuf Data array

    STC_COMM_HDLC_RECV m_STC_Comm_RecvData;

    QTimer *m_pTimer_ProcessCommbuf;

public:     // methods
    void Init();
    void ProcessCommbuf();
    uint16_t CalCRC(UINT8 *cBuf, UINT16 nLen, UINT16 nSeed);

};

#endif // CWORKER_SERVER_PROCESSCOMMBUF_H
