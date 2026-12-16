// SPDX-License-Identifier: MIT
#include "settingswindow.h"
#include "session.h"
#include "watcher.h"

#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QPainter>
#include <QPixmap>
#include <QCoreApplication>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QQmlContext>
#include <QQuickWidget>
#include <QSpinBox>
#include <QStandardPaths>
#include <QVBoxLayout>

namespace {
// A colour button: shows the colour as a swatch and keeps it as "#rrggbb" in the "color" property
void setButtonColor(QPushButton *button, const QString &color)
{
    QPixmap swatch(28, 18);
    swatch.fill(Qt::transparent);
    QPainter painter(&swatch);
    painter.setPen(button->palette().color(QPalette::Mid));
    painter.setBrush(QColor(color));
    painter.drawRoundedRect(swatch.rect().adjusted(0, 0, -1, -1), 3, 3);
    painter.end();
    button->setIcon(QIcon(swatch));
    button->setIconSize(swatch.size());
    button->setProperty("color", color);
}
}

SettingsWindow::SettingsWindow(QWidget *parent)
    : QWidget(parent)
{
    setWindowTitle(QStringLiteral("Chameleon Screen"));
    const Settings settings = Settings::load();

    auto *layout = new QVBoxLayout(this);
    auto *top = new QHBoxLayout();
    layout->addLayout(top, 1);

    m_list = new QListWidget(this);
    m_list->setMaximumWidth(220);
    for (const Saver &saver : savers()) {
        auto *item = new QListWidgetItem(saver.name, m_list);
        item->setData(Qt::UserRole, saver.id);
        item->setToolTip(saver.description);
        if (saver.id == settings.saver) {
            m_list->setCurrentItem(item);
        }
    }
    top->addWidget(m_list);

    auto *right = new QVBoxLayout();
    top->addLayout(right, 1);
    m_preview = new QQuickWidget(this);
    m_preview->setResizeMode(QQuickWidget::SizeRootObjectToView);
    m_preview->setClearColor(Qt::black);
    m_preview->setMinimumSize(480, 270);
    right->addWidget(m_preview, 1);
    m_description = new QLabel(this);
    m_description->setWordWrap(true);
    right->addWidget(m_description);

    m_folderRow = new QWidget(this);
    auto *folderLayout = new QHBoxLayout(m_folderRow);
    folderLayout->setContentsMargins(0, 0, 0, 0);
    folderLayout->addWidget(new QLabel(QStringLiteral("Pictures from:"), m_folderRow));
    m_folder = new QLineEdit(settings.photoFolderOrDefault(), m_folderRow);
    folderLayout->addWidget(m_folder, 1);
    auto *browse = new QPushButton(QIcon::fromTheme(QStringLiteral("document-open-folder")),
                                   QStringLiteral("Choose…"), m_folderRow);
    folderLayout->addWidget(browse);
    right->addWidget(m_folderRow);
    connect(browse, &QPushButton::clicked, this, [this] {
        const QString folder = QFileDialog::getExistingDirectory(this, QStringLiteral("Folder with Pictures"), m_folder->text());
        if (!folder.isEmpty()) {
            m_folder->setText(folder);
            saverChanged();
        }
    });
    connect(m_folder, &QLineEdit::editingFinished, this, &SettingsWindow::saverChanged);

    m_messageRow = new QWidget(this);
    auto *messageLayout = new QHBoxLayout(m_messageRow);
    messageLayout->setContentsMargins(0, 0, 0, 0);
    messageLayout->addWidget(new QLabel(QStringLiteral("Text:"), m_messageRow));
    m_message = new QLineEdit(settings.message, m_messageRow);
    m_message->setMaxLength(Settings::MaxMessageLength);
    m_message->setPlaceholderText(QStringLiteral("Chameleon"));
    messageLayout->addWidget(m_message, 1);
    m_backgroundColor = new QPushButton(QStringLiteral("Background…"), m_messageRow);
    m_textColor = new QPushButton(QStringLiteral("Text Colour…"), m_messageRow);
    setButtonColor(m_backgroundColor, settings.backgroundColor);
    setButtonColor(m_textColor, settings.textColor);
    messageLayout->addWidget(m_backgroundColor);
    messageLayout->addWidget(m_textColor);
    right->addWidget(m_messageRow);
    for (QPushButton *button : {m_backgroundColor, m_textColor}) {
        connect(button, &QPushButton::clicked, this, [this, button] {
            const QColor chosen = QColorDialog::getColor(QColor(button->property("color").toString()), this,
                                                         button == m_backgroundColor ? QStringLiteral("Background Colour")
                                                                                     : QStringLiteral("Text Colour"));
            if (chosen.isValid()) {
                setButtonColor(button, chosen.name());
                saverChanged();
            }
        });
    }
    connect(m_message, &QLineEdit::editingFinished, this, &SettingsWindow::saverChanged);

    m_geckoRow = new QWidget(this);
    auto *geckoLayout = new QHBoxLayout(m_geckoRow);
    geckoLayout->setContentsMargins(0, 0, 0, 0);
    geckoLayout->addWidget(new QLabel(QStringLiteral("Gecko size:"), m_geckoRow));
    m_geckoSize = new QComboBox(m_geckoRow);
    const QList<QPair<QString, int>> sizes = {{QStringLiteral("Small"), 70}, {QStringLiteral("Normal"), 100},
                                              {QStringLiteral("Large"), 150}, {QStringLiteral("Extra Large"), 220}};
    for (const auto &[name, percent] : sizes) {
        m_geckoSize->addItem(name, percent);
    }
    // the saved size, or the nearest one in the list
    int nearest = 1;
    for (int i = 0; i < sizes.size(); ++i) {
        if (qAbs(sizes[i].second - settings.geckoSize) < qAbs(sizes[nearest].second - settings.geckoSize)) {
            nearest = i;
        }
    }
    m_geckoSize->setCurrentIndex(nearest);
    geckoLayout->addWidget(m_geckoSize);
    geckoLayout->addStretch();
    right->addWidget(m_geckoRow);
    connect(m_geckoSize, &QComboBox::currentIndexChanged, this, &SettingsWindow::saverChanged);

    auto *timing = new QHBoxLayout();
    m_enabled = new QCheckBox(QStringLiteral("Start the screen saver after"), this);
    m_enabled->setChecked(settings.enabled);
    m_minutes = new QSpinBox(this);
    m_minutes->setRange(Settings::MinMinutes, Settings::MaxMinutes);
    m_minutes->setValue(settings.minutes);
    m_minutes->setSuffix(QStringLiteral(" minutes"));
    timing->addWidget(m_enabled);
    timing->addWidget(m_minutes);
    timing->addWidget(new QLabel(QStringLiteral("without keyboard or mouse use"), this));
    timing->addStretch();
    layout->addLayout(timing);

    auto *lockRow = new QHBoxLayout();
    m_lockWarning = new QLabel(this);
    m_lockWarning->setWordWrap(true);
    lockRow->addWidget(m_lockWarning, 1);
    auto *lockSettings = new QPushButton(QIcon::fromTheme(QStringLiteral("system-lock-screen")),
                                         QStringLiteral("Screen Locking Settings…"), this);
    lockRow->addWidget(lockSettings);
    layout->addLayout(lockRow);
    connect(lockSettings, &QPushButton::clicked, this, [] {
        QProcess::startDetached(QStringLiteral("systemsettings"), {QStringLiteral("kcm_screenlocker")});
    });

    auto *note = new QLabel(QStringLiteral(
        "It doesn't start while something keeps the screen on, such as a video playing in a browser, "
        "and it closes when the screen locks. Plasma's own lock screen and screen turn-off still happen "
        "at the times set in System Settings."), this);
    note->setWordWrap(true);
    note->setEnabled(false);
    layout->addWidget(note);

    m_status = new QLabel(this);
    layout->addWidget(m_status);

    auto *buttons = new QDialogButtonBox(this);
    auto *fullScreen = buttons->addButton(QStringLiteral("Preview Full Screen"), QDialogButtonBox::ActionRole);
    fullScreen->setIcon(QIcon::fromTheme(QStringLiteral("view-fullscreen")));
    buttons->addButton(QDialogButtonBox::Apply);
    buttons->addButton(QDialogButtonBox::Close);
    layout->addWidget(buttons);
    connect(fullScreen, &QPushButton::clicked, this, &SettingsWindow::previewFullScreen);
    connect(buttons->button(QDialogButtonBox::Apply), &QPushButton::clicked, this, &SettingsWindow::apply);
    connect(buttons, &QDialogButtonBox::rejected, this, &QWidget::close);

    connect(m_list, &QListWidget::currentRowChanged, this, &SettingsWindow::saverChanged);
    connect(m_minutes, &QSpinBox::valueChanged, this, &SettingsWindow::updateLockWarning);
    connect(m_enabled, &QCheckBox::toggled, this, &SettingsWindow::updateLockWarning);
    connect(m_enabled, &QCheckBox::toggled, m_minutes, &QWidget::setEnabled);
    m_minutes->setEnabled(m_enabled->isChecked());
    if (!m_list->currentItem()) {
        m_list->setCurrentRow(0);
    }
    saverChanged();
    updateLockWarning();
    resize(820, 560);
}

