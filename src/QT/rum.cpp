#include "rum.h"
#include "ui_rum.h"
#include "server.h"
#include "clientinfotablemodel.h"
#include "progressbardelegate.h"
#include "buttondelegate.h"
#include "comboboxdelegate.h"
#include "checkboxdelegate.h"
#include "define_public.h"
#include <QFileDialog>

RUM::RUM(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::RUM)
    , m_serverThread(nullptr)
    , m_server(nullptr)
    , m_clientinfotablemodel(nullptr)
{
    ui->setupUi(this);
    Init();
}

RUM::~RUM()
{
    delete ui;
}

/*
    event slot
*/
void RUM::on_pushButton_All_OpenFile_clicked()
{
    uint8_t idx = ui->comboBox_All_UpdateTarget->currentIndex();

    FtpMode ftpMode[static_cast<uint8_t>(UpdateTarget::LEN)] = {
        FtpMode::UPDATE,
        FtpMode::UPDATE,
        FtpMode::UPDATE,
        FtpMode::UPDATE,
        FtpMode::DOWNLOAD,
        FtpMode::UPDATE
    };

    switch(ftpMode[idx]){
    case FtpMode::UPDATE:{
        QFileDialog* dlg = new QFileDialog(this);
        dlg->setAttribute(Qt::WA_DeleteOnClose);
        dlg->setWindowTitle(tr("Select Binary File"));
        dlg->setDirectory(QDir::currentPath());
        dlg->setNameFilter(tr("Binary Files (*.bin)"));
        dlg->setFileMode(QFileDialog::ExistingFile);

        connect(dlg, &QFileDialog::fileSelected, this, [=](const QString& filePath){
            onFileSelectedAllOpenFileButton(filePath, (int)FtpMode::UPDATE);
        });

        dlg->open();
    }   break;
    case FtpMode::DOWNLOAD:{
        QFileDialog* dlg = new QFileDialog(this);
        dlg->setAttribute(Qt::WA_DeleteOnClose);
        dlg->setWindowTitle(tr("Select Directory"));
        dlg->setDirectory(QDir::currentPath());
        dlg->setFileMode(QFileDialog::Directory);
        dlg->setOption(QFileDialog::ShowDirsOnly, true);

        connect(dlg, &QFileDialog::accepted, this, [=]() {
            QString dirPath = dlg->selectedFiles().first();
            onFileSelectedAllOpenFileButton(dirPath, (int)FtpMode::DOWNLOAD);
        });

        dlg->open();
    }   break;
    default:
        break;
    }
}

void RUM::on_pushButton_All_Start_clicked()
{
    uint8_t idx = ui->comboBox_All_UpdateTarget->currentIndex();

    FtpMode ftpMode[static_cast<uint8_t>(UpdateTarget::LEN)] = {
        FtpMode::UPDATE,
        FtpMode::UPDATE,
        FtpMode::UPDATE,
        FtpMode::UPDATE,
        FtpMode::DOWNLOAD,
        FtpMode::UPDATE
    };

    switch(ftpMode[idx]){
    case FtpMode::UPDATE:{
        emit startAllUpdate();
    }   break;
    case FtpMode::DOWNLOAD:{
        emit startAllDownload();
    }   break;
    default:
        break;
    }
}

void RUM::on_pushButton_All_Stop_clicked()
{
    uint8_t idx = ui->comboBox_All_UpdateTarget->currentIndex();

    FtpMode ftpMode[static_cast<uint8_t>(UpdateTarget::LEN)] = {
        FtpMode::UPDATE,
        FtpMode::UPDATE,
        FtpMode::UPDATE,
        FtpMode::UPDATE,
        FtpMode::DOWNLOAD,
        FtpMode::UPDATE
    };

    switch(ftpMode[idx]){
    case FtpMode::UPDATE:{
        emit stopAllUpdate();
    }   break;
    case FtpMode::DOWNLOAD:{
        emit stopAllDownload();
    }   break;
    default:
        break;
    }
}

void RUM::on_comboBox_All_UpdateTarget_currentIndexChanged(int index)
{
    emit changeAllUpdateTarget(index);
}

void RUM::on_pushButton_All_Active_clicked()
{
    emit changeAllActiveState(true);
}

void RUM::on_pushButton_All_Inactive_clicked()
{
    emit changeAllActiveState(false);
}

