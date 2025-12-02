#include "MainWindow.h"

#include <QApplication>
#include <QColor>
#include <QDateTime>
#include <QDebug>
#include <QDesktopServices>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPalette>
#include <QProcess>
#include <QScrollArea>
#include <QSettings>
#include <QStandardPaths>
#include <QUrl>
#include <QVBoxLayout>
#include <algorithm>
#include <ctime>

#include "ModernTableWidget.h"
#include "NotificationSender.h"
#include "ThemeManager.h"

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent), daemonProcess(nullptr) {
    setWindowTitle("CrzyTODO - Task Reminder");
    // Fixed width; height will auto-fit content and be fixed per content
    setFixedWidth(1000);

    // 应用主题
    auto theme = ThemeManager::currentTheme();
    ThemeManager::applyTheme(theme);

    repository = std::make_unique<TaskRepository>();
    notificationSender = NotificationSender::createForPlatform();

    setupUI();
    loadTasks();
    checkOverdueTasks();  // Check for overdue tasks on startup
    startDaemon();        // Start daemon process

    // Load settings
    QSettings settings("CrzyTODO", "CrzyTODO");
    if (settings.contains("window_state")) {
        restoreGeometry(settings.value("window_state").toByteArray());
    }
}

MainWindow::~MainWindow() {
    stopDaemon();
    QSettings settings("CrzyTODO", "CrzyTODO");
    settings.setValue("window_state", saveGeometry());
}

void MainWindow::closeEvent(QCloseEvent *event) {
    stopDaemon();
    QMainWindow::closeEvent(event);
}

void MainWindow::setupUI() {
    QWidget *central = new QWidget(this);
    central->setContentsMargins(0, 0, 0, 0);

    // Scroll area for tasks when too many items
    QScrollArea *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);

    QWidget *scrollWidget = new QWidget();
    QVBoxLayout *layout = new QVBoxLayout(scrollWidget);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(16);

    // Title with enhanced styling
    QLabel *titleLabel = new QLabel("Your Tasks", this);
    QFont titleFont = titleLabel->font();
    titleFont.setPointSize(20);
    titleFont.setBold(true);
    titleLabel->setFont(titleFont);
    layout->addWidget(titleLabel);

    // Task table - use modern widget with glass effect
    taskTable = new ModernTableWidget(this);
    taskTable->setColumnCount(6);
    taskTable->setHorizontalHeaderLabels(
        {"Title", "Description", "Due Time", "Interval (min)", "Completed", "Actions"});
    taskTable->horizontalHeader()->setStretchLastSection(true);
    taskTable->setColumnWidth(0, 150);
    taskTable->setColumnWidth(1, 200);
    taskTable->setColumnWidth(2, 150);
    taskTable->setColumnWidth(3, 100);
    taskTable->setColumnWidth(4, 80);
    taskTable->setColumnWidth(5, 150);

    // 应用现代化样式
    auto theme = ThemeManager::currentTheme();
    taskTable->setStyleSheet(ThemeManager::getTableStylesheet(theme));
    taskTable->setShadowEffect(true, 12, 4, 25);
    taskTable->setRowSpacing(4);
    taskTable->setGlassEffect(85);

    layout->addWidget(taskTable);

    // Buttons layout with spacing
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->setSpacing(10);

    addBtn = new QPushButton("Add Task", this);
    addBtn->setStyleSheet(ThemeManager::getButtonStylesheet(theme));
    addBtn->setMinimumHeight(36);
    connect(addBtn, &QPushButton::clicked, this, &MainWindow::addTask);
    buttonLayout->addWidget(addBtn);

    editBtn = new QPushButton("Edit", this);
    editBtn->setStyleSheet(ThemeManager::getButtonStylesheet(theme));
    editBtn->setMinimumHeight(36);
    connect(editBtn, &QPushButton::clicked, this, &MainWindow::editTask);
    buttonLayout->addWidget(editBtn);

    deleteBtn = new QPushButton("Delete", this);
    deleteBtn->setStyleSheet(ThemeManager::getButtonStylesheet(theme));
    deleteBtn->setMinimumHeight(36);
    connect(deleteBtn, &QPushButton::clicked, this, &MainWindow::deleteTask);
    buttonLayout->addWidget(deleteBtn);

    settingsBtn = new QPushButton("Settings", this);
    settingsBtn->setStyleSheet(ThemeManager::getButtonStylesheet(theme));
    settingsBtn->setMinimumHeight(36);
    connect(settingsBtn, &QPushButton::clicked, this, &MainWindow::openSettings);
    buttonLayout->addWidget(settingsBtn);

    QPushButton *testBtn = new QPushButton("Test Notification", this);
    testBtn->setStyleSheet(ThemeManager::getButtonStylesheet(theme));
    testBtn->setMinimumHeight(36);
    connect(testBtn, &QPushButton::clicked, this, &MainWindow::testNotification);
    buttonLayout->addWidget(testBtn);

    buttonLayout->addStretch();
    layout->addLayout(buttonLayout);

    layout->addStretch();
    scrollWidget->setLayout(layout);
    scrollArea->setWidget(scrollWidget);

    QVBoxLayout *mainLayout = new QVBoxLayout(central);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);
    mainLayout->addWidget(scrollArea);
    central->setLayout(mainLayout);
    setCentralWidget(central);
}

