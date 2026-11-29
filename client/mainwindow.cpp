#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QFile>
#include <QDir>
#include <QFileInfo>
#include <QHeaderView>
#include <cstdio>
#include <cstring>
#include <fstream>

namespace {

PacketBuffer ToPacketBuffer(const QByteArray& data)
{
    PacketBuffer result;
    result.reserve(static_cast<std::size_t>(data.size()));
    for (char value : data)
        result.push_back(static_cast<std::uint8_t>(static_cast<unsigned char>(value)));
    return result;
}

template <typename T>
bool SendRequest(IKernel* kernel, std::uint16_t type, const T& request)
{
    PacketBuffer payload;
    return NetProtocol::EncodePayload(request, payload) && kernel->SendPacket(type, payload);
}

void CopyText(char* destination, std::size_t capacity, const QByteArray& source)
{
    if (capacity == 0) return;
    std::snprintf(destination, capacity, "%s", source.constData());
}

}

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent),
      ui(new Ui::MainWindow),
      m_pKernel(new Kernel)
{
    ui->setupUi(this);
    const QString serverIp = qEnvironmentVariable("NETDISK_SERVER_IP", "127.0.0.1");
    bool portOk = false;
    const quint16 serverPort = qEnvironmentVariable("NETDISK_SERVER_PORT", "8899").toUShort(&portOk);
    if (!portOk || !m_pKernel->Connect(serverIp.toLocal8Bit().constData(), static_cast<short>(serverPort)))
        QMessageBox::critical(this, "result", "connect error");

    m_pLogin = new login(m_pKernel);
    m_pLogin->setWindowTitle("登录");
    m_pLogin->setWindowIcon(QIcon(":/cs2.jpg"));
    m_pLogin->show();

    setWindowTitle("网盘");
    setWindowIcon(QIcon(":/cs2.jpg"));
    connect(static_cast<Kernel*>(m_pKernel), &Kernel::LoginRs,
            this, &MainWindow::LoginRs, Qt::QueuedConnection);
    connect(static_cast<Kernel*>(m_pKernel), &Kernel::GetFileListRs,
            this, &MainWindow::GetFileListRs, Qt::QueuedConnection);
    connect(static_cast<Kernel*>(m_pKernel), &Kernel::UploadFileInfoRs,
            this, &MainWindow::UploadFileInfoRs, Qt::QueuedConnection);
    connect(static_cast<Kernel*>(m_pKernel), &Kernel::Select,
            this, &MainWindow::Select, Qt::QueuedConnection);
    connect(static_cast<Kernel*>(m_pKernel), &Kernel::SharedLink,
            this, &MainWindow::SharedLinkRs, Qt::QueuedConnection);
    connect(static_cast<Kernel*>(m_pKernel), &Kernel::GetLink,
            this, &MainWindow::GetLinkRs, Qt::QueuedConnection);
    connect(static_cast<Kernel*>(m_pKernel), &Kernel::DownloadFile,
            this, &MainWindow::DownloadFile, Qt::QueuedConnection);
}

MainWindow::~MainWindow()
{
    for (UploadFileInfo* info : m_lstUploadFileInfo) delete info;
    delete m_pLogin;
    delete m_pKernel;
    delete ui;
}

void MainWindow::showEvent(QShowEvent* event)
{
    QMainWindow::showEvent(event);
    ui->tableWidget->setColumnCount(3);
    ui->tableWidget->setHorizontalHeaderLabels({"文件名", "文件大小", "上传时间"});
    ui->tableWidget->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    ui->tableWidget->horizontalHeader()->setStyleSheet("background-color:transparent");
}

std::string MainWindow::fileDigest(const std::string& file)
{
    std::ifstream in(file, std::ios::binary);
    if (!in) return {};
    MD5 md5;
    char buffer[1024];
    while (in.read(buffer, sizeof(buffer)) || in.gcount() > 0)
        md5.update(buffer, in.gcount());
    return md5.toString();
}

void MainWindow::LoginRs(QByteArray payload)
{
    STRU_LOGIN_RS response;
    if (!NetProtocol::DecodePayload(ToPacketBuffer(payload), response)) return;
    if (response.szResult == _login_res_failde) {
        QMessageBox::warning(this, "登录结果", "用户或密码有误");
    } else if (response.szResult == _login_res_noexist) {
        QMessageBox::information(this, "登录结果", "用户不存在");
    } else {
        m_pLogin->hide();
        show();
        Id = response.szUserId;
        ui->tableWidget->setRowCount(0);
        STRU_GETFILELIST_RQ request;
        request.szUserId = Id;
        SendRequest(m_pKernel, _default_protocol_getfilelist_rq, request);
    }
}

