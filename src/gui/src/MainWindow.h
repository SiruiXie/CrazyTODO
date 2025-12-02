#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QCheckBox>
#include <QDateTimeEdit>
#include <QDialog>
#include <QLineEdit>
#include <QMainWindow>
#include <QProcess>
#include <QPushButton>
#include <QSpinBox>
#include <QTextEdit>
#include <memory>

#include "core/Task.h"
#include "core/TaskRepository.h"

class NotificationSender;
class ModernTableWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT

  public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

  protected:
    void closeEvent(QCloseEvent *event) override;

  private slots:
    void addTask();
    void editTask();
    void deleteTask();
    void toggleTaskCompleted();
    void refreshTasks();
    void openSettings();
    void testNotification();

  private:
    void setupUI();
    void loadTasks();
    void saveTasks();
    void updateTaskTable();
    void autoAdjustHeight();
    QString formatTime(time_t timestamp);
    void startDaemon();
    void stopDaemon();
    void checkOverdueTasks();

    // UI Components
    ModernTableWidget *taskTable;
    QPushButton *addBtn;
    QPushButton *editBtn;
    QPushButton *deleteBtn;
    QPushButton *settingsBtn;

    // Data
    std::unique_ptr<TaskRepository> repository;
    std::unique_ptr<NotificationSender> notificationSender;
    std::vector<Task> tasks;

    // Daemon process
    QProcess *daemonProcess;
};

// Task Editor Dialog
class TaskEditorDialog : public QDialog {
    Q_OBJECT

  public:
    TaskEditorDialog(const Task *task = nullptr, QWidget *parent = nullptr);
    Task getTask() const;

  private slots:
    void accept() override;

  private:
    void setupUI(const Task *task);

    QLineEdit *titleEdit;
    QTextEdit *descEdit;
    QDateTimeEdit *dueTimeEdit;
    QSpinBox *intervalSpinBox;
    QCheckBox *completedCheckBox;
    Task editedTask;
    bool isEditing;
};

// Settings Dialog
class SettingsDialog : public QDialog {
    Q_OBJECT

  public:
    struct Settings {
        int defaultReminderIntervalMinutes;
        int checkIntervalSeconds;
        QString emailAddress;
        QString smtpServer;
        int smtpPort;
        bool useEmailNotification;
    };

    SettingsDialog(const Settings &current, QWidget *parent = nullptr);
    Settings getSettings() const;

  private slots:
    void accept() override;

  private:
    void setupUI(const Settings &current);

    QSpinBox *reminderIntervalSpinBox;
    QSpinBox *checkIntervalSpinBox;
    QLineEdit *emailEdit;
    QLineEdit *smtpServerEdit;
    QSpinBox *smtpPortSpinBox;
    QCheckBox *useEmailCheckBox;
};

#endif  // MAINWINDOW_H
