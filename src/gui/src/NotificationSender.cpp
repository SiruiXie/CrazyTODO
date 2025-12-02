#include "NotificationSender.h"

#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cstring>
#include <iostream>

// Helper function to escape special characters in AppleScript strings
static std::string escapeAppleScriptString(const std::string &str) {
    std::string escaped;
    for (char c : str) {
        if (c == '"') {
            escaped += "\\\"";
        } else if (c == '\\') {
            escaped += "\\\\";
        } else {
            escaped += c;
        }
    }
    return escaped;
}

#ifdef __APPLE__
class AppleScriptNotificationSender : public NotificationSender {
  public:
    void send(const std::string &title, const std::string &body) override;
};

void AppleScriptNotificationSender::send(const std::string &title, const std::string &body) {
    if (title.empty() && body.empty()) {
        return;
    }

    // Escape special characters to prevent AppleScript injection
    std::string safe_title = escapeAppleScriptString(title);
    std::string safe_body = escapeAppleScriptString(body);

    // Create AppleScript content with escaped strings
    std::string script = R"(display notification ")" + safe_body + R"(" with title ")" + safe_title + R"(")";

    // Write to temporary file
    const char *temp_dir = "/tmp";
    std::string temp_path = std::string(temp_dir) + "/todo_notification_XXXXXX";

    char temp_path_array[temp_path.length() + 1];
    std::strcpy(temp_path_array, temp_path.c_str());

    int fd = mkstemp(temp_path_array);
    if (fd < 0) {
        return;
    }

    ssize_t written = write(fd, script.c_str(), script.length());
    close(fd);

    if (written <= 0) {
        unlink(temp_path_array);
        return;
    }

    // Execute osascript
    const char *argv[] = {"osascript", temp_path_array, nullptr};
    pid_t pid = 0;

    int ret = posix_spawn(&pid, "/usr/bin/osascript", nullptr, nullptr, (char *const *)argv, nullptr);

    if (ret == 0) {
        int status = 0;
        waitpid(pid, &status, 0);
    }

    unlink(temp_path_array);
}

#else
class DefaultNotificationSender : public NotificationSender {
  public:
    void send(const std::string &title, const std::string &body) override {
        std::cout << "[Notification] " << title << ": " << body << std::endl;
    }
};
#endif

std::unique_ptr<NotificationSender> NotificationSender::createForPlatform() {
#ifdef __APPLE__
    return std::make_unique<AppleScriptNotificationSender>();
#else
    return std::make_unique<DefaultNotificationSender>();
#endif
}