void MainWindow::GetFileListRs(QByteArray payload)
{
    STRU_GETFILELIST_RS response;
    if (!NetProtocol::DecodePayload(ToPacketBuffer(payload), response)) return;
    for (std::uint32_t i = 0; i < response.szFileNum; ++i) {
        const int row = ui->tableWidget->rowCount();
        ui->tableWidget->insertRow(row);
        ui->tableWidget->setItem(row, 0, new QTableWidgetItem(QIcon(":/.png"), response.arrFileInfo[i].szFileName));
        ui->tableWidget->setItem(row, 1, new QTableWidgetItem(QString::number(response.arrFileInfo[i].szFileSize)));
        ui->tableWidget->setItem(row, 2, new QTableWidgetItem(response.arrFileInfo[i].szFileUploadTime));
    }
}

void MainWindow::UploadFileInfoRs(QByteArray payload)
{
    STRU_UPLOADFILEINFO_RS response;
    if (!NetProtocol::DecodePayload(ToPacketBuffer(payload), response)) return;

    UploadFileInfo* info = nullptr;
    auto iterator = m_lstUploadFileInfo.begin();
    for (; iterator != m_lstUploadFileInfo.end(); ++iterator) {
        if (std::strcmp(response.szFileMD5, (*iterator)->szFileMD5) == 0) {
            info = *iterator;
            break;
        }
    }
    if (!info) return;

    if (response.m_Result == _uploadfileinfo_repeat) {
        QMessageBox::warning(this, "提示", "文件已经上传过了");
        delete info;
        m_lstUploadFileInfo.erase(iterator);
        return;
    }

    if (response.m_Result == _uploadfileinfo_contuine || response.m_Result == _uploadfileinfo_normal) {
        QFile file(QString::fromLocal8Bit(info->szFilePath));
        if (!file.open(QIODevice::ReadOnly)) return;
        if (response.m_Result == _uploadfileinfo_contuine && !file.seek(response.m_Pos)) return;

        while (!file.atEnd()) {
            const QByteArray chunk = file.read(static_cast<qint64>(ONE_PAGE));
            if (chunk.isEmpty()) break;
            STRU_UPLOADFILECONTENT_RQ request;
            request.UserId = Id;
            request.FileId = response.fileId;
            request.m_FileNum = static_cast<std::uint32_t>(chunk.size());
            std::memcpy(request.m_FIleContent, chunk.constData(), static_cast<std::size_t>(chunk.size()));
            if (!SendRequest(m_pKernel, _default_protocol_uploadfilecontent_rq, request)) break;
        }
        file.close();
    }

    const int row = ui->tableWidget->rowCount();
    ui->tableWidget->insertRow(row);
    const QString fileName = QFileInfo(QString::fromLocal8Bit(info->szFilePath)).fileName();
    ui->tableWidget->setItem(row, 0, new QTableWidgetItem(QIcon(":/.png"), fileName));
    ui->tableWidget->setItem(row, 1, new QTableWidgetItem(QString::number(info->m_szFileSize)));
    ui->tableWidget->setItem(row, 2, new QTableWidgetItem(info->szFileUploadTime));
    delete info;
    m_lstUploadFileInfo.erase(iterator);
}

void MainWindow::Select(QByteArray payload)
{
    STRU_SELECTFILE_RS response;
    if (!NetProtocol::DecodePayload(ToPacketBuffer(payload), response)) return;
    for (std::uint32_t i = 0; i < response.szFileNum; ++i) {
        const int row = ui->tableWidget->rowCount();
        ui->tableWidget->insertRow(row);
        ui->tableWidget->setItem(row, 0, new QTableWidgetItem(QIcon(":/.png"), response.arrFileInfo[i].szFileName));
        ui->tableWidget->setItem(row, 1, new QTableWidgetItem(QString::number(response.arrFileInfo[i].szFileSize)));
        ui->tableWidget->setItem(row, 2, new QTableWidgetItem(response.arrFileInfo[i].szFileUploadTime));
    }
}

void MainWindow::SharedLinkRs(QByteArray payload)
{
    STRU_SHARELINK_RS response;
    if (!NetProtocol::DecodePayload(ToPacketBuffer(payload), response)) return;
    QMessageBox::information(this, "分享文件",
                             QString("分享文件：%1成功！提取码是：%2").arg(response.szFileName).arg(response.szCode));
}

void MainWindow::GetLinkRs(QByteArray payload)
{
    STRU_GETLINK_RS response;
    if (!NetProtocol::DecodePayload(ToPacketBuffer(payload), response)) return;
    if (response.szResult == _getlink_failed) {
        QMessageBox::warning(this, "结果", "此文件你已拥有请不要重复提取");
        return;
    }
    const int row = ui->tableWidget->rowCount();
    ui->tableWidget->insertRow(row);
    ui->tableWidget->setItem(row, 0, new QTableWidgetItem(QIcon(":/.png"), response.szFileName));
    ui->tableWidget->setItem(row, 1, new QTableWidgetItem(QString::number(response.szFileSize)));
    ui->tableWidget->setItem(row, 2, new QTableWidgetItem(response.szFileUploadTime));
}

