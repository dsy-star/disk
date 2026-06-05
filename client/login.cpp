#include "login.h"
#include "ui_login.h"

Login::Login(IKernel* pKernel, QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Login)
{
    ui->setupUi(this);
    m_pKernel = pKernel;
}

Login::~Login()
{
    delete ui;
}

void Login::on_pushButton_clicked()
{
    //采集页面上的信息
    QString UserName = ui->lineEdit->text();
    QString PassWord = ui->lineEdit_2->text();
    //封装成STRU_LOGIN_RQ形式的信息
    STRU_LOGIN_RQ slr;
    strcpy(slr.szName,UserName.toStdString().c_str());
    strcpy(slr.szPassword,PassWord.toStdString().c_str());
    //发送到服务器
    m_pKernel->SendData((char*)&slr,sizeof(slr));
}


void Login::on_pushButton_2_clicked()
{
    //创建register窗口  kernel传输
    m_pRegister = new Register(m_pKernel);
    //隐藏自己
    this->hide();
    //显示register
    m_pRegister->show();
}

void Login::RegisterRs(const char *szbuf)
{
    STRU_REGISTER_RS* srr = (STRU_REGISTER_RS*)szbuf;
    if(srr->szResult == _register_res_failed){
        QMessageBox::critical(this,"提示","用户名已存在或该电话号已被注册，请重新输入");
    }else{
        QMessageBox::information(this,"提示","注册成功，请返回继续登录");
        m_pRegister->hide();
        this->show();
    }

}

