/*
 * Copyright (C) 2026 The V-Gears Team
 *
 * This file is part of V-Gears
 *
 * V-Gears is free software: you can redistribute it and/or modify it under
 * terms of the GNU General Public License as published by the Free Software
 * Foundation, version 3.0 (GPLv3) of the License.
 *
 * V-Gears is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 */

#include "AndroidCopyDialog.h"
#include <QtCore/QProcess>
#include <QtGui/QGuiApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPlainTextEdit>
#include <QtWidgets/QProgressBar>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QTextBrowser>
#include <QtWidgets/QVBoxLayout>
#include "installer/steps/ExternalTools.h"

namespace{

    QStringList ToList(const std::vector<std::string>& arguments){
        QStringList list;
        for (const std::string& argument : arguments) list << QString::fromStdString(argument);
        return list;
    }

    const char* const ADB_HELP =
      "<p><b>adb</b> (the Android Debug Bridge) was not found on this computer. It is a small program from Google that "
      "copies files to a phone through the USB cable.</p>"
      "<p>To install it:</p>"
      "<ul>"
      "<li><b>Debian, Ubuntu:</b> <tt>sudo apt install adb</tt> (or <tt>android-tools-adb</tt>)</li>"
      "<li><b>Fedora:</b> <tt>sudo dnf install android-tools</tt></li>"
      "<li><b>Arch:</b> <tt>sudo pacman -S android-tools</tt></li>"
      "<li><b>macOS:</b> <tt>brew install android-platform-tools</tt></li>"
      "<li><b>Windows:</b> download the <i>SDK Platform-Tools</i> from "
      "<a href=\"https://developer.android.com/tools/releases/platform-tools\">"
      "developer.android.com/tools/releases/platform-tools</a>, extract the zip and add its folder to the PATH "
      "(or keep it in <tt>%LOCALAPPDATA%\\Android\\Sdk\\platform-tools</tt>)</li>"
      "</ul>"
      "<p>Then press <b>Check again</b>.</p>";

    const char* const USB_HELP =
      "<p>To enable USB debugging on the phone:</p>"
      "<ol>"
      "<li>Open <b>Settings &gt; About phone</b> and tap <b>Build number</b> seven times. The phone says that you are "
      "a developer now. (On some phones the build number is in <i>Software information</i>.)</li>"
      "<li>Open <b>Settings &gt; System &gt; Developer options</b> and turn on <b>USB debugging</b>.</li>"
      "<li>Connect the phone to the computer with a USB cable that carries data (some cables only charge). If the "
      "phone asks what to do with the USB connection, choose <b>File transfer</b>.</li>"
      "<li>The phone asks <b>Allow USB debugging?</b>: check <i>Always allow from this computer</i> and tap "
      "<b>Allow</b>.</li>"
      "</ol>"
      "<p>Then press <b>Check again</b>. On Linux, if the phone is listed as <i>no permissions</i>, "
      "adb needs udev rules (the package <tt>android-sdk-platform-tools-common</tt>) or to be run as root.</p>";
}