void MainWindow::loadTasks() {
    if (repository->load()) {
        tasks = repository->tasks();
    } else {
        tasks.clear();
    }
    updateTaskTable();
}

void MainWindow::updateTaskTable() {
    taskTable->setRowCount(0);

    for (size_t i = 0; i < tasks.size(); ++i) {
        const Task &task = tasks[i];
        int row = taskTable->rowCount();
        taskTable->insertRow(row);

        // Title
        auto titleItem = new QTableWidgetItem(QString::fromStdString(task.title));
        taskTable->setItem(row, 0, titleItem);

        // Description
        auto descItem = new QTableWidgetItem(QString::fromStdString(task.description));
        taskTable->setItem(row, 1, descItem);

        // Due Time
        QString dueTimeStr = task.dueTime > 0 ? formatTime(task.dueTime) : "-";
        auto dueItem = new QTableWidgetItem(dueTimeStr);
        taskTable->setItem(row, 2, dueItem);

        // Interval
        QString intervalStr =
            task.repeatIntervalMinutes == -1 ? "default" : QString::number(task.repeatIntervalMinutes);
        auto intervalItem = new QTableWidgetItem(intervalStr);
        taskTable->setItem(row, 3, intervalItem);

        // Completed checkbox
        auto completedItem = new QTableWidgetItem();
        completedItem->setCheckState(task.completed ? Qt::Checked : Qt::Unchecked);
        completedItem->setData(Qt::UserRole, (int)i);  // Store task index
        taskTable->setItem(row, 4, completedItem);

        // Actions button (centered in cell)
        auto actionBtn = new QPushButton("View/Edit");
        actionBtn->setMinimumHeight(32);
        actionBtn->setMinimumWidth(96);
        actionBtn->setStyleSheet(ThemeManager::getButtonStylesheet(ThemeManager::currentTheme()));
        auto actionContainer = new QWidget();
        auto actionLayout = new QHBoxLayout(actionContainer);
        actionLayout->setContentsMargins(0, 0, 0, 0);
        actionLayout->setSpacing(0);
        actionLayout->addStretch();
        actionLayout->addWidget(actionBtn);
        actionLayout->addStretch();
        connect(actionBtn, &QPushButton::clicked, this, [this, i]() {
            TaskEditorDialog dialog(&tasks[i], this);
            if (dialog.exec() == QDialog::Accepted) {
                tasks[i] = dialog.getTask();
                saveTasks();
                updateTaskTable();
            }
        });
        taskTable->setCellWidget(row, 5, actionContainer);
    }

    // Adjust window height to fit content (up to a cap), then fix it
    autoAdjustHeight();
}

