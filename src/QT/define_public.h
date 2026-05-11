#ifndef DEFINE_PUBLIC_H
#define DEFINE_PUBLIC_H

#include <QString>
#include <QMetaType>
#include "comm_protocol.h"

typedef short qint16;
typedef int qint32;
typedef long long qint64;
typedef unsigned short quint16;
typedef unsigned int quint32;
typedef unsigned long long quint64;

#define SOCKET_ERROR -1;
#define HeartBeatTimeout 5

enum class CITM_COL
{
    ClientID,
    IP,
    PORT,
    Filename,
    Filesize,
    FileOpenButton_Widget,
    TotalProgress,
    CountProgress,
    UpdateProgressbar_Widget,
    UpdateStartButton_Widget,
    UpdateStopButton_Widget,
    updateTarget,
    State,
    ActiveState,
    CITM_COL_LEN
};

enum class CITM_ROLE
{
    TotalProgress = Qt::UserRole + 1,
    CountProgress,
    CITM_ROLE_LEN
};

typedef struct TableViewRow
{
    quint32 ClientID = 0;
    QString IP;
    quint16 Port = 0;
    QString fileName;
    quint32 fileSize = 0;
    quint32 TotalProgress = -1;
    quint32 CountProgress = 0;
    quint8 updateTarget = 0;
    quint16 State = 0;
    bool ActiveState = true;
}TableViewRow;

enum class ContextMenuType
{
    Resolution,
    Sort,
    LEN
};

typedef struct ContextMenuInfo
{
    int index;
    ContextMenuType type;
}ContextMenuInfo;

Q_DECLARE_METATYPE(ContextMenuInfo)
Q_DECLARE_METATYPE(STC_COMM_HDLC_RECV)

enum class UpdateTarget
{
    BAT_06A,
    BAT_12A,
    BAT_18A,
    MCU,
    LOG,
    LCD,
    LEN
};

enum class FtpMode
{
    UPDATE,
    DOWNLOAD,
    LEN
};

enum class State
{
    NONE,
    UPLOADING,
    DOWNLOADING,
    LEN
};

#endif // DEFINE_PUBLIC_H
