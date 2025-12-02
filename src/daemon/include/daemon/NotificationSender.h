#pragma once

#include <string>

/**
 * Abstract base class for sending notifications.
 *
 * This abstraction allows different platform implementations:
 * - macOS: AppleScript via osascript
 * - Windows: WinAPI or Toast notifications
 * - Linux: DBus / systemd notifications
 */
class NotificationSender {
  public:
    virtual ~NotificationSender() = default;

    /**
     * Send a system notification.
     *
     * @param title Notification title (e.g., "Todo Reminder")
     * @param body Notification body content
     * @return true if notification was sent successfully, false otherwise
     */
    virtual bool sendNotification(const std::string& title, const std::string& body) = 0;

    /**
     * Factory method to create a platform-appropriate NotificationSender.
     * On macOS: returns AppleScriptNotificationSender
     * On Windows: could return WinAPINotificationSender (not implemented here)
     * On Linux: could return DBusNotificationSender (not implemented here)
     *
     * @return unique_ptr to concrete implementation
     */
    static std::unique_ptr<NotificationSender> createForPlatform();
};

/**
 * macOS implementation using AppleScript via osascript.
 *
 * Safe approach:
 * - Writes AppleScript to a temporary file
 * - Calls osascript with file path
 * - Avoids shell escaping issues by not embedding content in shell command
 */
class AppleScriptNotificationSender : public NotificationSender {
  public:
    bool sendNotification(const std::string& title, const std::string& body) override;
};
