#include "clientinfotablemodel.h"
#include "rum.h"
#include "server.h"
#include "cenumtotext.h"
#include <algorithm> // STL heap 관련

ClientInfoTableModel::ClientInfoTableModel(RUM *parent)
    : m_parent(parent)
{
    Init();
}

ClientInfoTableModel::~ClientInfoTableModel()
{
    for(TableViewRow* data : m_TableViewRowDatas){
        delete data;
    }
    m_TableViewRowDatas.clear();
    m_RowIdxByTableViewRowData.clear();
    m_TableViewRowDataByClientID.clear();
}

/*
    custom slot
*/
void ClientInfoTableModel::onSortModel(int std)
{
    if(std < 0 || std >= 3) return;
    SortModel(std);
}

void ClientInfoTableModel::onAddClientInfoToTable(quint32 clientID, QString IP, quint16 Port)
{
    TableViewRow *data = new TableViewRow();
    data->ClientID = clientID;
    data->IP = QHostAddress(QHostAddress(IP).toIPv4Address()).toString();
    data->Port = Port;

    beginInsertRows(QModelIndex(), m_TableViewRowDatas.size(), m_TableViewRowDatas.size());
    m_TableViewRowDataByClientID[clientID] = data;
    m_RowIdxByTableViewRowData[data] = m_TableViewRowDatas.size();
    m_TableViewRowDatas.append(data);  
    endInsertRows();
}

void ClientInfoTableModel::onRemoveClientInfoFromTable(quint32 clientID)
{
    TableViewRow *data = m_TableViewRowDataByClientID[clientID];

    int row = m_TableViewRowDatas.indexOf(data);
    if (row < 0) return;
    beginRemoveRows(QModelIndex(), row, row);
    m_TableViewRowDatas.removeAt(row);
    m_RowIdxByTableViewRowData.remove(data);
    m_TableViewRowDataByClientID.remove(clientID);
    endRemoveRows();

    // index 정보 갱신
    for(int i = 0; i < (int)m_TableViewRowDatas.size(); i++){
        m_RowIdxByTableViewRowData[m_TableViewRowDatas[i]] = i;
    }

    delete data;
}

void ClientInfoTableModel::onOpenFile(int row, const QFileInfo &fileinfo, int ftpMode)
{
    if(row < 0 || row >= m_TableViewRowDatas.size()) return;
    emit OpenFile(m_TableViewRowDatas[row]->ClientID, fileinfo, ftpMode);
}

void ClientInfoTableModel::onOpenAllFile(const QFileInfo &fileinfo, int ftpMode)
{
    FtpMode arrftpMode[static_cast<uint8_t>(UpdateTarget::LEN)] = {
        FtpMode::UPDATE,
        FtpMode::UPDATE,
        FtpMode::UPDATE,
        FtpMode::UPDATE,
        FtpMode::DOWNLOAD,
        FtpMode::UPDATE
    };
    for(TableViewRow *data : m_TableViewRowDatas){
        if(arrftpMode[data->updateTarget] == (FtpMode)ftpMode)
            emit OpenFile(data->ClientID, fileinfo, ftpMode);
    }
}

void ClientInfoTableModel::onStartUpdate(int row)
{
    if(m_TableViewRowDatas[row]->ActiveState){
        if(m_TableViewRowDatas[row]->State == static_cast<quint16>(State::UPLOADING)||
           m_TableViewRowDatas[row]->State == static_cast<quint16>(State::DOWNLOADING))
            return;
        emit StartUpdate(m_TableViewRowDatas[row]->ClientID,
                         m_TableViewRowDatas[row]->updateTarget);
    }
}

void ClientInfoTableModel::onStopUpdate(int row)
{
    emit StopUpdate(m_TableViewRowDatas[row]->ClientID);
}

void ClientInfoTableModel::onStartAllUpdate()
{ 
    for(int i = 0; i < (int)m_TableViewRowDatas.size(); i++){
        if(m_TableViewRowDatas[i]->ActiveState){
            if(m_TableViewRowDatas[i]->State == static_cast<quint16>(State::UPLOADING)||
               m_TableViewRowDatas[i]->State == static_cast<quint16>(State::DOWNLOADING))
                continue;
            emit StartUpdate(m_TableViewRowDatas[i]->ClientID,
                             m_TableViewRowDatas[i]->updateTarget);
        }
    }
}