Settings SettingsWindow::current() const
{
    Settings settings;
    settings.enabled = m_enabled->isChecked();
    settings.minutes = m_minutes->value();
    if (m_list->currentItem()) {
        settings.saver = m_list->currentItem()->data(Qt::UserRole).toString();
    }
    const QString folder = m_folder->text().trimmed();
    const QString pictures = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    settings.photoFolder = folder == pictures ? QString() : folder;
    const QString message = m_message->text().simplified();
    settings.message = message.isEmpty() ? QStringLiteral("Chameleon") : message;
    settings.backgroundColor = m_backgroundColor->property("color").toString();
    settings.textColor = m_textColor->property("color").toString();
    settings.geckoSize = m_geckoSize->currentData().toInt();
    return settings;
}

void SettingsWindow::saverChanged()
{
    const Settings settings = current();
    const Saver *saver = saverById(settings.saver);
    if (!saver) {
        return;
    }
    m_description->setText(saver->description);
    m_folderRow->setVisible(saver->id == QLatin1String("photos"));
    m_messageRow->setVisible(saver->id == QLatin1String("message"));
    m_geckoRow->setVisible(saver->id == QLatin1String("gecko"));
    setSaverContext(m_preview->rootContext(), settings, true);
    m_preview->setSource(QUrl());          // start the saver afresh (Photo Frame rereads its folder)
    m_preview->setSource(QUrl(saver->qml));
}

