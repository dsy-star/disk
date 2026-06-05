#include "mainwindow.h"
#include "ui_mainwindow.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    m_pKernel = new Kernel;
    if(m_pKernel->Connect()){
        qDebug()<<"open success";
    }else{
        QMessageBox::critical(this,"result","connect err");
    }
    m_pLogin = new Login(m_pKernel);
    m_pLogin->setWindowTitle("登录");
    m_pLogin->setWindowIcon(QIcon(":/2989.jpg"));
    m_pLogin->show();

    connect((Kernel*)m_pKernel,&Kernel::LoginRs,this,&MainWindow::LoginRs,Qt::BlockingQueuedConnection);
    connect((Kernel*)m_pKernel,&Kernel::RegisterRs,m_pLogin,&Login::RegisterRs,Qt::BlockingQueuedConnection);
    connect((Kernel*)m_pKernel,&Kernel::GetFileListRs,this,&MainWindow::GetFileListRs,Qt::BlockingQueuedConnection);
    connect((Kernel*)m_pKernel,&Kernel::UploadFileInfoRs,this,&MainWindow::UploadFileInfoRs,Qt::BlockingQueuedConnection);
    connect((Kernel*)m_pKernel,&Kernel::SelectFileRs,this,&MainWindow::SelectFileRs,Qt::BlockingQueuedConnection);
    connect((Kernel*)m_pKernel,&Kernel::SharedLinkRs,this,&MainWindow::SharedLinkRs,Qt::BlockingQueuedConnection);
    connect((Kernel*)m_pKernel,&Kernel::GetLinkRs,this,&MainWindow::GetLinkRs,Qt::BlockingQueuedConnection);
    connect((Kernel*)m_pKernel,&Kernel::DownloadFileRs,this,&MainWindow::DownloadFileRs,Qt::BlockingQueuedConnection);

}

MainWindow::~MainWindow()
{
    delete ui;
    delete m_pKernel;
    delete m_pLogin;
}

void MainWindow::showEvent(QShowEvent *event)
{
    ui->tableWidget->setColumnCount(3);
    //给表格设置表头
    QStringList lst;
    lst<<"文件名"<<"文件大小"<<"上传时间";
    ui->tableWidget->setHorizontalHeaderLabels(lst);
    //列平铺表格
    ui->tableWidget->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    ui->tableWidget->horizontalHeader()->setStyleSheet("background-color:transparent;");
}

void MainWindow::LoginRs(const char *szbuf)
{
    STRU_LOGIN_RS* sls = (STRU_LOGIN_RS*)szbuf;
    if(sls->szResult == _login_res_failed){
        QMessageBox::warning(this,"登录结果","用户名或密码错误");
    }else if(sls->szResult == _login_res_noexist){
        QMessageBox::warning(this,"登录结果","用户不存在请先注册");
    }else{
        //登录成功
        //QMessageBox::information(this,"登录结果","登录成功");
        //登录窗口隐藏
        m_pLogin->hide();
        //mainwindow显示
        this->show();
        //记录UserId，方便后续的获取文件列表操作
        Id = sls->szUserId;
    }
    STRU_GETFILELIST_RQ sgr;
    sgr.szUserId = Id;
    m_pKernel->SendData((char*)&sgr,sizeof(sgr));
}

void MainWindow::GetFileListRs(const char *szbuf)
{
    STRU_GETFILELIST_RS* psgr = (STRU_GETFILELIST_RS*)szbuf;
    for(int i = 0; i < psgr->szFileNum; i++){
        int nRow = ui->tableWidget->rowCount();
        ui->tableWidget->insertRow(nRow);

        ui->tableWidget->setItem(i,0,new QTableWidgetItem(QIcon(":/acer_nitro.ico"),psgr->arrFileInfo[i].szFileName));
        ui->tableWidget->setItem(i,1,new QTableWidgetItem(QString::number(psgr->arrFileInfo[i].szFileSize)));
        ui->tableWidget->setItem(i,2,new QTableWidgetItem(psgr->arrFileInfo[i].szFileUploadTime));
    }
}

string FileDigest(const string &file) {

    ifstream in(file.c_str(), std::ios::binary);
    if (!in)
        return "";

    MD5 md5;
    std::streamsize length;
    char buffer[1024];
    while (!in.eof()) {
        in.read(buffer, 1024);
        length = in.gcount();
        if (length > 0)
            md5.update(buffer, length);
    }
    in.close();
    return md5.toString();
}

