#ifndef CLIENTINFOTABLEMODEL_H
#define CLIENTINFOTABLEMODEL_H

#include <QObject>
#include <QAbstractTableModel>
#include <QFileInfo>
#include "define_public.h"

class RUM;
class ClientInfoTableModel : public QAbstractTableModel
{
    Q_OBJECT

public:
    ClientInfoTableModel(RUM *parent);
    ~ClientInfoTableModel();

signals:
    void OpenFile(quint32 clientID, const QFileInfo fileinfo, int ftpMode);
    void CloseFile(quint32 clientID);
    void StartUpdate(quint32 clientID, quint8 updateTarget);
    void StopUpdate(quint32 clientID);
    void StartDownload(quint32 clientID, quint8 updateTarget);
    void StopDownload(quint32 clientID);

public slots:
    void onSortModel(int std);
    void onAddClientInfoToTable(quint32 clientID, QString IP, quint16 Port);
    void onRemoveClientInfoFromTable(quint32 clientID);
    void onOpenFile(int row, const QFileInfo &fileinfo, int ftpMode);
    void onOpenAllFile(const QFileInfo &fileinfo, int ftpMode);
    void onStartUpdate(int row);
    void onStopUpdate(int row);
    void onStartAllUpdate();
    void onStopAllUpdate();
    void onStartDownload(int row);
    void onStopDownload(int row);
    void onStartAllDownload();
    void onStopAllDownload();
    void onChangeUpdateTarget(int row, int index);
    void onChangeAllUpdateTarget(int index);
    void onChangeActiveState(int row, bool state);
    void onChangeAllActiveState(bool state);
    void onUpdateFileInfo(quint32 clientID, const QFileInfo fileinfo);
    void onUpdateProgress(quint32 clientID, quint32 total, quint32 count);
    void onUpdateState(quint32 clientID, quint16 state);
    void onUpdateTableViewRowData(quint32 clientID, int col, const QVector<int> &role);

public: // override
    int rowCount(const QModelIndex &modelindex) const override;
    int columnCount(const QModelIndex &modelindex) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;

private:
    RUM *m_parent;
    QVector<TableViewRow*> m_TableViewRowDatas;
    QHash<TableViewRow*, int> m_RowIdxByTableViewRowData;
    QHash<int, TableViewRow*> m_TableViewRowDataByClientID;

public:
    void Init();
    void SortModel(int std);

    // getter, setter
    QVector<TableViewRow*>* getPtrTalbeViewRowDatas();
};

#endif // CLIENTINFOTABLEMODEL_H
