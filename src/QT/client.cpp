#include "client.h"
#include "server.h"
#include "rum.h"
//#include "clientinfotablemodel.h"
#include "define_public.h"

Client::Client(Server *parent, QTcpSocket *socket, quint32 clientID)
    : m_parent(parent)
    , m_socket(socket)
    , m_clientID(clientID)
    , m_iOutBufferSize(0)
    , m_iTotal_Progressbar(0)
    , m_iCount_Progressbar(0)
    , m_iTotal_FilePage(0)
    , m_bCheck_StopTransfer(true)
    , m_ftpMode(0)
    , m_CntTimeout_HeartBeat(0)
    , m_pTimer_HeartBeat(nullptr)
{
    Init();
}

Client::~Client()
{
    if(m_pTimer_HeartBeat){
        m_pTimer_HeartBeat->stop();
    }
    if(m_fp_Transfer.isOpen()){
        m_fp_Transfer.close();
    }
    if(m_socket){
        m_socket->disconnectFromHost();
        m_socket->deleteLater();
    }
}

/*
    custom slots
*/
void Client::onReadyRead()
{
    QTcpSocket *client = qobject_cast<QTcpSocket*>(sender());
    if (client != m_socket) return;

    while (client->bytesAvailable()){
        QByteArray data = client->readAll();
        emit readDataFromClient(data);
        //qDebug() << data << "\n";
    }
}

void Client::onReadDataFromClient(QByteArray data)
{
    const char *cdata = data.data();
    for(int i = 0; i < (int)data.length(); i++){
        m_parent->getPtrQueue()->Insert(cdata[i]);
    }
}

void Client::onDisconnected()
{
    QTcpSocket *client = qobject_cast<QTcpSocket*>(sender());
    if (client != m_socket) return;

    qDebug() << "Client disconnected:"
             << client->peerAddress().toString();

    emit deleteClient(this);   // emit server signal(QSet에서 제거)
}

void Client::onRecvDataFromClient(const STC_COMM_HDLC_RECV recvData)
{
    m_STC_Comm_RecvData = recvData;

    // Cmd 파싱
    quint8 Cmd = 0;
    memcpy_s(&Cmd, sizeof(Cmd), m_STC_Comm_RecvData.Frame.Message + sizeof(m_clientID), sizeof(Cmd));

    switch (Cmd)
    {
    case EN_CMD_UI::UI_CMD_RESET:
    {

    }
        break;

    case EN_CMD_UI::UI_CMD_VER:
    {

    }
        break;

    case EN_CMD_UI::UI_CMD_STATUS:
    {

    }
        break;

    case EN_CMD_UI::UI_CMD_FILE_RDY:
    {
        switch((FtpMode)m_ftpMode){
        case FtpMode::UPDATE:{
            memcpy_s(&m_iTotal_FilePage,
                     sizeof(m_iTotal_FilePage),
                     m_STC_Comm_RecvData.Frame.Message + sizeof(m_clientID) + sizeof(Cmd),
                     sizeof(m_iTotal_FilePage));
            SystemVersionUpdate(Cmd);
        }   break;
        case FtpMode::DOWNLOAD:{

        }   break;
        default:
            break;
        }
    }
        break;

    case EN_CMD_UI::UI_CMD_FILE_FINISH:
    {
        switch((FtpMode)m_ftpMode){
        case FtpMode::UPDATE:{
            SystemVersionUpdate(Cmd);
        }   break;
        case FtpMode::DOWNLOAD:{

        }   break;
        default:
            break;
        }
    }
        break;

    case EN_CMD_UI::UI_CMD_FILE_DOWNLOAD:
    {
        switch((FtpMode)m_ftpMode){
        case FtpMode::UPDATE:{
            memcpy_s(&m_STC_File_Ack,
                     sizeof(m_STC_File_Ack),
                     m_STC_Comm_RecvData.Frame.Message + sizeof(m_clientID) + sizeof(Cmd),
                     sizeof(m_STC_File_Ack));
            SystemVersionUpdate(Cmd);
        }   break;
        case FtpMode::DOWNLOAD:{

        }   break;
        default:
            break;
        }
    }
        break;

    case EN_CMD_UI::UI_CMD_ACK:
    {
    }
        break;

    case EN_CMD_UI::UI_CMD_NACK:
    {
        switch((FtpMode)m_ftpMode){
        case FtpMode::UPDATE:{
            SystemVersionUpdate(Cmd);
        }   break;
        case FtpMode::DOWNLOAD:{

        }   break;
        default:
            break;
        }
    }
        break;

    default:
        break;
    }

    m_CntTimeout_HeartBeat = 0;
}

