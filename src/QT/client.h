#ifndef Client_H
#define Client_H

#include <QObject>
#include <QtNetwork/QTcpSocket>
#include <QFile>
#include <QFileInfo>
#include <QFileDialog>
#include "comm_protocol.h"
#include "define_public.h"

class Server;
class Client : public QObject
{
    Q_OBJECT

public:
    explicit Client(Server *parent, QTcpSocket *socket, quint32 m_clientID);
    ~Client();

signals:
    void deleteClient(Client *Client);
    void updateFileInfo(quint32 clientID, const QFileInfo &fileinfo);
    void updateProgress(quint32 clientID, quint32 total, quint32 count);
    void updateState(quint32 clientID, quint16 state);
    void readDataFromClient(QByteArray data);

public slots:
    void onReadyRead();
    void onReadDataFromClient(QByteArray data);
    void onDisconnected();
    void onRecvDataFromClient(const STC_COMM_HDLC_RECV recvData);
    void onTimerHeartBeat();

private:
    Server *m_parent;
    QTcpSocket *m_socket;
    quint32 m_clientID;

    // Communication
    STC_COMM_HDLC_RECV m_STC_Comm_RecvData;
    STC_COMM_HDLC_SEND m_STC_Comm_SendData;
    STC_FILE_INFO m_STC_File_Info;  // recv, send
    STC_FILE_BUF m_STC_File_Buf;    // recv, send
    STC_FILE_ACK m_STC_File_Ack;    // recv, send

    // Update, Download
    QFile m_fp_Transfer;
    QDataStream m_datastreamTransfer;
    //quint8 m_SendBuf[FILE_BUF_LEN];
    qint32 m_iOutBufferSize;
    quint32 m_iTotal_Progressbar;
    quint32 m_iCount_Progressbar;
    quint32 m_iTotal_FilePage;
    bool m_bCheck_StopTransfer;
    quint8 m_ftpMode;

    // HeartBeat
    quint16 m_CntTimeout_HeartBeat;
    std::shared_ptr<QTimer> m_pTimer_HeartBeat;

public:
    void Init();
    int SendCmdToClient(quint8 cmd);
    Q_INVOKABLE void SystemVersionUpdate(uint8_t cmd);
    Q_INVOKABLE void SystemDataDownload(uint8_t cmd);
    Q_INVOKABLE void OpenFile(const QFileInfo &fileinfo, int ftpMode);
    Q_INVOKABLE void CloseFile();
    Q_INVOKABLE void StartUpdate(quint8 updateTarget);
    Q_INVOKABLE void StartDownload(quint8 updateTarget);
    Q_INVOKABLE void StopUpdate(bool flag);
    Q_INVOKABLE void StopDownload(bool flag);
    void FinishUpdate();
    void FinishDownload();
    void SendBufferToClient();
    void RecvBufferFromClient();
    void ByteStuffing_Frame_MOSI(STC_COMM_HDLC_SEND* SendData, uint8_t* frame, uint16_t* index_frame, uint16_t size);
    uint16_t CalCRC(UINT8 *cBuf, UINT16 nLen, UINT16 nSeed);

    // getter, setter
    quint32 getClientID();
    QString getClientIP();
    quint16 getClientPort();
};

#endif // Client_H
