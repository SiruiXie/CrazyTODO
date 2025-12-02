#include "daemon/ReminderService.h"

#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>

ReminderService::ReminderService(TaskRepository& repo, std::unique_ptr<NotificationSender> sender)
    : repo_(repo), sender_(std::move(sender)) {
}

int64_t ReminderService::getCurrentTime() {
    return static_cast<int64_t>(std::time(nullptr));
}

int ReminderService::getEffectiveReminderInterval(const Task& task) const {
    if (task.repeatIntervalMinutes <= 0) {
        return repo_.getConfig().defaultReminderIntervalMinutes;
    }
    return task.repeatIntervalMinutes;
}

void ReminderService::buildNotificationContent(const Task& task, std::string& title, std::string& body) const {
    title = "Todo Reminder";
    body = task.title;

    if (!task.description.empty()) {
        body += "\n" + task.description;
    } else {
        body += "\n当前任务没有描述";
    }

    // Add due time info
    if (task.dueTime > 0) {
        std::time_t dueTime = task.dueTime;
        std::tm* tm_info = std::localtime(&dueTime);
        char buffer[64];
        std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M", tm_info);
        body += "\n截止时间: " + std::string(buffer);
    }
}

bool ReminderService::shouldNotify(const Task& task, int64_t currentTime) const {
    // Skip completed tasks
    if (task.completed) {
        return false;
    }

    // Get effective reminder interval
    int intervalMinutes = getEffectiveReminderInterval(task);
    int64_t intervalSeconds = static_cast<int64_t>(intervalMinutes) * 60;

    // Check if task is within reminder window
    if (task.dueTime > 0) {
        // Task has a due time
        int64_t reminderStartTime = task.dueTime - intervalSeconds;

        // If current time is before reminder window, don't notify yet
        if (currentTime < reminderStartTime) {
            return false;
        }
        // Current time is within or past reminder window
    }

    // Skip if currently snoozed
    if (task.snoozedUntil > 0 && currentTime < task.snoozedUntil) {
        return false;
    }

    // If never notified, send notification
    if (task.lastNotifiedAt == 0) {
        return true;
    }

    // If enough time has passed since last notification, send notification again
    if (currentTime - task.lastNotifiedAt >= intervalSeconds) {
        return true;
    }

    return false;
}

void ReminderService::checkAndNotify() {
    int64_t currentTime = getCurrentTime();
    bool changed = false;

    auto& tasks = repo_.tasks();

    for (auto& task : tasks) {
        if (shouldNotify(task, currentTime)) {
            std::string title, body;
            buildNotificationContent(task, title, body);

            std::cout << "[" << format_timestamp(currentTime) << "] Sending notification: " << title << " - " << body
                      << std::endl;

            if (sender_->sendNotification(title, body)) {
                task.lastNotifiedAt = currentTime;
                task.updatedAt = currentTime;
                changed = true;
            } else {
                std::cerr << "Failed to send notification for task: " << task.id << std::endl;
            }
        }
    }

    // Save changes if any
    if (changed) {
        if (!repo_.save()) {
            std::cerr << "Failed to save updated task states" << std::endl;
        }
    }
}