void Client::onTimerHeartBeat()
{
    if(++m_CntTimeout_HeartBeat >= HeartBeatTimeout){
        m_socket->disconnectFromHost();
    }else{
        //SendCmdToClient(EN_CMD_UI::UI_CMD_STATUS);
    }
}

/*
    member
*/
void Client::Init()
{
    // struct 안에 QString, QVector, QSet 등 다른 오브젝트가 들어가 있는 경우 절대 memset 하면 안 됨.
    connect(this, &Client::updateFileInfo, m_parent, &Server::onUpdateFileInfo, Qt::QueuedConnection);
    connect(this, &Client::updateProgress, m_parent, &Server::onUpdateProgress, Qt::QueuedConnection);
    connect(this, &Client::updateState, m_parent, &Server::onUpdateState, Qt::QueuedConnection);
    connect(this, &Client::deleteClient, m_parent, &Server::onDeleteClient, Qt::QueuedConnection);
    connect(m_socket, &QTcpSocket::readyRead, this, &Client::onReadyRead);
    connect(this, &Client::readDataFromClient, this, &Client::onReadDataFromClient, Qt::QueuedConnection);
    connect(m_socket, &QTcpSocket::disconnected, this, &Client::onDisconnected);
    m_socket->setParent(this);

    m_datastreamTransfer.setDevice(&m_fp_Transfer);

    // Qt는 내부적으로 BigEndian 이지만 WindowOS는 LittleEndian을 사용하므로 호출.
    m_datastreamTransfer.setByteOrder(QDataStream::LittleEndian);

    //memset(&m_SendBuf, 0, sizeof(quint8) * FILE_BUF_LEN);
    memset(&m_STC_Comm_SendData, 0, sizeof(m_STC_Comm_SendData));
    memset(&m_STC_File_Info, 0, sizeof(m_STC_File_Info));
    memset(&m_STC_File_Buf, 0, sizeof(m_STC_File_Buf));
    memset(&m_STC_File_Ack, 0, sizeof(m_STC_File_Ack));

    // clientID 부여
    SendCmdToClient(EN_CMD_UI::UI_CMD_SET_CLIENTID);

    // HeartBeat
    m_pTimer_HeartBeat = std::make_shared<QTimer>();
    connect(m_pTimer_HeartBeat.get(), &QTimer::timeout, this, &Client::onTimerHeartBeat);
    m_pTimer_HeartBeat->start(1000);
}