/*
    custom slot
*/
void RUM::onTableViewClientInfo_ContextMenu(const QPoint &pos)
{
    QTableView *tableView = ui->tableView_ClientInfo;
//    QModelIndex index = tableView->indexAt(pos);
//    if (!index.isValid()) return;

    QMenu menu(this);
    QMenu *resMenu = menu.addMenu("Res.");
    QMenu *sortMenu = menu.addMenu("Sort");
    QAction *actionsRes[3];
    QAction *actionsSort[3];
    QString strRes[3] = {"3840 x 2160", "2560 x 1440", "1920 x 1080"};
    QString strSortStd[3] = {"ID", "IP", "Port"};

    for (int i = 0; i < 3; ++i) {
        actionsRes[i] = resMenu->addAction(strRes[i]);
        actionsRes[i]->setData(QVariant::fromValue(ContextMenuInfo{i, ContextMenuType::Resolution}));   // ⭐ 핵심
    }

    for (int i = 0; i < 3; ++i) {
        actionsSort[i] = sortMenu->addAction(strSortStd[i]);
        actionsSort[i]->setData(QVariant::fromValue(ContextMenuInfo{i, ContextMenuType::Sort}));   // ⭐ 핵심
    }

    QAction *selected = menu.exec(tableView->viewport()->mapToGlobal(pos));
    if (!selected) return;

    ContextMenuInfo info = selected->data().value<ContextMenuInfo>();
    switch(info.type){
    case ContextMenuType::Resolution:{
        int HDPI[3] = {3840, 2560, 1920};
        int VDPI[3] = {2160, 1440, 1080};
        SetResolution(HDPI[info.index], VDPI[info.index]);
    }   break;
    case ContextMenuType::Sort:
        emit sortModel(info.index);
        break;
    default:
        break;
    }
}

void RUM::onGroupBoxAllControl_ContextMenu(const QPoint &pos)
{
    return;
    QMenu menu;
    QGroupBox *groupBox = ui->groupBox_AllControl;
    QString strOptions[2] = {"", ""};
    QAction *action1 = menu.addAction(strOptions[0]);
    QAction *selected = menu.exec(groupBox->mapToGlobal(pos));

    if (selected == action1) {
        // 처리

    }
}

void RUM::onSetNetworkStatus(bool state)
{
    QString arrStyleSheet_led[2] =
    {
        "border-radius: 20px;min-height: 40px;min-width: 40px;background-color: rgb(255,0,0);",
        "border-radius: 20px;min-height: 40px;min-width: 40px;background-color: rgb(0,255,0);"
    };

    ui->ledwidget_NetworkStatus->setStyleSheet(arrStyleSheet_led[state]);
}

void RUM::onSetNetworkInfo(QString ip, quint16 port)
{
    ui->lineEdit_ServerIP->setText(ip);
    ui->spinBox_ServerPort->setValue(port);
}

void RUM::onClickedOpenFileButton(int row)
{
    QVector<TableViewRow*> *TableViewRowDatas = m_clientinfotablemodel->getPtrTalbeViewRowDatas();
    TableViewRow *data = TableViewRowDatas->at(row);
    uint8_t idx = data->updateTarget;

    FtpMode ftpMode[static_cast<uint8_t>(UpdateTarget::LEN)] = {
        FtpMode::UPDATE,
        FtpMode::UPDATE,
        FtpMode::UPDATE,
        FtpMode::UPDATE,
        FtpMode::DOWNLOAD,
        FtpMode::UPDATE
    };

    switch(ftpMode[idx]){
    case FtpMode::UPDATE:{
        QFileDialog* dlg = new QFileDialog(this);
        dlg->setAttribute(Qt::WA_DeleteOnClose);
        dlg->setWindowTitle(tr("Select Binary File"));
        dlg->setDirectory(QDir::currentPath());
        dlg->setNameFilter(tr("Binary Files (*.bin)"));
        dlg->setFileMode(QFileDialog::ExistingFile);

        connect(dlg, &QFileDialog::fileSelected, this, [=](const QString& filePath){
            onFileSelectedOpenFileButton(row, filePath, (int)FtpMode::UPDATE);
        });

        dlg->open();
    }   break;
    case FtpMode::DOWNLOAD:{
        QFileDialog* dlg = new QFileDialog(this);
        dlg->setAttribute(Qt::WA_DeleteOnClose);
        dlg->setWindowTitle(tr("Select Directory"));
        dlg->setDirectory(QDir::currentPath());
        dlg->setFileMode(QFileDialog::Directory);
        dlg->setOption(QFileDialog::ShowDirsOnly, true);

        connect(dlg, &QFileDialog::accepted, this, [=]() {
            QString dirPath = dlg->selectedFiles().first();
            onFileSelectedOpenFileButton(row, dirPath, (int)FtpMode::DOWNLOAD);
        });

        dlg->open();
    }   break;
    default:
        break;
    }
}

