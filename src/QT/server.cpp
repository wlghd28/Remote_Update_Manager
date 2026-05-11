#include "server.h"
#include "rum.h"
#include "client.h"
#include "clientidgenerator.h"
#include <winsock.h>
#include <QDebug>

Server::Server(RUM *parent)
  : m_parent(parent)
  , m_server(nullptr)
  , m_ptrThread_ProcessCommbuf(nullptr)
{
    Init();
}

Server::~Server()
{

}

/*
    custom slots
*/
void Server::onOpenServer()
{
    OpenServer();
}

void Server::onCloseServer()
{
    CloseServer();
}

void Server::onRecvData(const STC_COMM_HDLC_RECV recvData)
{
    // invokeMethod 사용할 것
    // client의 onRecvDataFromClient(const STC_COMM_HDLC_RECV recvData) 슬롯 호출할 것
    // client ID 파싱
    qint32 clientID = 0;

    memcpy_s(&clientID, sizeof(clientID), recvData.Frame.Message, sizeof(clientID));
    if(m_clientsById.find(clientID) == m_clientsById.end())
        return;

    QMetaObject::invokeMethod(
        m_clientsById[clientID],
        "onRecvDataFromClient",
        Qt::QueuedConnection,
        Q_ARG(STC_COMM_HDLC_RECV, recvData)
    );
}

void Server::onNewConnection()
{
    while (m_server->hasPendingConnections()){
        quint32 clientId = ClientIdGenerator::generate();
        QTcpSocket *socket = m_server->nextPendingConnection();
        Client *client = new Client(this, socket, clientId);
        m_clients.insert(client);
        m_clientsById.insert(clientId, client);
        emit addClientInfoToTable(clientId, socket->peerAddress().toString(), socket->peerPort());

        qDebug() << "Client connected:"
                 << socket->peerAddress().toString()
                 << socket->peerPort();
    }
}

void Server::onDeleteClient(Client *client)
{
    emit removeClientInfoFromTable(client->getClientID());
    m_clientsById.remove(client->getClientID());
    m_clients.remove(client);
    client->deleteLater();
}

void Server::onOpenFile(quint32 clientID, const QFileInfo fileinfo, int ftpMode)
{
    //m_clientsById[clientID]->OpenFile(fileinfo);
    if(!m_clientsById.contains(clientID))
        return;
    QMetaObject::invokeMethod(
        m_clientsById[clientID],
        "OpenFile",
        Qt::QueuedConnection,
        Q_ARG(QFileInfo, fileinfo),
        Q_ARG(int, ftpMode)
    );
}

void Server::onCloseFile(quint32 clientID)
{
    //m_clientsById[clientID]->OpenFile(fileinfo);
    if(!m_clientsById.contains(clientID))
        return;
    QMetaObject::invokeMethod(
        m_clientsById[clientID],
        "CloseFile",
        Qt::QueuedConnection
    );
}

void Server::onStartUpdate(quint32 clientID, quint8 updateTarget)
{
    //m_clientsById[clientID]->StartUpdate();
    if(!m_clientsById.contains(clientID))
        return;
    QMetaObject::invokeMethod(
        m_clientsById[clientID],
        "StartUpdate",
        Qt::QueuedConnection,
        Q_ARG(quint8, updateTarget)
    );
}

void Server::onStopUpdate(quint32 clientID)
{
    //m_clientsById[clientID]->StopUpdate(true);
    if(!m_clientsById.contains(clientID))
        return;
    QMetaObject::invokeMethod(
        m_clientsById[clientID],
        "StopUpdate",
        Qt::QueuedConnection,
        Q_ARG(bool, true)
    );
}

void Server::onStartDownload(quint32 clientID, quint8 updateTarget)
{
    //m_clientsById[clientID]->StartUpdate();
    if(!m_clientsById.contains(clientID))
        return;
    QMetaObject::invokeMethod(
        m_clientsById[clientID],
        "StartDownload",
        Qt::QueuedConnection,
        Q_ARG(quint8, updateTarget)
    );
}

void Server::onStopDownload(quint32 clientID)
{
    //m_clientsById[clientID]->StopUpdate(true);
    if(!m_clientsById.contains(clientID))
        return;
    QMetaObject::invokeMethod(
        m_clientsById[clientID],
        "StopDownload",
        Qt::QueuedConnection,
        Q_ARG(bool, true)
    );
}