int Client::SendCmdToClient(quint8 Cmd)
{
    int iRet = SOCKET_ERROR;

    switch (Cmd)
    {
    case EN_CMD_UI::UI_CMD_SET_CLIENTID:
    {
        uint8_t frame[FRAME_MAXBUFSIZE] = { 0, };
        uint16_t index_frame = 0;
        uint16_t crc = 0;
        size_t size_message = sizeof(uint8_t) + sizeof(uint32_t);
        uint8_t cmd = EN_CMD_UI::UI_CMD_SET_CLIENTID;

        memset(m_STC_Comm_SendData.Frame.Message, 0, sizeof(uint8_t) * FRAME_MAXBUFSIZE);
        m_STC_Comm_SendData.Frame.Start = HDLC_START_BIT;
        //m_STC_Comm_SendData.Frame.Message = new uint8_t[size_message];
        //memset(m_STC_Comm_SendData.Frame.Message, 0, size_message);
        memcpy_s(m_STC_Comm_SendData.Frame.Message, sizeof(cmd), &cmd, sizeof(cmd));
        memcpy_s(m_STC_Comm_SendData.Frame.Message + sizeof(cmd), sizeof(m_clientID), &m_clientID, sizeof(m_clientID));
        crc = CalCRC((uint8_t*)m_STC_Comm_SendData.Frame.Message, (uint16_t)size_message, CRC_SEED);
        memcpy_s(&(m_STC_Comm_SendData.Frame.Crc), sizeof(crc), &crc, sizeof(crc));
        m_STC_Comm_SendData.Frame.Stop = HDLC_STOP_BIT;
        ByteStuffing_Frame_MOSI(&m_STC_Comm_SendData, frame, &index_frame, (uint16_t)size_message);

        m_socket->write(reinterpret_cast<char*>(frame), ++index_frame);
    }
        break;

    case EN_CMD_UI::UI_CMD_RESET:
    {

    }
        break;

    case EN_CMD_UI::UI_CMD_VER:
    {

    }
        break;

    case EN_CMD_UI::UI_CMD_STATUS:
    {

    }
        break;

    case EN_CMD_UI::UI_CMD_FILE_RDY:
    {
        uint8_t frame[512] = { 0, };
        uint16_t index_frame = 0;
        uint16_t crc = 0;
        size_t size_message = sizeof(uint8_t) + sizeof(STC_FILE_INFO);
        uint8_t cmd = EN_CMD_UI::UI_CMD_FILE_RDY;

        memset(m_STC_Comm_SendData.Frame.Message, 0, sizeof(uint8_t) * FRAME_MAXBUFSIZE);
        m_STC_Comm_SendData.Frame.Start = HDLC_START_BIT;
        //m_STC_Comm_SendData.Frame.Message = new uint8_t[size_message];
        //memset(m_STC_Comm_SendData.Frame.Message, 0, size_message);
        memcpy_s(m_STC_Comm_SendData.Frame.Message, sizeof(cmd), &cmd, sizeof(cmd));
        memcpy_s(m_STC_Comm_SendData.Frame.Message + sizeof(cmd), sizeof(STC_FILE_INFO), &m_STC_File_Info, sizeof(STC_FILE_INFO));
        crc = CalCRC((uint8_t*)m_STC_Comm_SendData.Frame.Message, (uint16_t)size_message, CRC_SEED);
        memcpy_s(&(m_STC_Comm_SendData.Frame.Crc), sizeof(crc), &crc, sizeof(crc));
        m_STC_Comm_SendData.Frame.Stop = HDLC_STOP_BIT;
        ByteStuffing_Frame_MOSI(&m_STC_Comm_SendData, frame, &index_frame, (uint16_t)size_message);

        m_socket->write(reinterpret_cast<char*>(frame), ++index_frame);
    }
        break;

    case EN_CMD_UI::UI_CMD_FILE_FINISH:
    {
        uint8_t frame[FRAME_MAXBUFSIZE] = { 0, };
        uint16_t index_frame = 0;
        uint16_t crc = 0;
        size_t size_message = sizeof(uint8_t);
        uint8_t cmd = EN_CMD_UI::UI_CMD_FILE_FINISH;

        memset(m_STC_Comm_SendData.Frame.Message, 0, sizeof(uint8_t) * FRAME_MAXBUFSIZE);
        m_STC_Comm_SendData.Frame.Start = HDLC_START_BIT;
        //m_STC_Comm_SendData.Frame.Message = new uint8_t[size_message];
        //memset(m_STC_Comm_SendData.Frame.Message, 0, size_message);
        memcpy_s(m_STC_Comm_SendData.Frame.Message, sizeof(cmd), &cmd, sizeof(cmd));
        crc = CalCRC((uint8_t*)m_STC_Comm_SendData.Frame.Message, (uint16_t)size_message, CRC_SEED);
        memcpy_s(&(m_STC_Comm_SendData.Frame.Crc), sizeof(crc), &crc, sizeof(crc));
        m_STC_Comm_SendData.Frame.Stop = HDLC_STOP_BIT;
        ByteStuffing_Frame_MOSI(&m_STC_Comm_SendData, frame, &index_frame, (uint16_t)size_message);

        m_socket->write(reinterpret_cast<char*>(frame), ++index_frame);
    }
        break;

    case EN_CMD_UI::UI_CMD_FILE_DOWNLOAD:
    {
        if(m_bCheck_StopTransfer) return iRet;
        uint8_t frame[512] = { 0, };
        uint16_t index_frame = 0;
        uint16_t crc = 0;
        size_t size_message = sizeof(uint8_t) + sizeof(STC_FILE_BUF);
        uint8_t cmd = EN_CMD_UI::UI_CMD_FILE_DOWNLOAD;

        memset(&(m_STC_Comm_SendData.Frame), 0, sizeof(m_STC_Comm_SendData.Frame));
        m_STC_Comm_SendData.Frame.Start = HDLC_START_BIT;
        //m_STC_Comm_SendData.Frame.Message = new uint8_t[size_message];
        //memset(m_STC_Comm_SendData.Frame.Message, 0, size_message);
        memcpy_s(m_STC_Comm_SendData.Frame.Message, sizeof(cmd), &cmd, sizeof(cmd));
        memcpy_s(m_STC_Comm_SendData.Frame.Message + sizeof(cmd), sizeof(STC_FILE_BUF), &m_STC_File_Buf, sizeof(STC_FILE_BUF));
        crc = CalCRC((uint8_t*)m_STC_Comm_SendData.Frame.Message, (uint16_t)size_message, CRC_SEED);
        memcpy_s(&(m_STC_Comm_SendData.Frame.Crc), sizeof(crc), &crc, sizeof(crc));
        m_STC_Comm_SendData.Frame.Stop = HDLC_STOP_BIT;
        ByteStuffing_Frame_MOSI(&m_STC_Comm_SendData, frame, &index_frame, (uint16_t)size_message);

        m_socket->write(reinterpret_cast<char*>(frame), ++index_frame);
    }
        break;

    case EN_CMD_UI::UI_CMD_ACK:
        break;

    case EN_CMD_UI::UI_CMD_NACK:
    {
        uint8_t frame[FRAME_MAXBUFSIZE] = { 0, };
        uint16_t index_frame = 0;
        uint16_t crc = 0;
        size_t size_message = sizeof(uint8_t);
        uint8_t cmd = EN_CMD_UI::UI_CMD_NACK;

        memset(m_STC_Comm_SendData.Frame.Message, 0, sizeof(uint8_t) * FRAME_MAXBUFSIZE);
        m_STC_Comm_SendData.Frame.Start = HDLC_START_BIT;
        //m_STC_Comm_SendData.Frame.Message = new uint8_t[size_message];
        //memset(m_STC_Comm_SendData.Frame.Message, 0, size_message);
        memcpy_s(m_STC_Comm_SendData.Frame.Message, sizeof(cmd), &cmd, sizeof(cmd));
        crc = CalCRC((uint8_t*)m_STC_Comm_SendData.Frame.Message, (uint16_t)size_message, CRC_SEED);
        memcpy_s(&(m_STC_Comm_SendData.Frame.Crc), sizeof(crc), &crc, sizeof(crc));
        m_STC_Comm_SendData.Frame.Stop = HDLC_STOP_BIT;
        ByteStuffing_Frame_MOSI(&m_STC_Comm_SendData, frame, &index_frame, (uint16_t)size_message);

        m_socket->write(reinterpret_cast<char*>(frame), ++index_frame);
    }
        break;

    default:
        break;
    }

//    if(m_STC_Comm_SendData.Frame.Message)
//    {
//        delete[] m_STC_Comm_SendData.Frame.Message;
//        m_STC_Comm_SendData.Frame.Message = nullptr;
//    }

    return iRet;
}