void MainWindow::DownloadFile(QByteArray payload)
{
    STRU_DOWNLOADFILE_RS response;
    if (!NetProtocol::DecodePayload(ToPacketBuffer(payload), response)) return;
    if (response.m_fileNum == 0 && response.isLast) return;

    QFile file(QString::fromLocal8Bit(filepath.c_str()));
    if (!file.open(QIODevice::ReadWrite)) return;
    if (!file.seek(m_pos)) return;
    const qint64 written = file.write(response.m_FileContent, static_cast<qint64>(response.m_fileNum));
    if (written > 0) m_pos += written;
    file.close();
}

void MainWindow::on_action_triggered()
{
    const QString filePath = QFileDialog::getOpenFileName(this, tr("打开文件"), QDir::homePath(),
                                                          tr("All Files (*.*);;Images (*.png *.xpm *.jpg);;Text files (*.txt);;XML files (*.xml)"));
    if (filePath.isEmpty()) return;
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) return;
    const qint64 fileSize = file.size();
    file.close();

    const QString fileName = QFileInfo(filePath).fileName();
    const std::string md5 = fileDigest(filePath.toLocal8Bit().toStdString());
    const QString uploadTime = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");

    STRU_UPLOADFILEINFO_RQ request;
    CopyText(request.szFileMD5, MAX_SIZE, QByteArray::fromStdString(md5));
    CopyText(request.szFileName, MAX_SIZE, fileName.toUtf8());
    CopyText(request.szFileUploadTime, MAX_SIZE, uploadTime.toUtf8());
    request.szfileSize = fileSize;
    request.UserId = Id;

    auto* info = new UploadFileInfo;
    CopyText(info->szFilePath, FILE_PATH, filePath.toLocal8Bit());
    CopyText(info->szFileUploadTime, MAX_SIZE, uploadTime.toLocal8Bit());
    CopyText(info->szFileMD5, MAX_SIZE, QByteArray::fromStdString(md5));
    info->m_szFileSize = fileSize;
    info->m_pos = 0;
    m_lstUploadFileInfo.push_back(info);
    if (!SendRequest(m_pKernel, _default_protocol_uploadfileinfo_rq, request)) {
        m_lstUploadFileInfo.pop_back();
        delete info;
    }
}

void MainWindow::on_select_clicked()
{
    ui->tableWidget->setRowCount(0);
    STRU_SELECTFILE_RQ request;
    request.UserId = Id;
    CopyText(request.m_KeyWord, MAX_SIZE, ui->lineEdit->text().toUtf8());
    SendRequest(m_pKernel, _default_protocol_select_rq, request);
}

void MainWindow::on_Delete_clicked()
{
    const int row = ui->tableWidget->currentRow();
    if (row < 0 || !ui->tableWidget->item(row, 0)) return;
    STRU_DELETEFILE_RQ request;
    request.userid = Id;
    CopyText(request.szFileName, MAX_SIZE, ui->tableWidget->item(row, 0)->text().toUtf8());
    if (SendRequest(m_pKernel, _default_protocol_deleteflie_rq, request)) {
        ui->tableWidget->removeRow(row);
        QMessageBox::information(this, "删除文件", "此文件已成功删除");
    }
}

void MainWindow::on_action_3_triggered()
{
    const int row = ui->tableWidget->currentRow();
    if (row < 0 || !ui->tableWidget->item(row, 0)) return;
    STRU_SHARELINK_RQ request;
    request.userid = Id;
    CopyText(request.szFileName, MAX_SIZE, ui->tableWidget->item(row, 0)->text().toUtf8());
    SendRequest(m_pKernel, _default_protocol_sharelink_rq, request);
}

void MainWindow::on_action_4_triggered()
{
    m_pDialog = new Dialog(this);
    const int result = m_pDialog->exec();
    if (result != QDialog::Accepted) {
        delete m_pDialog;
        m_pDialog = nullptr;
        return;
    }

    STRU_GETLINK_RQ request;
    request.userId = Id;
    CopyText(request.szCode, MAX_SIZE, QByteArray::fromStdString(m_pDialog->m_pCode));
    CopyText(request.szFileUploadTime, MAX_SIZE,
             QDateTime::currentDateTime().toString("yy-MM-dd HH:mm:ss").toUtf8());
    SendRequest(m_pKernel, _default_protocol_getlink_rq, request);
    delete m_pDialog;
    m_pDialog = nullptr;
}

void MainWindow::on_action_2_triggered()
{
    const int row = ui->tableWidget->currentRow();
    if (row < 0 || !ui->tableWidget->item(row, 0)) return;
    const QString savePath = QFileDialog::getSaveFileName(this, tr("Save File"), QDir::homePath(),
                                                         tr("All Files (*.*)"));
    if (savePath.isEmpty()) return;

    QFile output(savePath);
    if (!output.open(QIODevice::WriteOnly | QIODevice::Truncate)) return;
    output.close();
    filepath = savePath.toLocal8Bit().toStdString();
    m_pos = 0;

    STRU_DOWNLOADFILE_RQ request;
    request.userId = Id;
    CopyText(request.szFileName, MAX_SIZE, ui->tableWidget->item(row, 0)->text().toUtf8());
    SendRequest(m_pKernel, _default_protocol_downloadfileinfo_rq, request);
}
