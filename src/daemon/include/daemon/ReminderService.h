#pragma once

#include <ctime>
#include <memory>

#include "core/Task.h"
#include "core/TaskRepository.h"
#include "daemon/NotificationSender.h"

/**
 * ReminderService manages periodic task checking and notification triggering.
 *
 * Responsibilities:
 * - Determine which tasks need reminders based on current time
 * - Handle snooze periods and repeat intervals
 * - Update lastNotifiedAt timestamps
 * - Trigger notifications via NotificationSender
 * - Persist changes back to TaskRepository
 */
class ReminderService {
  public:
    /**
     * Constructor.
     *
     * @param repo Reference to TaskRepository for reading/writing tasks
     * @param sender Unique pointer to NotificationSender implementation
     */
    ReminderService(TaskRepository& repo, std::unique_ptr<NotificationSender> sender);

    /**
     * Check all tasks and send notifications as needed.
     *
     * Logic:
     * 1. For each task:
     *    - Skip if completed
     *    - Skip if dueTime is in the future and dueTime > 0
     *    - Skip if currently snoozed
     *    - Check if enough time has passed since last notification
     *    - If yes, send notification and update lastNotifiedAt
     * 2. Save any changes back to repository
     */
    void checkAndNotify();

    /**
     * Get the current Unix timestamp.
     */
    static int64_t getCurrentTime();

  private:
    TaskRepository& repo_;
    std::unique_ptr<NotificationSender> sender_;

    /**
     * Build notification title and body from a task.
     */
    void buildNotificationContent(const Task& task, std::string& title, std::string& body) const;

    /**
     * Determine the effective reminder interval for a task.
     * If task.repeatIntervalMinutes is -1 or <= 0, uses default from config.
     */
    int getEffectiveReminderInterval(const Task& task) const;

    /**
     * Check if a task needs notification based on time criteria.
     * @param task The task to check
     * @param currentTime Current Unix timestamp
     * @return true if notification should be sent
     */
    bool shouldNotify(const Task& task, int64_t currentTime) const;
};