AndroidCopyDialog::AndroidCopyDialog(const QString& install_dir, const QString& data_dir, QWidget* parent):
  QDialog(parent), install_dir_(install_dir), data_dir_(data_dir){
    setWindowTitle(tr("Copy to Android"));
    resize(640, 560);
    QVBoxLayout* layout = new QVBoxLayout(this);
    text_ = new QTextBrowser(this);
    text_->setOpenExternalLinks(true);
    layout->addWidget(text_, 1);
    device_list_ = new QComboBox(this);
    layout->addWidget(device_list_);
    package_list_ = new QComboBox(this);
    layout->addWidget(package_list_);
    copy_user_ = new QCheckBox(
      tr("Copy the settings and the saved games (they replace the ones that are on the phone)"), this
    );
    copy_user_->setChecked(true);
    layout->addWidget(copy_user_);
    status_ = new QLabel(this);
    status_->setWordWrap(true);
    layout->addWidget(status_);
    progress_ = new QProgressBar(this);
    progress_->setRange(0, 1000);
    layout->addWidget(progress_);
    log_ = new QPlainTextEdit(this);
    log_->setReadOnly(true);
    log_->setMaximumBlockCount(2000);
    layout->addWidget(log_, 1);
    QHBoxLayout* buttons = new QHBoxLayout();
    refresh_button_ = new QPushButton(tr("Check again"), this);
    copy_button_ = new QPushButton(tr("Copy to the phone"), this);
    close_button_ = new QPushButton(tr("Close"), this);
    buttons->addWidget(refresh_button_);
    buttons->addStretch();
    buttons->addWidget(copy_button_);
    buttons->addWidget(close_button_);
    layout->addLayout(buttons);
    connect(refresh_button_, &QPushButton::clicked, this, [this](){Refresh();});
    connect(copy_button_, &QPushButton::clicked, this, [this](){StartCopy();});
    connect(close_button_, &QPushButton::clicked, this, [this](){reject();});
    connect(device_list_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int){
        if (!copying_ && device_list_->isVisible()) UpdatePackages();
    });
    connect(copy_user_, &QCheckBox::toggled, this, [this](){
        if (!copying_ && device_list_->isVisible()) Refresh();
    });
    Refresh();
}

void AndroidCopyDialog::reject(){
    if (copying_){
        cancelled_ = true;
        if (process_) process_->kill();
        return;
    }
    QDialog::reject();
}

QString AndroidCopyDialog::Size(const uint64_t bytes){
    const double mb = bytes / (1024.0 * 1024.0);
    if (mb >= 1024.0) return QString::number(mb / 1024.0, 'f', 1) + " GB";
    return QString::number(mb, 'f', 0) + " MB";
}

void AndroidCopyDialog::AppendLog(const QString& text){
    log_->appendPlainText(text.trimmed());
}

void AndroidCopyDialog::ShowPage(const Page page, const QString& text){
    text_->setHtml(text);
    const bool ready = page == Page::READY;
    const bool copying = page == Page::COPYING;
    device_list_->setVisible(ready);
    package_list_->setVisible(ready);
    copy_user_->setVisible(ready);
    copy_button_->setVisible(ready);
    copy_button_->setEnabled(ready);
    refresh_button_->setVisible(page == Page::NO_ADB || page == Page::NO_DEVICE || ready || page == Page::FINISHED);
    refresh_button_->setEnabled(!copying);
    progress_->setVisible(copying || page == Page::FINISHED);
    status_->setVisible(copying || page == Page::FINISHED);
    log_->setVisible(copying || page == Page::FINISHED);
    close_button_->setText(copying ? tr("Cancel") : tr("Close"));
}