void MainWindow::on_action_triggered()
{
    //QMessageBox::information(this,"登录结果","上传文件被点击了");
    QString filePath = QFileDialog::getOpenFileName(this, tr("打开文件"),
                                                    ".",  //
                                                    tr("All Files (*.*);;Images (*.png *.xpm *.jpg);;Text files (*.txt);;XML files (*.xml)"));
    qDebug()<<filePath.section('/',-1);
    QString fileName = filePath.section('/',-1);
    if(fileName == " "){
        return;
    }
    //文件大小 QFIle类中的size（）
    QFile qfile(filePath);
    qfile.open(QIODevice::ReadOnly);
    qint64 filesize = qfile.size();
    qfile.close();
    qDebug()<<qfile.size();

    //MD5
    string strMD5 = FileDigest(filePath.toStdString());

    //上传时间
    QDateTime time = QDateTime::currentDateTime();
    QString strTime = time.toString("yyyy-MM-dd HH:mm:ss");
    qDebug()<<strTime;

    //发送上传文件请求  --- 告诉服务器我要上传哪个文件
    STRU_UPLOADFILEINFO_RQ sur;
    strcpy(sur.szFileMD5,strMD5.c_str());
    strcpy(sur.szFileName,fileName.toStdString().c_str());
    strcpy(sur.szFileUploadTime,strTime.toStdString().c_str());
    sur.szfileSize = filesize;
    sur.UserId = Id;

    //收到服务器准许上传文件内容的回复是 怎么知道我要上传哪个文件？
    //记录文件信息 文件名、路径、文件ID、文件大小
    uploadFileInfo *pInfo = new uploadFileInfo;
    pInfo->m_szFileSize = filesize;
    strcpy(pInfo->szFileUploadTime,strTime.toStdString().c_str());
    strcpy(pInfo->szFilePath,filePath.toStdString().c_str());
    strcpy(pInfo->szFileMD5,strMD5.c_str());
    pInfo->m_pos = 0;//证明一点文件内容都没有发
    m_lstUploadFileInfo.push_back(pInfo);
    m_pKernel->SendData((char*)&sur,sizeof(sur));
}

void MainWindow::UploadFileInfoRs(const char *szbuf)
{
    STRU_UPLOADFILEINFO_RS* sur = (STRU_UPLOADFILEINFO_RS*)szbuf;
    //遍历链表获取当前回复所对应的文件列表信息
    uploadFileInfo* pInfo = NULL;
    auto ite = m_lstUploadFileInfo.begin();
    while(ite != m_lstUploadFileInfo.end()){
        if(strcmp(sur->szFileMD5,(*ite)->szFileMD5)==0){
            //找到此文件，并记录
            pInfo = *ite;
            break;
        }
        ite++;
    }

    //根据上传文件信息回复进行下一步操作

    switch(sur->m_Result){
    case _uploadfileinfo_repeat:
        QMessageBox::warning(this,"提示","您已上传过此文件，请不要重复上传");
        break;
    case _uploadfileinfo_flashtrans:
    {
        QMessageBox::information(this,"提示","上传成功");
        //还得将新上传的文件显示在表格中上传的文件上传文件Action 产生的
        //显示pInfo中的文件信息

        break;
    }
    case _uploadfileinfo_continue:
        //断点续传
    case _uploadfileinfo_normal:
        //需要发送文件内容
        //打开文件
        STRU_UPLOADFILECONTENT_RQ scr;
        scr.UserId = Id;
        scr.FileId = sur->fileId;
        FILE *pFile = fopen(pInfo->szFilePath,"rb");
        //读文件内容并发送
        while(1){
            size_t readNum = fread(scr.m_FIleContent,sizeof(char),sizeof(scr.m_FIleContent),pFile);
            if(readNum > 0){
                scr.m_FileNum = readNum;
                m_pKernel->SendData((char*)&scr,sizeof(scr));
            }
            else{
                break;
            }
        }
        //关闭文件
        fclose(pFile);
        //将文件信息显示在窗口上
        break;
    }
    if(sur->m_Result != _uploadfileinfo_repeat){
        int nRow = ui->tableWidget->rowCount();
        ui->tableWidget->insertRow(nRow);

        QString strFileName = QString::fromStdString(string(pInfo->szFilePath)).section('/',-1);
        ui->tableWidget->setItem(nRow,0,new QTableWidgetItem(QIcon(":/acer_nitro.ico"),strFileName));
        ui->tableWidget->setItem(nRow,1,new QTableWidgetItem(QString::number(pInfo->m_szFileSize)));
        ui->tableWidget->setItem(nRow,2,new QTableWidgetItem(pInfo->szFileUploadTime));
    }
    delete pInfo;
    m_lstUploadFileInfo.erase(ite);

}

void MainWindow::SelectFileRs(const char *szbuf)
{
    STRU_SELECTFILE_RS* ssr = (STRU_SELECTFILE_RS*)szbuf;
    for(int i=0;i<ssr->szFileNum;i++){
        int nRow = ui->tableWidget->rowCount();
        ui->tableWidget->insertRow(nRow) ;
        ui->tableWidget->setItem(i,0,new QTableWidgetItem(QIcon(":/iconl.png"),ssr->arrFileInfo[i].szFileName));
        ui->tableWidget->setItem(i,1,new QTableWidgetItem(QString::number(ssr->arrFileInfo[i].szFileSize)));
        ui->tableWidget->setItem(i,2,new QTableWidgetItem(ssr->arrFileInfo[i].szFileUploadTime));
    }
}

void MainWindow::SharedLinkRs(const char *szbuf)
{
    STRU_SHARELINK_RS* psss =(STRU_SHARELINK_RS*)szbuf;
    QString str = QString("分享文件：").append(psss->szFileName).append("成功。提取码是：").append(psss->szCode);
    QMessageBox::information(this,"分享文件",str);
}