void ClientInfoTableModel::onStopAllUpdate()
{
    for(int i = 0; i < (int)m_TableViewRowDatas.size(); i++){
        emit StopUpdate(m_TableViewRowDatas[i]->ClientID);
    }
}

void ClientInfoTableModel::onStartDownload(int row)
{
    if(m_TableViewRowDatas[row]->ActiveState){
        if(m_TableViewRowDatas[row]->State == static_cast<quint16>(State::UPLOADING)||
           m_TableViewRowDatas[row]->State == static_cast<quint16>(State::DOWNLOADING))
            return;
        emit StartDownload(m_TableViewRowDatas[row]->ClientID,
                         m_TableViewRowDatas[row]->updateTarget);
    }
}

void ClientInfoTableModel::onStopDownload(int row)
{
    emit StopDownload(m_TableViewRowDatas[row]->ClientID);
}

void ClientInfoTableModel::onStartAllDownload()
{
    for(int i = 0; i < (int)m_TableViewRowDatas.size(); i++){
        if(m_TableViewRowDatas[i]->ActiveState){
            if(m_TableViewRowDatas[i]->State == static_cast<quint16>(State::UPLOADING)||
               m_TableViewRowDatas[i]->State == static_cast<quint16>(State::DOWNLOADING))
                continue;
            emit StartDownload(m_TableViewRowDatas[i]->ClientID,
                             m_TableViewRowDatas[i]->updateTarget);
        }
    }
}

void ClientInfoTableModel::onStopAllDownload()
{
    for(int i = 0; i < (int)m_TableViewRowDatas.size(); i++){
        emit StopDownload(m_TableViewRowDatas[i]->ClientID);
    }
}

void ClientInfoTableModel::onChangeUpdateTarget(int row, int index)
{
    FtpMode ftpMode[static_cast<uint8_t>(UpdateTarget::LEN)] = {
        FtpMode::UPDATE,
        FtpMode::UPDATE,
        FtpMode::UPDATE,
        FtpMode::UPDATE,
        FtpMode::DOWNLOAD,
        FtpMode::UPDATE
    };

    FtpMode currMode = ftpMode[m_TableViewRowDatas[row]->updateTarget];
    FtpMode nextMode = ftpMode[index];

    qDebug() << (int)currMode << "\n";
    qDebug() << (int)nextMode << "\n";

    if(currMode != nextMode){
        emit CloseFile(m_TableViewRowDatas[row]->ClientID);
    }
    m_TableViewRowDatas[row]->updateTarget = index;
}

void ClientInfoTableModel::onChangeAllUpdateTarget(int index)
{
    FtpMode ftpMode[static_cast<uint8_t>(UpdateTarget::LEN)] = {
        FtpMode::UPDATE,
        FtpMode::UPDATE,
        FtpMode::UPDATE,
        FtpMode::UPDATE,
        FtpMode::DOWNLOAD,
        FtpMode::UPDATE
    };

    for(int i = 0; i < (int)m_TableViewRowDatas.size(); i++){
        if(m_TableViewRowDatas[i]->State == static_cast<quint16>(State::UPLOADING)||
           m_TableViewRowDatas[i]->State == static_cast<quint16>(State::DOWNLOADING))
            continue;

        FtpMode currMode = ftpMode[m_TableViewRowDatas[i]->updateTarget];
        FtpMode nextMode = ftpMode[index];

        if(currMode != nextMode){
            emit CloseFile(m_TableViewRowDatas[i]->ClientID);
        }

        m_TableViewRowDatas[i]->updateTarget = index;
        QModelIndex idx = QAbstractTableModel::index(i, static_cast<quint16>(CITM_COL::updateTarget));
        emit dataChanged(idx, idx, {Qt::DisplayRole});
    }
}

void ClientInfoTableModel::onChangeActiveState(int row, bool checked)
{
    m_TableViewRowDatas[row]->ActiveState = checked;
}

void ClientInfoTableModel::onChangeAllActiveState(bool state)
{
    for(int i = 0; i < (int)m_TableViewRowDatas.size(); i++){
        m_TableViewRowDatas[i]->ActiveState = state;
        QModelIndex idx = index(i, static_cast<quint16>(CITM_COL::ActiveState));
        emit dataChanged(idx, idx, {Qt::CheckStateRole});
    }
}

