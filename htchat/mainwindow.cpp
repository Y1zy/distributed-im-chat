#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "tcpmgr.h"
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    _login_dlg = new LoginDialog(this);

    // if (m_debugMode) {
    //     _chat_dlg = new ChatDialog(this);
    //     _chat_dlg->setWindowFlags(Qt::CustomizeWindowHint|Qt::FramelessWindowHint);
    //     setCentralWidget(_chat_dlg);
    //     _chat_dlg->show();
    //     setWindowTitle("htchat - Debug Mode");
    //     setMinimumSize(1050, 900);
    //     return;  // 跳过登录流程
    // }
    _login_dlg->show();
    //创建和注册消息链接
    _login_dlg->setWindowFlags(Qt::CustomizeWindowHint|Qt::FramelessWindowHint);
    setCentralWidget(_login_dlg);
    connect(_login_dlg,&LoginDialog::switchRegister,this,&MainWindow::SlotSwitchReg);

    //连接登录界面忘记密码信号
    connect(_login_dlg, &LoginDialog::switchReset, this, &MainWindow::SlotSwitchReset);

    //连接创建聊天界面信号
    connect(TcpMgr::GetInstance().get(), &TcpMgr::sig_switch_chatdlg, this, &MainWindow::SlotSwitchChat);

    emit TcpMgr::GetInstance()->sig_swich_chatdlg();
}

MainWindow::~MainWindow()
{
    delete ui;
    if(_login_dlg){
        delete _login_dlg;
        _login_dlg = nullptr;
    }

    if(_reg_dlg){
        delete _reg_dlg;
        _reg_dlg = nullptr;
    }
}



//从注册界面返回登录界面
void MainWindow::SlotSwitchLogin()
{
    qDebug() << "【MainWindow】SlotSwitchLogin called!";
    //创建一个CentralWidget, 并将其设置为MainWindow的中心部件
    _login_dlg = new LoginDialog(this);
    _login_dlg->setWindowFlags(Qt::CustomizeWindowHint|Qt::FramelessWindowHint);
    setCentralWidget(_login_dlg);

    _reg_dlg->hide();
    _login_dlg->show();
    //连接登录界面注册信号
    connect(_login_dlg, &LoginDialog::switchRegister, this, &MainWindow::SlotSwitchReg);
    // 👇 新增这一行！连接忘记密码信号
    connect(_login_dlg, &LoginDialog::switchReset, this, &MainWindow::SlotSwitchReset);
}

void MainWindow::SlotSwitchReset()
{
    //创建一个CentralWidget, 并将其设置为MainWindow的中心部件
    _reset_dlg = new ResetDialog(this);
    _reset_dlg->setWindowFlags(Qt::CustomizeWindowHint|Qt::FramelessWindowHint);
    setCentralWidget(_reset_dlg);

    _login_dlg->hide();
    _reset_dlg->show();
    //注册返回登录信号和槽函数
    connect(_reset_dlg, &ResetDialog::switchLogin, this, &MainWindow::SlotSwitchLogin2);
}

void MainWindow::SlotSwitchReg()
{
    _reg_dlg = new RegisterDialog(this);
    _reg_dlg->hide();

    _reg_dlg->setWindowFlags(Qt::CustomizeWindowHint|Qt::FramelessWindowHint);

    //连接注册界面返回登录信号
    connect(_reg_dlg, &RegisterDialog::sigSwitchLogin, this, &MainWindow::SlotSwitchLogin);
    setCentralWidget(_reg_dlg);
    _login_dlg->hide();
    _reg_dlg->show();
}

void MainWindow::SlotSwitchLogin2()
{
    // 1. 创建一个新的 LoginDialog 实例，并将其父对象设为 this (即 MainWindow)
    // 这样做的目的是让 Qt 自动管理内存，当 MainWindow 被销毁时，login_dlg 也会被自动删除。
    _login_dlg = new LoginDialog(this);

    // 2. 设置窗口标志，移除标题栏和边框，使其成为一个无边框窗口。
    // 这通常用于自定义窗口外观或弹窗。
    _login_dlg->setWindowFlags(Qt::CustomizeWindowHint | Qt::FramelessWindowHint);

    // 3. 将这个登录对话框设置为 MainWindow 的中心部件。
    // 注意：通常 setCentralWidget 用于设置 QMainWindow 的中心部件，而 LoginDialog 很可能是 QDialog。
    // 如果 LoginDialog 是 QDialog，这行代码可能无效或导致运行时错误。
    // 更常见的做法是直接调用 _login_dlg->show() 或 _login_dlg->exec()。
    setCentralWidget(_login_dlg);

    // 4. 隐藏一个名为 reset_dlg 的对话框。
    // 这表明当前窗口可能同时管理多个对话框，比如“重置密码”和“登录”。
    _reset_dlg->hide();

    // 5. 显示新创建的登录对话框。
    _login_dlg->show();

    // 6. 连接信号与槽：当登录对话框发出 switchReset 信号时，
    // 主窗口将调用 SlotSwitchReset 槽函数。
    // 这通常用于在登录界面点击“忘记密码”时，切换到重置密码界面。
    connect(_login_dlg, &LoginDialog::switchReset, this, &MainWindow::SlotSwitchReset);

    // 7. 连接信号与槽：当登录对话框发出 switchRegister 信号时，
    // 主窗口将调用 SlotSwitchReg 槽函数。
    // 这通常用于在登录界面点击“注册”时，切换到注册界面。
    connect(_login_dlg, &LoginDialog::switchRegister, this, &MainWindow::SlotSwitchReg);
}

void MainWindow::SlotSwitchChat()
{
    // 删除旧的聊天窗口（如果存在）
    if (_chat_dlg) {
        delete _chat_dlg;
        _chat_dlg = nullptr;
    }
    _chat_dlg = new ChatDialog();
    _chat_dlg->setWindowFlags(Qt::CustomizeWindowHint|Qt::FramelessWindowHint);
    setCentralWidget(_chat_dlg);
    _chat_dlg->show();
    setWindowTitle("htchat");  // 修改窗口标题
    _login_dlg->hide();
    this->setMinimumSize(QSize(1050,900));
    this->setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
}