void MainWindow::autoAdjustHeight() {
    // Calculate a reasonable fixed height based on visible rows (cap to enable scrolling)
    int rows = taskTable->rowCount();
    int visibleRows = std::min(rows, 8);  // show up to 8 rows without scrolling

    int headerH = taskTable->horizontalHeader()->height();
    int frame = taskTable->frameWidth() * 2;
    int rowsH = 0;
    if (visibleRows > 0) {
        for (int r = 0; r < visibleRows; ++r)
            rowsH += taskTable->rowHeight(r);
    } else {
        rowsH = taskTable->verticalHeader()->defaultSectionSize();
    }
    int tableH = headerH + rowsH + frame;

    // Approximate other UI heights
    int titleH = 40;             // title label area
    int buttonsH = 36 + 10;      // buttons + spacing
    int margins = 16 + 16 + 16;  // layout paddings and spacing
    int contentH = 16 + titleH + 16 + tableH + 16 + buttonsH + 16;

    int maxH = 700;  // cap height; beyond this, scroll area takes over
    int fixedH = std::min(contentH, maxH);
    setFixedHeight(fixedH);
}

void MainWindow::addTask() {
    TaskEditorDialog dialog(nullptr, this);
    if (dialog.exec() == QDialog::Accepted) {
        tasks.push_back(dialog.getTask());
        saveTasks();
        updateTaskTable();
    }
}

void MainWindow::editTask() {
    int row = taskTable->currentRow();
    if (row < 0) {
        return;
    }

    TaskEditorDialog dialog(&tasks[row], this);
    if (dialog.exec() == QDialog::Accepted) {
        tasks[row] = dialog.getTask();
        saveTasks();
        updateTaskTable();
    }
}

void MainWindow::deleteTask() {
    int row = taskTable->currentRow();
    if (row < 0) {
        return;
    }

    if (QMessageBox::question(this, "Confirm", "Delete this task?") == QMessageBox::Yes) {
        tasks.erase(tasks.begin() + row);
        saveTasks();
        updateTaskTable();
    }
}

void MainWindow::toggleTaskCompleted() {
    // This is handled by the checkbox in updateTaskTable
}

void MainWindow::refreshTasks() {
    loadTasks();
}

void MainWindow::saveTasks() {
    // Update repository's task list with our local copy
    repository->tasks() = tasks;
    repository->save();
}

void MainWindow::openSettings() {
    SettingsDialog::Settings current;
    current.defaultReminderIntervalMinutes = 5;
    current.checkIntervalSeconds = 60;

    QSettings qsettings("CrzyTODO", "CrzyTODO");
    current.emailAddress = qsettings.value("email", "").toString();
    current.smtpServer = qsettings.value("smtp_server", "smtp.gmail.com").toString();
    current.smtpPort = qsettings.value("smtp_port", 587).toInt();
    current.useEmailNotification = qsettings.value("use_email", false).toBool();

    SettingsDialog dialog(current, this);
    if (dialog.exec() == QDialog::Accepted) {
        auto settings = dialog.getSettings();
        qsettings.setValue("email", settings.emailAddress);
        qsettings.setValue("smtp_server", settings.smtpServer);
        qsettings.setValue("smtp_port", settings.smtpPort);
        qsettings.setValue("use_email", settings.useEmailNotification);
    }
}

void MainWindow::testNotification() {
    if (notificationSender) {
        notificationSender->send("CrzyTODO Test", "This is a test notification from CrzyTODO");
    }
}

QString MainWindow::formatTime(time_t timestamp) {
    return QDateTime::fromSecsSinceEpoch(timestamp).toString("yyyy-MM-dd HH:mm");
}

// ============================================================================
// TaskEditorDialog Implementation
// ============================================================================

TaskEditorDialog::TaskEditorDialog(const Task *task, QWidget *parent) : QDialog(parent), isEditing(task != nullptr) {
    setWindowTitle(isEditing ? "Edit Task" : "New Task");
    setGeometry(100, 100, 500, 400);

    if (task) {
        editedTask = *task;
    } else {
        editedTask.id = make_unique_id();
        editedTask.title = "";
        editedTask.description = "";
        editedTask.dueTime = 0;
        editedTask.repeatIntervalMinutes = -1;
        editedTask.completed = false;
        editedTask.snoozedUntil = 0;
        editedTask.lastNotifiedAt = 0;
        editedTask.createdAt = std::time(nullptr);
        editedTask.updatedAt = std::time(nullptr);
    }

    setupUI(task);
}