void AndroidCopyDialog::Refresh(){
    QGuiApplication::setOverrideCursor(Qt::WaitCursor);
    const ExternalTools::Tool adb = AndroidCopy::FindAdb();
    adb_ = QString::fromStdString(adb.path);
    devices_.clear();
    std::string listing;
    if (adb.usable){
        listing = ExternalTools::Run(adb.path, {"devices", "-l"}, 30000).output;
        devices_ = AndroidCopy::ParseDevices(listing);
    }
    QGuiApplication::restoreOverrideCursor();

    if (!adb.usable){
        ShowPage(Page::NO_ADB, tr("<h3>adb was not found</h3>") + tr(ADB_HELP));
        return;
    }
    std::vector<AndroidCopy::Device> ready;
    QStringList other;
    for (const AndroidCopy::Device& device : devices_){
        if (device.Ready()) ready.push_back(device);
        else if (device.state == "unauthorized")
            other << tr("%1 is waiting for you to allow USB debugging: look at the screen of the phone and tap "
                        "<b>Allow</b>.").arg(QString::fromStdString(device.Label()).toHtmlEscaped());
        else if (device.state == "no permissions")
            other << tr("%1: adb has no permission to use it (see the note at the end).")
              .arg(QString::fromStdString(device.Label()).toHtmlEscaped());
        else other << tr("%1 is %2. Unplug it and connect it again.")
          .arg(QString::fromStdString(device.Label()).toHtmlEscaped(), QString::fromStdString(device.state));
    }
    if (ready.empty()){
        QString text = tr("<h3>No phone was found</h3><p>adb is installed (%1) but no phone is connected.</p>")
          .arg(QString::fromStdString(adb.version).toHtmlEscaped());
        if (!other.isEmpty()) text += "<p>" + other.join("</p><p>") + "</p>";
        ShowPage(Page::NO_DEVICE, text + tr(USB_HELP));
        return;
    }
    devices_ = ready;
    device_list_->clear();
    for (const AndroidCopy::Device& device : ready)
        device_list_->addItem(QString::fromStdString(device.Label()), QString::fromStdString(device.serial));

    items_ = AndroidCopy::ListItems(
      install_dir_.toStdString(), data_dir_.toStdString(), copy_user_->isChecked()
    );
    total_bytes_ = AndroidCopy::TotalBytes(items_);
    QString text = tr("<h3>Ready to copy</h3>");
    if (items_.empty()){
        text += tr("<p>There is nothing to copy: the installation directory <tt>%1</tt> has no game data. Install "
                   "the game first.</p>").arg(install_dir_.toHtmlEscaped());
        ShowPage(Page::NO_DEVICE, text);
        return;
    }
    text += tr("<p>%1 of the installation in <tt>%2</tt> will be copied to the data folder of the app on the phone. It "
               "can take several minutes. Keep the phone connected and unlocked.</p>")
      .arg(Size(total_bytes_), install_dir_.toHtmlEscaped());
    ready_text_ = text;
    ShowPage(Page::READY, text);
    UpdatePackages();
}

void AndroidCopyDialog::UpdatePackages(){
    if (device_list_->currentIndex() < 0) return;
    // The app creates its folder, so it must be installed. The debug build can be installed next to the release one.
    const std::string serial = device_list_->currentData().toString().toStdString();
    const std::vector<std::string> installed = AndroidCopy::ParseInstalledPackages(ExternalTools::Run(
      adb_.toStdString(), {"-s", serial, "shell", "pm", "list", "packages", AndroidCopy::PACKAGE}, 20000
    ).output);
    package_list_->clear();
    for (const std::string& package : installed){
        package_list_->addItem(
          package == AndroidCopy::PACKAGE ? tr("V-Gears (release)") : tr("V-Gears (debug)"),
          QString::fromStdString(package)
        );
    }
    package_list_->setVisible(installed.size() > 1);
    if (installed.empty()){
        text_->setHtml(tr("<h3>The V-Gears app is not installed on the phone</h3><p>Install the V-Gears APK on the phone "
                          "first (copy it to the phone and open it there, or use <tt>adb install</tt>), open the app "
                          "once, and press <b>Check again</b>. The app creates the folder that the game files are copied "
                          "to.</p>"));
    }
    else text_->setHtml(ready_text_);
    copy_button_->setEnabled(!installed.empty());
}

void AndroidCopyDialog::StartCopy(){
    if (device_list_->currentIndex() < 0) return;
    serial_ = device_list_->currentData().toString().toStdString();
    if (package_list_->currentIndex() < 0) return;
    package_ = package_list_->currentData().toString().toStdString();
    items_ = AndroidCopy::ListItems(
      install_dir_.toStdString(), data_dir_.toStdString(), copy_user_->isChecked()
    );
    total_bytes_ = AndroidCopy::TotalBytes(items_);
    done_bytes_ = 0;
    cancelled_ = false;
    copying_ = true;
    log_->clear();
    progress_->setValue(0);
    ShowPage(Page::COPYING, tr("<h3>Copying</h3><p>Do not disconnect the phone.</p>"));
    CopyItem(0);
}