void RUM::onFileSelectedOpenFileButton(int row, QString file, int ftpMode)
{
    if(!file.isEmpty()){
        QFileInfo info(file);
        emit openFile(row, info, ftpMode);
        QDir::setCurrent(info.path());
    }
}

void RUM::onFileSelectedAllOpenFileButton(QString file, int ftpMode)
{
    if(!file.isEmpty()){
        QFileInfo info(file);
        emit openAllFile(info, ftpMode);
        QDir::setCurrent(info.path());
    }
}

void RUM::onClickedStartButton(int row)
{
    QVector<TableViewRow*> *TableViewRowDatas = m_clientinfotablemodel->getPtrTalbeViewRowDatas();
    TableViewRow *data = TableViewRowDatas->at(row);
    uint8_t idx = data->updateTarget;

    FtpMode ftpMode[static_cast<uint8_t>(UpdateTarget::LEN)] = {
        FtpMode::UPDATE,
        FtpMode::UPDATE,
        FtpMode::UPDATE,
        FtpMode::UPDATE,
        FtpMode::DOWNLOAD,
        FtpMode::UPDATE
    };

    switch(ftpMode[idx]){
    case FtpMode::UPDATE:{
        emit startUpdate(row);
    }   break;
    case FtpMode::DOWNLOAD:{
        emit startDownload(row);
    }   break;
    default:
        break;
    }
}

void RUM::onClickedStopButton(int row)
{
    QVector<TableViewRow*> *TableViewRowDatas = m_clientinfotablemodel->getPtrTalbeViewRowDatas();
    TableViewRow *data = TableViewRowDatas->at(row);
    uint8_t idx = data->updateTarget;

    FtpMode ftpMode[static_cast<uint8_t>(UpdateTarget::LEN)] = {
        FtpMode::UPDATE,
        FtpMode::UPDATE,
        FtpMode::UPDATE,
        FtpMode::UPDATE,
        FtpMode::DOWNLOAD,
        FtpMode::UPDATE
    };

    switch(ftpMode[idx]){
    case FtpMode::UPDATE:{
        emit stopUpdate(row);
    }   break;
    case FtpMode::DOWNLOAD:{
        emit stopDownload(row);
    }   break;
    default:
        break;
    }
}

void RUM::onChangedIndexComboBox(int row, int index)
{
    emit changeUpdateTarget(row, index);
}

void RUM::onCheckStateChangedCheckBox(int row, bool checked)
{
    emit changeActiveState(row, checked);
}

/*
    override
*/
void RUM::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
}

void RUM::closeEvent(QCloseEvent* e)
{
    if(m_server){
        QMetaObject::invokeMethod(m_server, "onCloseServer", Qt::QueuedConnection);
    }

    if (m_serverThread) {
        m_serverThread->wait();
    };

    if(m_clientinfotablemodel)
        m_clientinfotablemodel->deleteLater();

    QMainWindow::closeEvent(e);
}

/*
    member
*/
void RUM::Init()
{
    // 빌드 날짜 프로그램 타이틀바에 표시
    this->setWindowTitle(QString::asprintf("%s (ver %s %s)", m_strName_Program.toLocal8Bit().data(), __DATE__, __TIME__));

    InitWidget();
    InitMember();
    InitSignalSlot();
    InitResolution();
}

