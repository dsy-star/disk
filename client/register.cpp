#include "register.h"
#include "ui_register.h"

Register::Register(IKernel* pKernel, QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Register)
{
    ui->setupUi(this);
    m_pKernel = pKernel;
}

Register::~Register()
{
    delete ui;
}

void Register::on_pushButton_3_clicked()
{
    QString UserName = ui->lineEdit->text();
    QString PassWord = ui->lineEdit_2->text();
    QString Tel = ui->lineEdit_3->text();
    //封装成STRU_REGISTER_RQ形式的信息
    STRU_REGISTER_RQ srr;
    strcpy(srr.szName,UserName.toStdString().c_str());
    strcpy(srr.szPassword,PassWord.toStdString().c_str());
    srr.szTel=Tel.toLongLong();
    //格式校验
    bool A = false, a = false, Num = false;
    for(int i = 0;i < PassWord.size();i++){
        if(PassWord[i] >= '0' && PassWord[i] <= '9'){
            //存在数字
            Num = true;
        }else if(PassWord[i] > 'a' && PassWord[i] < 'z'){
            //存在小写字母
            a = true;
        }else if(PassWord[i] > 'A' && PassWord[i] < 'Z'){
            //存在大写字母
            A = true;
        }
    }
    if(!(A && a && Num)){
        QMessageBox::warning(this,"","请输入合法的密码");
        ui->lineEdit_2->clear();
        ui->lineEdit_2->setFocus();
        return;
    }

    //判断密码
    if(Tel.toLongLong() < 10000000000 || Tel.toLongLong() > 99999999999){
        QMessageBox::warning(this,"","请输入合法的电话号");
        ui->lineEdit_3->clear();
        ui->lineEdit_3->setFocus();
        return;

    }

    //发送到服务器
    m_pKernel->SendData((char*)&srr,sizeof(srr));

}

