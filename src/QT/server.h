#ifndef SERVER_H
#define SERVER_H

#include <QObject>
#include <QThread>
#include <QtNetwork/QTcpServer>
#include <QtNetwork/QNetworkInterface>
#include <QSet>
#include <QHash>
#include <QFileInfo>

#include "cworker_server_processcommbuf.h"
#include "cqueue.h"
#include "define_public.h"

class RUM;
class Client;
class Server : public QObject
{
    Q_OBJECT
public:
    explicit Server(RUM *parent);
    ~Server();

signals:
    void finished();
    void addClientInfoToTable(quint32 clientID, QString IP, quint16 Port);
    void removeClientInfoFromTable(quint32 clientID);
    void SetNetworkStatus(bool state);
    void SetNetworkInfo(QString ip, quint16 port);
    void updateFileInfo(quint32 clientID, const QFileInfo fileinfo);
    void updateProgress(quint32 clientID, quint32 total, quint32 count);
    void updateState(quint32 clientID, quint16 state);

public slots:
    // TCP Server
    void onNewConnection();

    // Custom
    void onOpenServer();
    void onCloseServer();
    void onRecvData(const STC_COMM_HDLC_RECV recvData);
    void onDeleteClient(Client *client);
    void onOpenFile(quint32 clientID, const QFileInfo fileinfo, int ftpMode);
    void onCloseFile(quint32 clientID);
    void onStartUpdate(quint32 clientID, quint8 updateTarget);
    void onStopUpdate(quint32 clientID);
    void onStartDownload(quint32 clientID, quint8 updateTarget);
    void onStopDownload(quint32 clientID);
    void onUpdateFileInfo(quint32 clientID, const QFileInfo &fileinfo);
    void onUpdateProgress(quint32 clientID, quint32 total, quint32 count);
    void onUpdateState(quint32 clientID, quint16 state);

private:
    RUM *m_parent;
    QTcpServer *m_server;
    QSet<Client*> m_clients;
    QHash<quint32, Client*> m_clientsById;
    QThread *m_ptrThread_ProcessCommbuf;
    CWorker_Server_ProcessCommbuf* m_ptrWorker_ProcessCommbuf;
    CQueue m_Queue; // Data Queue

public:
    void Init();
    void OpenServer();
    void CloseServer();
    QString getLocalIpv4();


    // getter, setter
    RUM* getPtrParent();
    CQueue* getPtrQueue();
};

#endif // SERVER_H
