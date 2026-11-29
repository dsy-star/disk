#include "login.h"
#include "ui_login.h"
#include <cstdio>

login::login(IKernel* pKernel, QWidget* parent)
    : QWidget(parent),
      ui(new Ui::login),
      m_pKernel(pKernel)
{
    ui->setupUi(this);
    connect(static_cast<Kernel*>(m_pKernel), &Kernel::RegisterRs,
            this, &login::RegisterRs, Qt::QueuedConnection);
}

login::~login()
{
    delete ui;
}

void login::on_loginbtn_clicked()
{
    STRU_LOGIN_RQ request;
    const QByteArray userName = ui->username->text().toUtf8();
    const QByteArray password = ui->userpwd->text().toUtf8();
    std::snprintf(request.szName, MAX_SIZE, "%s", userName.constData());
    std::snprintf(request.szPassword, MAX_SIZE, "%s", password.constData());

    PacketBuffer payload;
    if (!NetProtocol::EncodePayload(request, payload) ||
        !m_pKernel->SendPacket(_default_protocol_login_rq, payload)) {
        QMessageBox::warning(this, "登录结果", "无法发送登录请求");
    }
}

void login::RegisterRs(QByteArray payload)
{
    STRU_REGISTER_RS response;
    if (!NetProtocol::DecodePayload(PacketBuffer(payload.begin(), payload.end()), response)) return;
    if (response.szResult == _register_res_failed) {
        QMessageBox::information(this, "提示", "用户名已被注册！");
    } else {
        QMessageBox::information(this, "提示", "注册成功！");
        if (m_Register) m_Register->hide();
        show();
    }
}

void login::on_registerbtn_clicked()
{
    if (!m_Register) m_Register = new Register(m_pKernel);
    hide();
    m_Register->show();
}