void RUM::InitWidget()
{
    ui->tableView_ClientInfo->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(ui->tableView_ClientInfo, &QTableView::customContextMenuRequested,
            this, &RUM::onTableViewClientInfo_ContextMenu);

    ui->groupBox_AllControl->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(ui->groupBox_AllControl, &QWidget::customContextMenuRequested,
            this, &RUM::onGroupBoxAllControl_ContextMenu);

    ui->comboBox_All_UpdateTarget->setEditable(true);   // ⭐ 핵심
    ui->comboBox_All_UpdateTarget->lineEdit()->setAlignment(Qt::AlignCenter);
    ui->comboBox_All_UpdateTarget->addItems({"06A", "12A", "18A", "MCU", "LOG", "LCD"});
    ui->comboBox_All_UpdateTarget->lineEdit()->setReadOnly(true); // 입력은 막고 선택만
    //((QListView *)(ui->comboBox_All_UpdateTarget->view()))->setRowHidden(4, true);
}

void RUM::InitMember()
{
    m_server = new Server(this);
    if(m_server){       
        m_serverThread = new QThread();
        m_server->moveToThread(m_serverThread);
        connect(m_serverThread, &QThread::started, m_server, &Server::onOpenServer);
        connect(m_serverThread, &QThread::finished, m_server, &QObject::deleteLater);
        connect(m_serverThread, &QThread::finished, m_serverThread, &QObject::deleteLater);
        m_serverThread->start();
    }

    // TableView
    m_clientinfotablemodel = new ClientInfoTableModel(this);
    if(m_clientinfotablemodel){
        ui->tableView_ClientInfo->setModel(m_clientinfotablemodel);

        auto *progressBar = new ProgressbarDelegate(this);
        auto *openfileBtn = new ButtonDelegate("Open File", this);
        auto *startBtn = new ButtonDelegate("Start", this);
        auto *stopBtn  = new ButtonDelegate("Stop", this);
        auto *comboBox = new ComboBoxDelegate(this);
        auto *checkBox = new CheckBoxDelegate(this);
        ui->tableView_ClientInfo->setItemDelegateForColumn(static_cast<quint16>(CITM_COL::UpdateProgressbar_Widget), progressBar);
        ui->tableView_ClientInfo->setItemDelegateForColumn(static_cast<quint16>(CITM_COL::FileOpenButton_Widget), openfileBtn);
        ui->tableView_ClientInfo->setItemDelegateForColumn(static_cast<quint16>(CITM_COL::UpdateStartButton_Widget), startBtn);
        ui->tableView_ClientInfo->setItemDelegateForColumn(static_cast<quint16>(CITM_COL::UpdateStopButton_Widget), stopBtn);
        ui->tableView_ClientInfo->setItemDelegateForColumn(static_cast<quint16>(CITM_COL::updateTarget), comboBox);
        ui->tableView_ClientInfo->setItemDelegateForColumn(static_cast<quint16>(CITM_COL::ActiveState), checkBox);

        ui->tableView_ClientInfo->setColumnHidden(static_cast<quint16>(CITM_COL::TotalProgress), true);
        ui->tableView_ClientInfo->setColumnHidden(static_cast<quint16>(CITM_COL::CountProgress), true);
        ui->tableView_ClientInfo->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        ui->tableView_ClientInfo->verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);
        ui->tableView_ClientInfo->verticalHeader()->setDefaultSectionSize(50);
        ui->tableView_ClientInfo->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::SelectedClicked);

        connect(openfileBtn, &ButtonDelegate::clicked, this, &RUM::onClickedOpenFileButton);
        connect(startBtn, &ButtonDelegate::clicked, this, &RUM::onClickedStartButton);
        connect(stopBtn, &ButtonDelegate::clicked, this, &RUM::onClickedStopButton);
        connect(comboBox, &ComboBoxDelegate::comboChangedIndex, this, &RUM::onChangedIndexComboBox);
        connect(checkBox, &CheckBoxDelegate::checkStateChanged, this, &RUM::onCheckStateChangedCheckBox);
    }  
}