void Client::SystemVersionUpdate(uint8_t cmd)
{
    switch(cmd)
    {
    case EN_CMD_UI::UI_CMD_FILE_RDY:
    {
        SendBufferToClient();
    }
        break;

    case EN_CMD_UI::UI_CMD_FILE_DOWNLOAD:
    {
        if(m_STC_File_Ack.Add != m_STC_File_Buf.Add){
            // 중지 명령 전송
            StopUpdate(true);
            return;
        }

        qDebug() << m_STC_File_Ack.Add << "\n";
        qDebug() << m_STC_File_Buf.Add << "\n";

        m_iOutBufferSize -= FILE_BUF_LEN;
        qDebug() << m_iOutBufferSize;

        if(m_iOutBufferSize <= 0){
            SendCmdToClient(EN_CMD_UI::UI_CMD_FILE_FINISH);
            return;
        }

        m_STC_File_Buf.Add++;

        SendBufferToClient();
    }
        break;

    case EN_CMD_UI::UI_CMD_ACK:
        break;

    case EN_CMD_UI::UI_CMD_NACK:
    {
        // 중지 명령 전송
        StopUpdate(true);
        qDebug() << "Download Error";
    }
        break;

    case EN_CMD_UI::UI_CMD_FILE_FINISH:
    {
        //close();
        //StopUpdate(true);
        FinishUpdate();
        qDebug() << "Finish Download";
    }
        break;
    default:
        break;
    }
}

