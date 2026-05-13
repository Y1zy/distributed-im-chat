#include "findsuccessdlg.h"
#include "ui_findsuccessdlg.h"
#include <QDir>
#include "usermgr.h"
#include "applyfriend.h"
FindSuccessDlg::FindSuccessDlg(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::FindSuccessDlg)
{
    ui->setupUi(this);
    setWindowTitle("添加");
    setWindowFlags(windowFlags() | Qt::FramelessWindowHint);

    // 方法1：检查图片是否存在
    QString app_path = QCoreApplication::applicationDirPath();
    QString pix_path = QDir::toNativeSeparators(app_path + QDir::separator() +
                                                "static" + QDir::separator() + "head_1.jpg");

    // 添加调试信息
    qDebug() << "图片路径:" << pix_path;
    qDebug() << "文件是否存在:" << QFile::exists(pix_path);

    QPixmap head_pix(pix_path);
    qDebug() << "图片是否为空:" << head_pix.isNull();

    if (!head_pix.isNull()) {
        head_pix = head_pix.scaled(ui->head_lb->size(),
                                   Qt::KeepAspectRatio, Qt::SmoothTransformation);
        ui->head_lb->setPixmap(head_pix);
    } else {
        // 设置默认头像或显示错误提示
        qDebug() << "加载图片失败！";
        // 可以设置一个默认颜色或文字
        ui->head_lb->setText("无头像");
        ui->head_lb->setAlignment(Qt::AlignCenter);
        ui->head_lb->setStyleSheet("background-color: #cccccc;");
    }

    ui->add_friend_btn->SetState("normal", "hover", "press");
    this->setModal(true);
}

FindSuccessDlg::~FindSuccessDlg()
{
    delete ui;
}

void FindSuccessDlg::SetSearchInfo(std::shared_ptr<SearchInfo> si)
{
    ui->name_lb->setText(si->_name);
    // 设置文本颜色为白色或其他亮色
    ui->name_lb->setStyleSheet("color: black;");
    _si = si;

    // ✅ 添加这几行：检查是否已经是好友
    bool isFriend = UserMgr::GetInstance()->CheckFriendById(si->_uid);
    if (isFriend) {
        ui->add_friend_btn->setEnabled(false);
        ui->add_friend_btn->setText("已是好友");
    }
}

// void FindSuccessDlg::SetSearchInfo(std::shared_ptr<SearchInfo> si)
// {
//     ui->name_lb->setText(si->_name);
//     // 设置文本颜色为白色或其他亮色
//     ui->name_lb->setStyleSheet("color: black;");
//     _si = si;
// }

void FindSuccessDlg::on_add_friend_btn_clicked()
{
    this->hide();

    auto applyFriend = new ApplyFriend(this);
    applyFriend->SetSearchInfo(_si);
    applyFriend->setModal(true);

    // 添加调试
    qDebug() << "ApplyFriend created, will show";
    applyFriend->show();
    qDebug() << "ApplyFriend shown, isVisible:" << applyFriend->isVisible();
}