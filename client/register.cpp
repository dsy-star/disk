#include "register.h"
#include "ui_register.h"
#include <cstdio>

Register::Register(IKernel* pKernel, QWidget* parent)
    : QWidget(parent),
      ui(new Ui::Register),
      m_pKernel(pKernel)
{
    ui->setupUi(this);
    setWindowTitle("注册");
    setWindowIcon(QIcon(":/cs2.jpg"));
}

Register::~Register()
{
    delete ui;
}

void Register::on_registerbtn_clicked()
{
    const QString userName = ui->username->text();
    const QString password = ui->userpwd->text();
    const QString phone = ui->userPhone->text();

    if (userName.isEmpty()) {
        QMessageBox::warning(this, "", "用户名不可以为空");
        ui->username->setFocus();
        return;
    }

    bool hasUpper = false, hasLower = false, hasNumber = false;
    for (const QChar ch : password) {
        if (ch.isDigit()) hasNumber = true;
        else if (ch.isLower()) hasLower = true;
        else if (ch.isUpper()) hasUpper = true;
    }
    if (!(hasUpper && hasLower && hasNumber)) {
        QMessageBox::warning(this, "", "请输入合法的密码：包括大写字母A-Z,小写字母a-z，数字1-9");
        ui->userpwd->setFocus();
        return;
    }

    bool ok = false;
    const long long phoneNumber = phone.toLongLong(&ok);
    if (!ok || phoneNumber < 10000000000LL || phoneNumber > 99999999999LL) {
        QMessageBox::warning(this, "", "请输入合法的电话：电话号码为11位");
        ui->userPhone->setFocus();
        return;
    }

    STRU_REGISTER_RQ request;
    const QByteArray userNameBytes = userName.toUtf8();
    const QByteArray passwordBytes = password.toUtf8();
    std::snprintf(request.szName, MAX_SIZE, "%s", userNameBytes.constData());
    std::snprintf(request.szPassword, MAX_SIZE, "%s", passwordBytes.constData());
    request.szTel = phoneNumber;

    PacketBuffer payload;
    if (!NetProtocol::EncodePayload(request, payload) ||
        !m_pKernel->SendPacket(_default_protocol_register_rq, payload)) {
        QMessageBox::warning(this, "注册结果", "无法发送注册请求");
    }
}