void AndroidCopyDialog::CopyItem(const size_t index){
    if (cancelled_){
        Finish(false, tr("The copy was cancelled. The phone may have part of the files."));
        return;
    }
    if (index >= items_.size()){
        // What adb copied belongs to the user "shell": open the permissions, or the app may not be able to use it.
        status_->setText(tr("Setting the permissions of the files"));
        QProcess* permissions = new QProcess(this);
        process_ = permissions;
        permissions->setProcessChannelMode(QProcess::MergedChannels);
        connect(permissions, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
          [this, permissions](int code, QProcess::ExitStatus){
            const QString output = QString::fromLocal8Bit(permissions->readAll());
            permissions->deleteLater();
            process_ = nullptr;
            if (cancelled_){CopyItem(items_.size()); return;}
            if (code != 0){
                Finish(false, tr("adb could not set the permissions of the files: %1").arg(output.trimmed()));
                return;
            }
            Finish(true, tr("The game is on the phone. Open V-Gears there."));
          }
        );
        connect(permissions, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error){
            if (error == QProcess::FailedToStart) Finish(false, tr("adb could not be started."));
        });
        permissions->start(adb_, ToList(AndroidCopy::PermissionArguments(serial_, items_, package_)));
        return;
    }
    const AndroidCopy::Item& item = items_[index];
    status_->setText(tr("Copying %1 (%2 of %3)").arg(QString::fromStdString(item.target)).arg(index + 1)
      .arg(items_.size()));
    AppendLog(tr("%1 (%2)").arg(QString::fromStdString(item.target), Size(item.bytes)));
    const QString adb = adb_;
    // Prepare the folder, then push it. Both are run by one process each, in turn.
    QProcess* prepare = new QProcess(this);
    process_ = prepare;
    connect(prepare, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
      [this, prepare, index, adb](int code, QProcess::ExitStatus){
        const QString prepare_output = QString::fromLocal8Bit(prepare->readAllStandardOutput());
        prepare->deleteLater();
        process_ = nullptr;
        if (cancelled_){CopyItem(index); return;}
        if (code != 0){
            Finish(false, tr("adb could not prepare the folder in the phone: %1").arg(prepare_output.trimmed()));
            return;
        }
        QProcess* push = new QProcess(this);
        process_ = push;
        push->setProcessChannelMode(QProcess::MergedChannels);
        connect(push, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
          [this, push, index](int push_code, QProcess::ExitStatus){
            const QString output = QString::fromLocal8Bit(push->readAll());
            push->deleteLater();
            process_ = nullptr;
            if (cancelled_){CopyItem(index); return;}
            AppendLog(output);
            if (push_code != 0){
                Finish(false, tr("adb failed copying %1.").arg(QString::fromStdString(items_[index].target)));
                return;
            }
            done_bytes_ += items_[index].bytes;
            progress_->setValue(total_bytes_ ? int(1000.0 * done_bytes_ / total_bytes_) : 1000);
            CopyItem(index + 1);
          }
        );
        connect(push, &QProcess::errorOccurred, this, [this, push](QProcess::ProcessError error){
            if (error == QProcess::FailedToStart) Finish(false, tr("adb could not be started."));
        });
        push->start(adb, ToList(AndroidCopy::PushArguments(serial_, items_[index], package_)));
      }
    );
    connect(prepare, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error){
        if (error == QProcess::FailedToStart) Finish(false, tr("adb could not be started."));
    });
    prepare->setProcessChannelMode(QProcess::MergedChannels);
    prepare->start(adb, ToList(AndroidCopy::PrepareArguments(serial_, item, package_)));
}

void AndroidCopyDialog::Finish(const bool ok, const QString& message){
    if (!copying_) return;
    copying_ = false;
    process_ = nullptr;
    if (ok) progress_->setValue(1000);
    AppendLog(message);
    ShowPage(Page::FINISHED, ok ? tr("<h3>Done</h3><p>%1</p>").arg(message.toHtmlEscaped())
                                : tr("<h3>The copy did not finish</h3><p>%1</p>").arg(message.toHtmlEscaped()));
    status_->setText(message);
}