void ClientInfoTableModel::onUpdateFileInfo(quint32 clientID, const QFileInfo fileinfo)
{
    TableViewRow *data = m_TableViewRowDataByClientID[clientID];
    data->fileName = fileinfo.fileName();
    data->fileSize = fileinfo.size();
    onUpdateTableViewRowData(clientID, static_cast<quint16>(CITM_COL::Filename), {Qt::DisplayRole});
    onUpdateTableViewRowData(clientID, static_cast<quint16>(CITM_COL::Filesize), {Qt::DisplayRole});
}

void ClientInfoTableModel::onUpdateProgress(quint32 clientID, quint32 total, quint32 count)
{
    TableViewRow *data = m_TableViewRowDataByClientID[clientID];
    data->TotalProgress = total;
    data->CountProgress = count;
    onUpdateTableViewRowData(clientID, static_cast<quint16>(CITM_COL::UpdateProgressbar_Widget), {static_cast<quint16>(CITM_ROLE::TotalProgress)});
    onUpdateTableViewRowData(clientID, static_cast<quint16>(CITM_COL::UpdateProgressbar_Widget), {static_cast<quint16>(CITM_ROLE::CountProgress)});
}

void ClientInfoTableModel::onUpdateState(quint32 clientID, quint16 state)
{
    TableViewRow *data = m_TableViewRowDataByClientID[clientID];
    data->State = state;
    onUpdateTableViewRowData(clientID, static_cast<quint16>(CITM_COL::State), {Qt::DisplayRole});
}

void ClientInfoTableModel::onUpdateTableViewRowData(quint32 clientID, int col, const QVector<int> &role)
{
    TableViewRow* data = m_TableViewRowDataByClientID[clientID];
    QModelIndex idx = index(m_RowIdxByTableViewRowData[data], col);
    emit dataChanged(idx, idx, role);
}

/*
    override
*/
int ClientInfoTableModel::rowCount(const QModelIndex &modelindex) const
{
    Q_UNUSED(modelindex);
    //qDebug() << modelindex.row();
    return m_TableViewRowDatas.size();
}

int ClientInfoTableModel::columnCount(const QModelIndex &modelindex) const
{
    Q_UNUSED(modelindex);
    //qDebug() << modelindex.column();
    return static_cast<quint16>(CITM_COL::CITM_COL_LEN);
}

QVariant ClientInfoTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation == Qt::Vertical && role == Qt::DisplayRole)
            return section + 1; // 1부터

    if (orientation != Qt::Horizontal || role != Qt::DisplayRole)
        return {};

    switch (section) {
    case static_cast<quint16>(CITM_COL::ClientID) : return "ID";
    case static_cast<quint16>(CITM_COL::IP) : return "IP";
    case static_cast<quint16>(CITM_COL::PORT) : return "Port";
    case static_cast<quint16>(CITM_COL::Filename) : return "File name";
    case static_cast<quint16>(CITM_COL::Filesize) : return "File size";
    case static_cast<quint16>(CITM_COL::FileOpenButton_Widget) : return "Open File";
    case static_cast<quint16>(CITM_COL::TotalProgress) : return "Total Progress";
    case static_cast<quint16>(CITM_COL::CountProgress) : return "Count Progress";
    case static_cast<quint16>(CITM_COL::UpdateProgressbar_Widget) : return "Progress";
    case static_cast<quint16>(CITM_COL::UpdateStartButton_Widget) : return "Start";
    case static_cast<quint16>(CITM_COL::UpdateStopButton_Widget) : return "Stop";
    case static_cast<quint16>(CITM_COL::updateTarget) : return "Target";
    case static_cast<quint16>(CITM_COL::State) : return "State";
    case static_cast<quint16>(CITM_COL::ActiveState) : return "Active";
    }

    return {};
}

