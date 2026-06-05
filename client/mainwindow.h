#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "./Kernel/Kernel.h"
#include "./MD5/md5.h"
#include "login.h"
#include <QMessageBox>
#include <QFileDialog>
#include <QDebug>
#include <QDateTime>
#include "dialog.h"
#include <QInputDialog>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

struct uploadFileInfo{
    char szFilePath[FILE_PATH];
    char szFileUploadTime[MAX_SIZE];
    char szFileMD5[MAX_SIZE];
    long long m_szFileSize;
    long long m_pos;   //偏移量
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    void showEvent(QShowEvent *event);

private slots:
    void LoginRs(const char* szbuf);
    void GetFileListRs(const char* szbuf);
    void on_action_triggered();
    void UploadFileInfoRs(const char* szbuf);
    void SelectFileRs(const char* szbuf);
    void SharedLinkRs(const char* szbuf);
    void GetLinkRs(const char* szbuf);
    void DownloadFileRs(const char* szbuf);

    void on_select_clicked();

    void on_delete_2_clicked();

    void on_sharelink_triggered();

    void on_getlink_triggered();

    void on_action_4_triggered();

private:
    Ui::MainWindow *ui;
    Kernel* m_pKernel;
    Login* m_pLogin;
    long long Id;
    std::list<uploadFileInfo*>m_lstUploadFileInfo;
    Dialog* m_pDialog;
    string filePath;
    long long m_pos = 0;

};
#endif // MAINWINDOW_H