void Client::SystemDataDownload(uint8_t cmd)
{
    switch(cmd)
    {
    case EN_CMD_UI::UI_CMD_FILE_RDY:
    {
    }
        break;

    case EN_CMD_UI::UI_CMD_FILE_DOWNLOAD:
    {

    }
        break;

    case EN_CMD_UI::UI_CMD_ACK:
        break;

    case EN_CMD_UI::UI_CMD_NACK:
    {
        // 중지 명령 전송
        qDebug() << "Download Error";
    }
        break;

    case EN_CMD_UI::UI_CMD_FILE_FINISH:
    {
        qDebug() << "Finish Download";
    }
        break;
    default:
        break;
    }
}

void Client::OpenFile(const QFileInfo &fileinfo, int ftpMode)
{
    if(!m_bCheck_StopTransfer) return;
    m_ftpMode = (quint8)ftpMode;
    switch((FtpMode)ftpMode){
    case FtpMode::UPDATE :{
        if(m_fp_Transfer.isOpen()) m_fp_Transfer.close();

        m_fp_Transfer.setFileName(fileinfo.filePath());

        if(!m_fp_Transfer.open(QIODevice::ReadOnly)){
            return;
        }

        if(fileinfo.fileName().length() > FILE_NAME_LEN){
            return;
        }

        memset(m_STC_File_Info.FileName, 0, sizeof(m_STC_File_Info.FileName));
        memcpy_s(m_STC_File_Info.FileName, fileinfo.fileName().length(), fileinfo.fileName().toLocal8Bit().data(), fileinfo.fileName().length());

        // 프로그레스바 초기화
        m_iTotal_Progressbar = m_fp_Transfer.size() / FILE_BUF_LEN + 1;
        m_iCount_Progressbar = 0;
        emit updateFileInfo(m_clientID, fileinfo);

    }   break;
    case FtpMode::DOWNLOAD :{
        if(m_fp_Transfer.isOpen()) m_fp_Transfer.close();

        QDir dir(fileinfo.absoluteFilePath());
        QString newFilePath = dir.filePath("Log_" + QString::number(m_clientID) + ".csv");
        QFileInfo fileinfo_open = QFileInfo(newFilePath);

        // QFile에 적용
        m_fp_Transfer.setFileName(newFilePath);

        if(!m_fp_Transfer.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)){
            return;
        }

        // 프로그레스바 초기화
        m_iTotal_Progressbar = m_fp_Transfer.size() / FILE_BUF_LEN + 1;
        m_iCount_Progressbar = 0;

        emit updateFileInfo(m_clientID, fileinfo_open);
    }   break;
    default:
        break;
    }
}

void Client::CloseFile()
{
    m_bCheck_StopTransfer = true;
    if(m_fp_Transfer.isOpen()){
        m_fp_Transfer.close();
    }
    emit updateFileInfo(m_clientID, QFileInfo());
}

void Client::StartUpdate(quint8 updateTarget)
{
    if(!m_fp_Transfer.isOpen()){
        return;
    }

    if(m_fp_Transfer.isOpen()) m_fp_Transfer.seek(0);

    m_iCount_Progressbar = 0;
    emit updateProgress(m_clientID, m_iTotal_Progressbar, m_iCount_Progressbar);

    //StopUpdate(false);
    m_STC_File_Info.FileSize = m_fp_Transfer.size();
    m_iOutBufferSize = m_fp_Transfer.size();
    m_STC_File_Buf.Add = 0;

    // Ready Command 전송
    m_STC_File_Info.Sel = static_cast<EN_SEL_FILE>(updateTarget);
    SendCmdToClient(EN_CMD_UI::UI_CMD_FILE_RDY);

    emit updateState(m_clientID, static_cast<quint16>(State::UPLOADING));

    m_bCheck_StopTransfer = false;

    qDebug() << "Start Update";
}

void Client::StartDownload(quint8 updateTarget)
{
    if(!m_fp_Transfer.isOpen()){
        return;
    }

    if(m_fp_Transfer.isOpen()) m_fp_Transfer.seek(0);

    m_iCount_Progressbar = 0;
    emit updateProgress(m_clientID, m_iTotal_Progressbar, m_iCount_Progressbar);

//    //StopUpdate(false);
//    m_STC_File_Info.FileSize = m_fp_Transfer.size();
//    m_iOutBufferSize = m_fp_Transfer.size();
//    m_STC_File_Buf.Add = 0;

//    // Ready Command 전송
//    m_STC_File_Info.Sel = static_cast<EN_SEL_FILE>(updateTarget);
//    SendCmdToClient(EN_CMD_UI::UI_CMD_FILE_RDY);

    emit updateState(m_clientID, static_cast<quint16>(State::DOWNLOADING));

    m_bCheck_StopTransfer = false;

    qDebug() << "Start Download";
}