void Server::onUpdateFileInfo(quint32 clientID, const QFileInfo &fileinfo)
{
    emit updateFileInfo(clientID, fileinfo);
}

void Server::onUpdateProgress(quint32 clientID, quint32 total, quint32 count)
{
    emit updateProgress(clientID, total, count);
}

void Server::onUpdateState(quint32 clientID, quint16 state)
{
    emit updateState(clientID, state);
}

/*
    member
*/
void Server::Init()
{
    // server
    m_server = new QTcpServer(this);
    connect(m_server, &QTcpServer::newConnection, this, &Server::onNewConnection);
    connect(this, &Server::SetNetworkStatus, m_parent, &RUM::onSetNetworkStatus, Qt::QueuedConnection);
    connect(this, &Server::SetNetworkInfo, m_parent, &RUM::onSetNetworkInfo, Qt::QueuedConnection);

    m_ptrWorker_ProcessCommbuf = new CWorker_Server_ProcessCommbuf(&m_Queue);
    if(m_ptrWorker_ProcessCommbuf){
        m_ptrThread_ProcessCommbuf = new QThread();
        m_ptrWorker_ProcessCommbuf->moveToThread(m_ptrThread_ProcessCommbuf);
        connect(m_ptrThread_ProcessCommbuf, &QThread::started, m_ptrWorker_ProcessCommbuf, &CWorker_Server_ProcessCommbuf::onStartProcessCommbuf);
        connect(m_ptrWorker_ProcessCommbuf, &CWorker_Server_ProcessCommbuf::RecvData, this, &Server::onRecvData, Qt::QueuedConnection);
        connect(m_ptrThread_ProcessCommbuf, &QThread::finished, m_ptrWorker_ProcessCommbuf, &QObject::deleteLater);
        connect(m_ptrThread_ProcessCommbuf, &QThread::finished, m_ptrThread_ProcessCommbuf, &QObject::deleteLater);
        m_ptrThread_ProcessCommbuf->start();
    }
}

void Server::OpenServer()
{
    if (!m_server->listen(QHostAddress::Any, 8010)) {
        qDebug() << "Server start failed";
    } else {
        qDebug() << "Server listening on port 8010";
        emit SetNetworkStatus(true);
        emit SetNetworkInfo(getLocalIpv4(), m_server->serverPort());

    }
}

void Server::CloseServer()
{
    emit SetNetworkStatus(false);
    emit SetNetworkInfo("Closed", 0);

    for (Client *m : m_clients) {
        m->deleteLater();
    }
    m_clientsById.clear();
    m_clients.clear();

    if(m_server) {
        m_server->close();
    }

    if(m_ptrWorker_ProcessCommbuf){
        QMetaObject::invokeMethod(m_ptrWorker_ProcessCommbuf, "onStopProcessCommbuf", Qt::QueuedConnection);
    }

    if(m_ptrThread_ProcessCommbuf){
        m_ptrThread_ProcessCommbuf->wait();
    }

    QThread::currentThread()->quit();  // 여기서 thread 종료
}

QString Server::getLocalIpv4()
{
    const auto interfaces = QNetworkInterface::allInterfaces();

    for (const QNetworkInterface &iface : interfaces) {

        // 사용 불가한 인터페이스 제외
        if (!(iface.flags() & QNetworkInterface::IsUp) ||
            !(iface.flags() & QNetworkInterface::IsRunning) ||
             (iface.flags() & QNetworkInterface::IsLoopBack))
            continue;

        // Wi-Fi / WLAN / 무선 등
        if (!iface.humanReadableName().contains("Wi-Fi", Qt::CaseInsensitive) &&
            !iface.humanReadableName().contains("WLAN", Qt::CaseInsensitive))
            continue;

        for (const QNetworkAddressEntry &entry : iface.addressEntries()) {
            if (entry.ip().protocol() == QAbstractSocket::IPv4Protocol) {
                return entry.ip().toString();
            }
        }
    }
    return "127.0.0.1";
}

/*
    getter, setter
*/

RUM* Server::getPtrParent()
{
    return m_parent;
}

CQueue* Server::getPtrQueue()
{
    return &m_Queue;
}