void MainWindow::GetLinkRs(const char *szbuf)
{
    STRU_GETLINK_RS* psgr = (STRU_GETLINK_RS*)szbuf;
    //判断服务器处理的结果
    if(psgr->szResult == _getlink_failed){
        //失败弹出提示框
        QMessageBox::warning(this,"结果","此文件您已拥有请不要重复提取");
    }else{
        //表头设置
        //成功将文件信息追加之表格中
        int nRow = ui->tableWidget->rowCount();
        ui->tableWidget->insertRow(nRow);

        ui->tableWidget->setItem(nRow,0,new QTableWidgetItem(QIcon(": /icon1.png"),psgr->szFileName)) ;
        ui->tableWidget->setItem(nRow,1,new QTableWidgetItem(QString::number(psgr->szFileSize)));
        ui->tableWidget->setItem(nRow,2,new QTableWidgetItem(psgr->szFileUploadTime));
    }

}

void MainWindow::DownloadFileRs(const char *szbuf)
{
    STRU_DOWNLOADFILE_RS* psdr = (STRU_DOWNLOADFILE_RS*)szbuf;
    //保存的文件路径
    FILE* pFile = fopen(filePath.c_str(),"ab");
    //一次就写完?
    fseek(pFile,m_pos,SEEK_SET);
        int WriteNum = fwrite(psdr->m_FileContent,1,psdr->m_fileNum,pFile);
    if(WriteNum > 0){
        m_pos += WriteNum;//构造函数中记得初始化
    }
            fclose(pFile);
}


void MainWindow::on_select_clicked()
{
    //获取文本框内的关键字结合用户id
    STRU_SELECTFILE_RQ ssr;
    QString keyWord = ui->lineEdit->text();
    strcpy(ssr.m_KeyWord,keyWord.toStdString().c_str());
    ssr.userid = Id;
    m_pKernel->SendData((char*)&ssr,sizeof(ssr));

    ui->tableWidget->clear();
}


void MainWindow::on_delete_2_clicked()
{
    //用户点击表格内的一行，删除这个文件用户根据文件名删除文件
    //获取文件名字
    int nRow = ui->tableWidget->currentRow();
    if(nRow < 0)
        return;
    QString fileName = ui->tableWidget->item(nRow,0)->text();
    //fileNameUserid发送给服务器
    STRU_DELETEFILE_RQ sdr;
    sdr.UserId = Id;
    strcpy(sdr.szFileName,fileName.toStdString().c_str());
        if(m_pKernel->SendData((char*)&sdr,sizeof(sdr))){
        QMessageBox::information(this,"删除文件","此文件已成功删除");
        ui->tableWidget->removeRow(nRow);
        }
}


void MainWindow::on_sharelink_triggered()
{
    int nRow = ui->tableWidget->currentRow();
    if(nRow < 0)
        return;
    QString fileName = ui->tableWidget->item(nRow,0)->text();
    STRU_SHARELINK_RQ ssr;
    ssr.userId = Id;
    strcpy(ssr.szFileName,fileName.toStdString().c_str());
    m_pKernel->SendData((char*)&ssr,sizeof(ssr));
}


void MainWindow::on_getlink_triggered()
{
    STRU_GETLINK_RQ sgr;
    // 1. 弹出对话框（新窗体）
    m_pDialog = new Dialog(this);
    int ret = m_pDialog->exec();

    // 2. 判断对话框点击的结果
    if (ret == QDialog::Accepted) {
        // 用户点击了「确定」，获取分享码
        QDateTime time = QDateTime::currentDateTime();
        QString strTime = time.toString("yyyy-MM-dd HH:mm:ss");
        QString shareCode = QString::fromStdString(m_pDialog->m_code);
        qDebug() << "用户确认，分享码为：" << shareCode;
        // 这里可以写你的后续逻辑，比如保存、发送等
        strcpy(sgr.szCode,m_pDialog->m_code.c_str());
        sgr.userId = Id;
        strcpy(sgr.szFileUploadTime,strTime.toStdString().c_str());

        m_pKernel->SendData((char*)&sgr,sizeof(sgr));
    } else if (ret == QDialog::Rejected) {
        // 用户点击了「取消」或直接关闭了对话框
        this->close();
    }

}


void MainWindow::on_action_4_triggered()
{
    STRU_DOWNLOADFILE_RQ sdr;
    //先获取文件信息
    int nRow = ui->tableWidget->currentRow();
    if(nRow == -1)
        return;

    filePath = QFileDialog::getSaveFileName(this, tr("Save File"),
                                            "./test.png",
                                            tr("Images (*.png *.xpm *.jpg);;All Files (*.*);;"
                                               "Text files (*.txt);;XML files (*.xml)")).toStdString();


    //文件名字与用户id组合发送至服务器
    string fileName = ui->tableWidget->item(nRow,0)->text().toStdString();
    sdr.userId = Id;
    strcpy(sdr.szFileName,fileName.c_str());
    m_pKernel->SendData((char*)&sdr,sizeof(sdr));

}