void Client::StopUpdate(bool flag)
{
    m_bCheck_StopTransfer = flag;
    if(m_fp_Transfer.isOpen()) m_fp_Transfer.seek(0);
    SendCmdToClient(EN_CMD_UI::UI_CMD_NACK);
    emit updateState(m_clientID, static_cast<quint16>(State::NONE));
}

void Client::StopDownload(bool flag)
{
    m_bCheck_StopTransfer = flag;
    if(m_fp_Transfer.isOpen()) m_fp_Transfer.seek(0);
    SendCmdToClient(EN_CMD_UI::UI_CMD_NACK);
    emit updateState(m_clientID, static_cast<quint16>(State::NONE));
}

void Client::FinishUpdate()
{
    m_bCheck_StopTransfer = true;
    if (m_fp_Transfer.isOpen()) m_fp_Transfer.seek(0);
    emit updateState(m_clientID, static_cast<quint16>(State::NONE));
}

void Client::FinishDownload()
{

}

void Client::SendBufferToClient()
{
    memset(m_STC_File_Buf.Buf, 255, sizeof(m_STC_File_Buf.Buf));

    // 바이너리 파일 데이터 읽기
    qint64 bytesRead = m_datastreamTransfer.readRawData((char*)m_STC_File_Buf.Buf, FILE_BUF_LEN);

    if(bytesRead == -1) // ERROR
    {
        return;
    }
    else if (bytesRead == 0)    // EOF
    {
        qDebug() << "EOF";
        return;
    }

    emit updateProgress(m_clientID, m_iTotal_Progressbar, ++m_iCount_Progressbar);
    //memcpy(m_STC_File_Buf.Buf, m_SendBuf, bytesRead);
    SendCmdToClient(EN_CMD_UI::UI_CMD_FILE_DOWNLOAD);

    qDebug() << "Send Buffer Add : " << m_STC_File_Buf.Add;
}

void Client::RecvBufferFromClient()
{

}

void Client::ByteStuffing_Frame_MOSI(STC_COMM_HDLC_SEND* SendData, uint8_t* frame, uint16_t* index_frame, uint16_t size)
{
    // Start
    frame[(*index_frame)++] = SendData->Frame.Start;

    // Message
    for(uint16_t i = 0; i < size; i++)
    {
        if(SendData->Frame.Message[i] == 0x7E || SendData->Frame.Message[i] == 0x7D || SendData->Frame.Message[i] == 0x7F)
        {
            frame[(*index_frame)++] = 0x7D;
            frame[(*index_frame)++] = (SendData->Frame.Message[i] ^ HDLC_BYTE_STUFFING);
        }
        else frame[(*index_frame)++] = SendData->Frame.Message[i];
    }

    // Crc
    for(uint16_t i = 0; i < sizeof(SendData->Frame.Crc); i++)
    {
        if((uint8_t)SendData->Frame.Crc[i] == 0x7E || (uint8_t)SendData->Frame.Crc[i] == 0x7D || (uint8_t)SendData->Frame.Crc[i] == 0x7F)
        {
            frame[(*index_frame)++] = 0x7D;
            frame[(*index_frame)++] = ((uint8_t)SendData->Frame.Crc[i] ^ HDLC_BYTE_STUFFING);
        }
        else frame[(*index_frame)++] = (uint8_t)SendData->Frame.Crc[i];
    }

    // Stop
    frame[(*index_frame)] = SendData->Frame.Stop;
}

uint16_t Client::CalCRC(UINT8 *cBuf, UINT16 nLen, UINT16 nSeed)
{
    UINT16 i, nRet = nSeed;

    for (i=0; i<nLen; i++)
        nRet = (nRet << 8) ^ CRC_TABLE[((nRet >>8) & 0xff) ^ cBuf[i]];

    return nRet;
}


/*
    getter, setter
*/
quint32 Client::getClientID()
{
    return m_clientID;
}

QString Client::getClientIP()
{
    return m_socket->peerAddress().toString();
}

quint16 Client::getClientPort()
{
    return m_socket->peerPort();
}
