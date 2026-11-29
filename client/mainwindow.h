#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QDateTime>
#include <QFileDialog>
#include <QMessageBox>
#include <QDebug>
#include <list>
#include <string>
#include "login.h"
#include "Kernel/kernel.h"
#include "MD5/md5.h"
#include "dialog.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

struct UploadFileInfo {
    char szFilePath[FILE_PATH];
    char szFileUploadTime[MAX_SIZE];
    long long m_szFileSize;
    long long m_pos;
    char szFileMD5[MAX_SIZE];
};

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow();
    void showEvent(QShowEvent* event) override;
    std::string fileDigest(const std::string& file);

private slots:
    void LoginRs(QByteArray payload);
    void GetFileListRs(QByteArray payload);
    void UploadFileInfoRs(QByteArray payload);
    void Select(QByteArray payload);
    void SharedLinkRs(QByteArray payload);
    void GetLinkRs(QByteArray payload);
    void DownloadFile(QByteArray payload);

    void on_action_triggered();
    void on_select_clicked();
    void on_Delete_clicked();
    void on_action_3_triggered();
    void on_action_4_triggered();
    void on_action_2_triggered();

private:
    Ui::MainWindow* ui;
    IKernel* m_pKernel;
    login* m_pLogin;
    long long Id = 0;
    std::list<UploadFileInfo*> m_lstUploadFileInfo;
    Dialog* m_pDialog = nullptr;
    std::string filepath;
    long long m_pos = 0;
};

#endif // MAINWINDOW_H