void TaskEditorDialog::setupUI(const Task *task) {
    QVBoxLayout *layout = new QVBoxLayout(this);

    // Title
    layout->addWidget(new QLabel("Title *:"));
    titleEdit = new QLineEdit();
    titleEdit->setText(QString::fromStdString(editedTask.title));
    layout->addWidget(titleEdit);

    // Description
    layout->addWidget(new QLabel("Description:"));
    descEdit = new QTextEdit();
    descEdit->setText(QString::fromStdString(editedTask.description));
    descEdit->setMaximumHeight(80);
    layout->addWidget(descEdit);

    // Due Time
    layout->addWidget(new QLabel("Due Time:"));
    dueTimeEdit = new QDateTimeEdit();
    dueTimeEdit->setCalendarPopup(true);
    if (editedTask.dueTime > 0) {
        dueTimeEdit->setDateTime(QDateTime::fromSecsSinceEpoch(editedTask.dueTime));
    } else {
        dueTimeEdit->setDateTime(QDateTime::currentDateTime());
    }
    layout->addWidget(dueTimeEdit);

    // Repeat Interval
    layout->addWidget(new QLabel("Reminder Interval (minutes, -1 for default):"));
    intervalSpinBox = new QSpinBox();
    intervalSpinBox->setMinimum(-1);
    intervalSpinBox->setMaximum(10080);  // One week
    intervalSpinBox->setValue(editedTask.repeatIntervalMinutes);
    layout->addWidget(intervalSpinBox);

    // Completed
    completedCheckBox = new QCheckBox("Completed");
    completedCheckBox->setChecked(editedTask.completed);
    layout->addWidget(completedCheckBox);

    // Buttons
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    QPushButton *saveBtn = new QPushButton("Save");
    QPushButton *cancelBtn = new QPushButton("Cancel");

    connect(saveBtn, &QPushButton::clicked, this, &TaskEditorDialog::accept);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);

    buttonLayout->addWidget(saveBtn);
    buttonLayout->addWidget(cancelBtn);
    layout->addLayout(buttonLayout);

    setLayout(layout);
}

void TaskEditorDialog::accept() {
    if (titleEdit->text().isEmpty()) {
        QMessageBox::warning(this, "Error", "Title cannot be empty!");
        return;
    }

    editedTask.title = titleEdit->text().toStdString();
    editedTask.description = descEdit->toPlainText().toStdString();
    editedTask.dueTime = dueTimeEdit->dateTime().toSecsSinceEpoch();
    editedTask.repeatIntervalMinutes = intervalSpinBox->value();
    editedTask.completed = completedCheckBox->isChecked();
    editedTask.updatedAt = std::time(nullptr);

    QDialog::accept();
}

Task TaskEditorDialog::getTask() const {
    return editedTask;
}

// ============================================================================
// SettingsDialog Implementation
// ============================================================================

SettingsDialog::SettingsDialog(const Settings &current, QWidget *parent) : QDialog(parent) {
    setWindowTitle("Settings");
    setGeometry(100, 100, 400, 350);
    setupUI(current);
}

