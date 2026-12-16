// SPDX-License-Identifier: MIT
// The window from the application menu: choose a screen saver, preview it, set when it starts.
#pragma once

#include "settings.h"

#include <QWidget>

class QCheckBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QQuickWidget;
class QSpinBox;
class SaverSession;

class SettingsWindow : public QWidget
{
    Q_OBJECT
public:
    explicit SettingsWindow(QWidget *parent = nullptr);

private:
    Settings current() const;
    void saverChanged();
    void updateLockWarning();
    void previewFullScreen();
    void apply();

    QListWidget *m_list = nullptr;
    QQuickWidget *m_preview = nullptr;
    QLabel *m_description = nullptr;
    QWidget *m_folderRow = nullptr;
    QWidget *m_messageRow = nullptr;
    QLineEdit *m_message = nullptr;
    QPushButton *m_backgroundColor = nullptr;
    QPushButton *m_textColor = nullptr;
    QWidget *m_geckoRow = nullptr;
    class QComboBox *m_geckoSize = nullptr;
    QLineEdit *m_folder = nullptr;
    QSpinBox *m_minutes = nullptr;
    QCheckBox *m_enabled = nullptr;
    QLabel *m_lockWarning = nullptr;
    QLabel *m_status = nullptr;
    SaverSession *m_fullPreview = nullptr;
};