void RUM::InitSignalSlot()
{
    connect(this, &RUM::openServer,
            m_server, &Server::onOpenServer, Qt::QueuedConnection);
    connect(this, &RUM::closeServer,
            m_server, &Server::onCloseServer, Qt::QueuedConnection);

    // model to viewmodel
    connect(m_server, &Server::addClientInfoToTable,
            m_clientinfotablemodel, &ClientInfoTableModel::onAddClientInfoToTable, Qt::QueuedConnection);
    connect(m_server, &Server::removeClientInfoFromTable,
            m_clientinfotablemodel, &ClientInfoTableModel::onRemoveClientInfoFromTable, Qt::QueuedConnection);
    connect(m_server, &Server::updateFileInfo,
            m_clientinfotablemodel, &ClientInfoTableModel::onUpdateFileInfo, Qt::QueuedConnection);
    connect(m_server, &Server::updateProgress,
            m_clientinfotablemodel, &ClientInfoTableModel::onUpdateProgress, Qt::QueuedConnection);
    connect(m_server, &Server::updateState,
            m_clientinfotablemodel, &ClientInfoTableModel::onUpdateState, Qt::QueuedConnection);

    // viewmodel to model
    connect(m_clientinfotablemodel, &ClientInfoTableModel::OpenFile,
            m_server, &Server::onOpenFile, Qt::QueuedConnection);
    connect(m_clientinfotablemodel, &ClientInfoTableModel::CloseFile,
            m_server, &Server::onCloseFile, Qt::QueuedConnection);
    connect(m_clientinfotablemodel, &ClientInfoTableModel::StartUpdate,
            m_server, &Server::onStartUpdate, Qt::QueuedConnection);
    connect(m_clientinfotablemodel, &ClientInfoTableModel::StopUpdate,
            m_server, &Server::onStopUpdate, Qt::QueuedConnection);
    connect(m_clientinfotablemodel, &ClientInfoTableModel::StartDownload,
            m_server, &Server::onStartDownload, Qt::QueuedConnection);
    connect(m_clientinfotablemodel, &ClientInfoTableModel::StopDownload,
            m_server, &Server::onStopDownload, Qt::QueuedConnection);

    // view to viewmodel
    connect(this, &RUM::sortModel,
            m_clientinfotablemodel, &ClientInfoTableModel::onSortModel);
    connect(this, &RUM::openFile,
            m_clientinfotablemodel, &ClientInfoTableModel::onOpenFile);
    connect(this, &RUM::openAllFile,
            m_clientinfotablemodel, &ClientInfoTableModel::onOpenAllFile);
    connect(this, &RUM::startUpdate,
            m_clientinfotablemodel, &ClientInfoTableModel::onStartUpdate);
    connect(this, &RUM::startAllUpdate,
            m_clientinfotablemodel, &ClientInfoTableModel::onStartAllUpdate);
    connect(this, &RUM::stopUpdate,
            m_clientinfotablemodel, &ClientInfoTableModel::onStopUpdate);
    connect(this, &RUM::stopAllUpdate,
            m_clientinfotablemodel, &ClientInfoTableModel::onStopAllUpdate);
    connect(this, &RUM::startDownload,
            m_clientinfotablemodel, &ClientInfoTableModel::onStartDownload);
    connect(this, &RUM::startAllDownload,
            m_clientinfotablemodel, &ClientInfoTableModel::onStartAllDownload);
    connect(this, &RUM::stopDownload,
            m_clientinfotablemodel, &ClientInfoTableModel::onStopDownload);
    connect(this, &RUM::stopAllDownload,
            m_clientinfotablemodel, &ClientInfoTableModel::onStopAllDownload);
    connect(this, &RUM::changeUpdateTarget,
            m_clientinfotablemodel, &ClientInfoTableModel::onChangeUpdateTarget);
    connect(this, &RUM::changeAllUpdateTarget,
            m_clientinfotablemodel, &ClientInfoTableModel::onChangeAllUpdateTarget);
    connect(this, &RUM::changeActiveState,
            m_clientinfotablemodel, &ClientInfoTableModel::onChangeActiveState);
    connect(this, &RUM::changeAllActiveState,
            m_clientinfotablemodel, &ClientInfoTableModel::onChangeAllActiveState);
}