void SettingsWindow::updateLockWarning()
{
    const int lock = plasmaLockMinutes();
    if (m_enabled->isChecked() && lock > 0 && m_minutes->value() >= lock) {
        m_lockWarning->setText(QStringLiteral(
            "<b>Plasma locks the screen after %1 minutes</b>, before the screen saver would start. "
            "Choose fewer minutes here, or lock later in Screen Locking settings.").arg(lock));
    } else if (lock > 0) {
        m_lockWarning->setText(QStringLiteral("Plasma locks the screen after %1 minutes.").arg(lock));
    } else {
        m_lockWarning->setText(QStringLiteral("Plasma doesn't lock the screen by itself."));
    }
}

void SettingsWindow::previewFullScreen()
{
    // Uses the choices in the window, saved or not; any key, click or mouse movement ends it
    delete m_fullPreview;
    m_fullPreview = new SaverSession(current(), this);
    m_fullPreview->show();
}

void SettingsWindow::apply()
{
    const Settings settings = current();
    if (!settings.save()) {
        QMessageBox::warning(this, windowTitle(), QStringLiteral("The settings couldn't be saved to %1.").arg(Settings::path()));
        return;
    }
    const QString program = QCoreApplication::applicationFilePath();
    if (!setAutostart(settings.enabled, program)) {
        QMessageBox::warning(this, windowTitle(), QStringLiteral("The login entry %1 couldn't be changed.").arg(autostartPath()));
    }
    if (settings.enabled) {
        // A new watcher replaces a running one, so the new settings apply now
        QProcess::startDetached(program, {QStringLiteral("--watch")});
        m_status->setText(QStringLiteral("Saved. The screen saver starts after %1 minutes without input, also after the next login.")
                              .arg(settings.minutes));
    } else {
        Watcher::stopRunning();
        m_status->setText(QStringLiteral("Saved. The screen saver is turned off."));
    }
}