void SettingsDialog::setupUI(const Settings &current) {
    QVBoxLayout *layout = new QVBoxLayout(this);

    // Reminder Interval
    layout->addWidget(new QLabel("Default Reminder Interval (minutes):"));
    reminderIntervalSpinBox = new QSpinBox();
    reminderIntervalSpinBox->setMinimum(1);
    reminderIntervalSpinBox->setMaximum(10080);
    reminderIntervalSpinBox->setValue(current.defaultReminderIntervalMinutes);
    layout->addWidget(reminderIntervalSpinBox);

    // Check Interval
    layout->addWidget(new QLabel("Daemon Check Interval (seconds):"));
    checkIntervalSpinBox = new QSpinBox();
    checkIntervalSpinBox->setMinimum(10);
    checkIntervalSpinBox->setMaximum(3600);
    checkIntervalSpinBox->setValue(current.checkIntervalSeconds);
    layout->addWidget(checkIntervalSpinBox);

    layout->addWidget(new QLabel(""));

    // Email Settings
    useEmailCheckBox = new QCheckBox("Enable Email Notifications");
    useEmailCheckBox->setChecked(current.useEmailNotification);
    layout->addWidget(useEmailCheckBox);

    layout->addWidget(new QLabel("Email Address:"));
    emailEdit = new QLineEdit();
    emailEdit->setText(current.emailAddress);
    layout->addWidget(emailEdit);

    layout->addWidget(new QLabel("SMTP Server:"));
    smtpServerEdit = new QLineEdit();
    smtpServerEdit->setText(current.smtpServer);
    layout->addWidget(smtpServerEdit);

    layout->addWidget(new QLabel("SMTP Port:"));
    smtpPortSpinBox = new QSpinBox();
    smtpPortSpinBox->setMinimum(1);
    smtpPortSpinBox->setMaximum(65535);
    smtpPortSpinBox->setValue(current.smtpPort);
    layout->addWidget(smtpPortSpinBox);

    layout->addStretch();

    // Buttons
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    QPushButton *saveBtn = new QPushButton("Save");
    QPushButton *cancelBtn = new QPushButton("Cancel");

    connect(saveBtn, &QPushButton::clicked, this, &SettingsDialog::accept);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);

    buttonLayout->addWidget(saveBtn);
    buttonLayout->addWidget(cancelBtn);
    layout->addLayout(buttonLayout);

    setLayout(layout);
}

void SettingsDialog::accept() {
    QDialog::accept();
}

SettingsDialog::Settings SettingsDialog::getSettings() const {
    return {reminderIntervalSpinBox->value(), checkIntervalSpinBox->value(), emailEdit->text(),
            smtpServerEdit->text(),           smtpPortSpinBox->value(),      useEmailCheckBox->isChecked()};
}

// ============================================================================
// Daemon Management
// ============================================================================

void MainWindow::startDaemon() {
    if (daemonProcess != nullptr) {
        return;  // Daemon already running
    }

    // Get the path to the daemon executable
    QString daemonPath = QApplication::applicationDirPath() + "/todo_daemon";

    // Check if daemon exists
    QFileInfo daemonInfo(daemonPath);
    if (!daemonInfo.exists()) {
        qWarning() << "Daemon executable not found at:" << daemonPath;
        return;
    }

    daemonProcess = new QProcess(this);  // Parent is this, so auto-deleted on destruction
    daemonProcess->start(daemonPath);

    if (!daemonProcess->waitForStarted()) {
        qWarning() << "Failed to start daemon process";
        // Don't manually delete - parent will clean up
        daemonProcess = nullptr;
    } else {
        qDebug() << "Daemon process started successfully";
    }
}

void MainWindow::stopDaemon() {
    if (daemonProcess == nullptr) {
        return;
    }

    // Try graceful shutdown first
    daemonProcess->terminate();
    if (!daemonProcess->waitForFinished(2000)) {
        // Force kill if graceful shutdown fails
        daemonProcess->kill();
        daemonProcess->waitForFinished();
    }

    // Don't manually delete - parent (this) will clean up in destructor
    daemonProcess = nullptr;
    qDebug() << "Daemon process stopped";
}

void MainWindow::checkOverdueTasks() {
    time_t currentTime = time(nullptr);

    for (auto &task : tasks) {
        if (!task.completed && task.dueTime > 0 && task.dueTime <= currentTime && task.lastNotifiedAt == 0) {
            // This task is overdue and hasn't been notified yet
            // Mark it as notified so it will be reminded according to the interval
            task.lastNotifiedAt = currentTime;
        }
    }

    // Save the updated task list
    if (!tasks.empty()) {
        saveTasks();
    }
}
