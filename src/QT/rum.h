#ifndef RUM_H
#define RUM_H

#include <QMainWindow>
//#include <QDesktopWidget>
#include <QScreen>
#include <QGuiApplication>
//#include <QtGui>
#include <QThread>
#include <QListView>
#include <QFileInfo>
#include <QShowEvent>
#include <QCloseEvent>

QT_BEGIN_NAMESPACE
namespace Ui { class RUM; }
QT_END_NAMESPACE

class Server;
class ClientInfoTableModel;
class RUM : public QMainWindow
{
    Q_OBJECT

public:
    RUM(QWidget *parent = nullptr);
    ~RUM();

signals:
    void openServer();
    void closeServer();
    void sortModel(int std);
    void openFile(int row, const QFileInfo &fileinfo, int ftpMode);
    void openAllFile(const QFileInfo &fileinfo, int ftpMode);
    void startUpdate(int row);
    void stopUpdate(int row);
    void startAllUpdate();
    void stopAllUpdate();
    void startDownload(int row);
    void stopDownload(int row);
    void startAllDownload();
    void stopAllDownload();
    void changeUpdateTarget(int row, int index);
    void changeAllUpdateTarget(int index);
    void changeActiveState(int row, bool state);
    void changeAllActiveState(bool state);

private slots:
    void on_pushButton_All_OpenFile_clicked();
    void on_pushButton_All_Start_clicked();
    void on_pushButton_All_Stop_clicked();
    void on_comboBox_All_UpdateTarget_currentIndexChanged(int index);
    void on_pushButton_All_Active_clicked();
    void on_pushButton_All_Inactive_clicked();

public slots:   // custom
    void onTableViewClientInfo_ContextMenu(const QPoint &pos);
    void onGroupBoxAllControl_ContextMenu(const QPoint &pos);
    void onSetNetworkStatus(bool state);
    void onSetNetworkInfo(QString ip, quint16 port);
    void onClickedOpenFileButton(int row);
    void onFileSelectedOpenFileButton(int row, QString file, int ftpMode);
    void onFileSelectedAllOpenFileButton(QString file, int ftpMode);

    void onClickedStartButton(int row);
    void onClickedStopButton(int row);
    void onChangedIndexComboBox(int row, int index);
    void onCheckStateChangedCheckBox(int row, bool checked);

private:    // override
    void showEvent(QShowEvent *event) override;
    void closeEvent(QCloseEvent* e) override;

private:
    Ui::RUM *ui;
    QThread* m_serverThread;
    Server *m_server;
    ClientInfoTableModel *m_clientinfotablemodel;

    quint16 m_DPI_Width = 1920;
    quint16 m_DPI_Height = 1080;

    QString m_strName_Program = "Remote Update Manager";

public:
    void Init();
    void InitWidget();
    void InitMember();
    void InitSignalSlot();
    void InitResolution();
    void SetResolution(int width, int height);
    void SetFont(double scale);

    // getter, setter
    Server* getPtrServer();
    ClientInfoTableModel* getPtrClientInfoTableModel();

};
#endif // RUM_H