void RUM::InitResolution()
{
#if 0
    QScreen *screen = QGuiApplication::primaryScreen();
    if (screen)
    {
        double width_org = m_DPI_Width, height_org = m_DPI_Height;
        double width_cur = 0, height_cur = 0;
        double wratio = 0, hratio = 0;

        QRect geometry = screen->geometry();
        width_cur  = (double)geometry.width();
        height_cur = (double)geometry.height();
        wratio = width_cur / width_org;
        hratio = height_cur / height_org;
        if(wratio < 1 || hratio < 1) return;

        QList<QWidget*> widgets = QApplication::allWidgets();
        for (QWidget *w : widgets)
        {
            QRect rect_org, rect_cur;
            rect_org = w->geometry();
            rect_cur.setLeft(qRound((double)rect_org.left() * wratio));
            rect_cur.setRight(qRound((double)rect_org.right() * wratio));
            rect_cur.setTop(qRound((double)rect_org.top() * hratio));
            rect_cur.setBottom(qRound((double)rect_org.bottom() * hratio));
            w->setGeometry(rect_cur);
        }

        m_DPI_Width = (quint16)width_cur;
        m_DPI_Height = (quint16)height_cur;
    }
#else
    QScreen *screen = QGuiApplication::primaryScreen();
    if (!screen)
        return;

    QRect geometry = screen->geometry();

    double width_cur  = geometry.width();
    double height_cur = geometry.height();

    double width_org  = m_DPI_Width;
    double height_org = m_DPI_Height;

    if (width_org <= 0 || height_org <= 0)
        return;

    double wratio = width_cur  / width_org;
    double hratio = height_cur / height_org;

    QList<QWidget*> widgets = QApplication::allWidgets();

    for (QWidget *w : widgets)
    {
        if (!w) continue;

        QRect r = w->geometry();

        QRect scaled(
            qRound(r.x() * wratio),
            qRound(r.y() * hratio),
            qRound(r.width() * wratio),
            qRound(r.height() * hratio)
        );

        w->setGeometry(scaled);
    }

    QTimer::singleShot(100, this, [this, wratio, hratio](){
       SetFont((double)qMin(wratio, hratio));
    });

    m_DPI_Width  = static_cast<quint16>(width_cur);
    m_DPI_Height = static_cast<quint16>(height_cur);
#endif
}

void RUM::SetResolution(int width, int height)
{
#if 0
    setVisible(false);
    double width_org = m_DPI_Width, height_org = m_DPI_Height;
    double width_cur = width, height_cur = height;
    double wratio = 0, hratio = 0;

    wratio = width_cur / width_org;
    hratio = height_cur / height_org;

    QList<QWidget*> widgets = QApplication::allWidgets();
    for (QWidget *w : widgets)
    {
        QRect rect_org, rect_cur;
        rect_org = w->geometry();
        rect_cur.setLeft(qRound((double)rect_org.left() * wratio));
        rect_cur.setRight(qRound((double)rect_org.right() * wratio));
        rect_cur.setTop(qRound((double)rect_org.top() * hratio));
        rect_cur.setBottom(qRound((double)rect_org.bottom() * hratio));
        w->setGeometry(rect_cur);
    }

    m_DPI_Width = (quint16)width;
    m_DPI_Height = (quint16)height;
    setVisible(true);
    move(0, 0);
#else
    this->setVisible(false);

    QScreen *screen = QGuiApplication::primaryScreen();
    double dpr = screen->devicePixelRatio();

    // 물리 → 논리 변환
    double width_logical  = width  / dpr;
    double height_logical = height / dpr;

    double wratio = width_logical  / m_DPI_Width;
    double hratio = height_logical / m_DPI_Height;

    QList<QWidget*> widgets = this->findChildren<QWidget*>();
    widgets.append(this);

    for (QWidget *w : widgets)
    {
        if (!w) continue;
        // -------------------------
        // geometry scaling
        // -------------------------
        QRect r = w->geometry();

        QRect scaled(
            qRound(r.x() * wratio),
            qRound(r.y() * hratio),
            qRound(r.width() * wratio),
            qRound(r.height() * hratio)
        );

        w->setGeometry(scaled);
    }

    // 비율 혼합 (가로/세로 중 작은 값 기준 안정화)
    SetFont((double)qMin(wratio, hratio));

    m_DPI_Width  = width_logical;
    m_DPI_Height = height_logical;

    this->setVisible(true);
    this->move(0, 0);
#endif
}

void RUM::SetFont(double scale)
{
    QList<QWidget*> widgets = this->findChildren<QWidget*>();
    widgets.append(this);

    for (QWidget *w : widgets)
    {
        if (!w) continue;
        // -------------------------
        // FONT scaling (추가 부분)
        // -------------------------
        QFont f = w->font();

        if (f.pointSize() > 0)
        {
            f.setPointSize(qRound((double)f.pointSize() * scale));
            w->setFont(f);
        }
    }
}

/*
    getter, setter
*/
Server* RUM::getPtrServer()
{
    return m_server;
}

ClientInfoTableModel* RUM::getPtrClientInfoTableModel()
{
    return m_clientinfotablemodel;
}