QVariant ClientInfoTableModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid()) return {};
    TableViewRow *data = m_TableViewRowDatas.at(index.row());

    switch (role){
    case Qt::DisplayRole:{
        switch (index.column()) {
        case static_cast<quint16>(CITM_COL::ClientID) : return data->ClientID;
        case static_cast<quint16>(CITM_COL::IP) : return data->IP;
        case static_cast<quint16>(CITM_COL::PORT) : return data->Port;
        case static_cast<quint16>(CITM_COL::Filename) : return data->fileName;
        case static_cast<quint16>(CITM_COL::Filesize) : return data->fileSize;
        case static_cast<quint16>(CITM_COL::TotalProgress) : return data->TotalProgress;
        case static_cast<quint16>(CITM_COL::CountProgress) : return data->CountProgress;
        case static_cast<quint16>(CITM_COL::updateTarget) : {
            QString strTarget[6] = {"06A", "12A", "18A", "MCU", "LOG", "LCD"};
            return strTarget[data->updateTarget];
        }   break;
        case static_cast<quint16>(CITM_COL::State) :
            return CEnumToText::CLIENT_STATE_To_String(static_cast<CEnumToText::CLIENT_STATE>(data->State));
        }
    }   break;

    case Qt::TextAlignmentRole:{
        return Qt::AlignCenter;
    }   break;

    case Qt::EditRole:{
        if (index.column() == static_cast<quint16>(CITM_COL::updateTarget)) {
            return data->updateTarget;
        }
    }   break;

    case Qt::CheckStateRole:{
        if (index.column() == static_cast<quint16>(CITM_COL::ActiveState)) {
            return data->ActiveState ? Qt::Checked : Qt::Unchecked;
        }
    }   break;

    case static_cast<quint16>(CITM_ROLE::TotalProgress):{
        if(index.column() == static_cast<quint16>(CITM_COL::UpdateProgressbar_Widget)){
            return data->TotalProgress;
        }
    }   break;

    case static_cast<quint16>(CITM_ROLE::CountProgress):{
        if(index.column() == static_cast<quint16>(CITM_COL::UpdateProgressbar_Widget)){
            return data->CountProgress;
        }
    }   break;

    case Qt::ForegroundRole:{
    }   break;

    default:
        break;
    }

    return {};
}

Qt::ItemFlags ClientInfoTableModel::flags(const QModelIndex &index) const
{
    if (!index.isValid())
        return Qt::NoItemFlags;

    TableViewRow *data = m_TableViewRowDatas.at(index.row());
    Qt::ItemFlags f = Qt::ItemIsSelectable | Qt::ItemIsEnabled;

    switch(index.column()){
    case static_cast<quint16>(CITM_COL::updateTarget):{
        if(data->State == static_cast<quint16>(State::UPLOADING) ||
           data->State == static_cast<quint16>(State::DOWNLOADING)){
            return Qt::NoItemFlags;
        }
        f |= Qt::ItemIsEditable;   // 핵심
    }break;
    default: break;
    }

    return f;
}

/*
    method
*/
void ClientInfoTableModel::Init()
{

}

void ClientInfoTableModel::SortModel(int std)
{
    auto cmp_ID = [](const TableViewRow *a, const TableViewRow *b){
        return a->ClientID < b->ClientID;
    };
    auto cmp_IP = [](const TableViewRow *a, const TableViewRow *b){
        if(a->IP == b->IP)
            return a->Port < b->Port;
        return a->IP > b->IP;
    };
    auto cmp_Port = [](const TableViewRow *a, const TableViewRow *b){
        return a->Port < b->Port;
    };

    using cmpFunc = std::function<bool(const TableViewRow*, const TableViewRow*)>;
    static const cmpFunc funcTable[] = {
        cmp_ID,
        cmp_IP,
        cmp_Port
    };

    //(this->*funcTable[std])();
    std::make_heap(m_TableViewRowDatas.begin(), m_TableViewRowDatas.end(), funcTable[std]); // STL 힙으로 변환(기본 max-heap)
    std::sort_heap(m_TableViewRowDatas.begin(), m_TableViewRowDatas.end(), funcTable[std]); // 힙 정렬

    // QHash index 값 갱신
    for(int i = 0; i < (int)m_TableViewRowDatas.size(); i++){
        m_RowIdxByTableViewRowData[m_TableViewRowDatas[i]] = i;
    }
}

// getter, setter
QVector<TableViewRow*>* ClientInfoTableModel::getPtrTalbeViewRowDatas()
{
    return &m_TableViewRowDatas;
}
