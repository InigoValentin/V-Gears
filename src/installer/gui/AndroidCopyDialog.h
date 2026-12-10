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

#pragma once

#include <QtWidgets/QDialog>
#include <vector>
#include "installer/steps/AndroidCopy.h"

class QCheckBox;
class QComboBox;
class QLabel;
class QPlainTextEdit;
class QProcess;
class QProgressBar;
class QPushButton;
class QTextBrowser;

/**
 * Window that copies the installed game to an Android phone with adb.
 *
 * It looks for adb and for a phone when it opens. If adb or the phone are not there, it explains how to install adb
 * and how to enable USB debugging. When there is a phone, a button starts the copy.
 */
class AndroidCopyDialog : public QDialog{

    public:

        /**
         * Constructor.
         *
         * @param install_dir Installation directory.
         * @param data_dir Folder of the V-Gears data files. May be empty.
         * @param parent Parent window.
         */
        AndroidCopyDialog(const QString& install_dir, const QString& data_dir, QWidget* parent = nullptr);

        /**
         * Stops a copy that is running.
         */
        void reject() override;

    private:

        enum class Page{NO_ADB, NO_DEVICE, READY, COPYING, FINISHED};

        /**
         * Looks for adb and the phones, and shows what the user has to do.
         */
        void Refresh();

        void ShowPage(Page page, const QString& text);

        /**
         * Starts the copy of the item of the list at the index, or ends it if there are no more.
         */
        void CopyItem(size_t index);

        void StartCopy();

        /**
         * Looks for the apps (release and debug) installed on the chosen phone, and enables the copy if there is one.
         */
        void UpdatePackages();

        void Finish(bool ok, const QString& message);

        void AppendLog(const QString& text);

        /**
         * Makes a human readable size.
         */
        static QString Size(uint64_t bytes);

        QString install_dir_;
        QString data_dir_;
        QString adb_;
        std::vector<AndroidCopy::Device> devices_;
        std::vector<AndroidCopy::Item> items_;
        std::string serial_;
        std::string package_;
        QString ready_text_;
        uint64_t total_bytes_ = 0;
        uint64_t done_bytes_ = 0;
        bool cancelled_ = false;
        bool copying_ = false;
        QProcess* process_ = nullptr;

        QTextBrowser* text_ = nullptr;
        QComboBox* device_list_ = nullptr;
        QComboBox* package_list_ = nullptr;
        QCheckBox* copy_user_ = nullptr;
        QProgressBar* progress_ = nullptr;
        QLabel* status_ = nullptr;
        QPlainTextEdit* log_ = nullptr;
        QPushButton* refresh_button_ = nullptr;
        QPushButton* copy_button_ = nullptr;
        QPushButton* close_button_ = nullptr;
};
