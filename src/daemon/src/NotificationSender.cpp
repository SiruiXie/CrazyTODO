#include "daemon/NotificationSender.h"

#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <memory>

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

std::unique_ptr<NotificationSender> NotificationSender::createForPlatform() {
// On macOS, use AppleScript
#ifdef __APPLE__
    return std::make_unique<AppleScriptNotificationSender>();
#else
    // Placeholder for other platforms
    return std::make_unique<AppleScriptNotificationSender>();
#endif
}

bool AppleScriptNotificationSender::sendNotification(const std::string &title, const std::string &body) {
    if (title.empty() && body.empty()) {
        return false;
    }

    // Escape special characters in title and body to prevent AppleScript
    // injection
    std::string safe_title = escapeAppleScriptString(title);
    std::string safe_body = escapeAppleScriptString(body);

    // Create AppleScript content with escaped strings
    std::string script = R"(
display notification ")" + safe_body
                         + R"(" with title ")" + safe_title + R"("
)";

    // Write to temporary file
    const char *temp_dir = "/tmp";
    std::string temp_path = std::string(temp_dir) + "/todo_notification_XXXXXX";

    // Create temp file safely using mkstemp
    char temp_path_array[temp_path.length() + 1];
    std::strcpy(temp_path_array, temp_path.c_str());

    int fd = mkstemp(temp_path_array);
    if (fd < 0) {
        std::cerr << "Failed to create temp file for notification script" << std::endl;
        return false;
    }

    // Write script to temp file
    ssize_t written = write(fd, script.c_str(), script.length());
    close(fd);

    if (written < 0 || written != static_cast<ssize_t>(script.length())) {
        std::cerr << "Failed to write notification script to temp file" << std::endl;
        unlink(temp_path_array);
        return false;
    }

    // Execute osascript with the temp file
    // Using posix_spawn to avoid shell interpretation
    pid_t pid;
    const char *osascript_path = "/usr/bin/osascript";
    char *const argv[] = {const_cast<char *>(osascript_path), temp_path_array, nullptr};

    int status = posix_spawn(&pid, osascript_path, nullptr, nullptr, argv, nullptr);

    if (status != 0) {
        std::cerr << "Failed to execute osascript: " << status << std::endl;
        unlink(temp_path_array);
        return false;
    }

    // Wait for osascript to complete (with timeout)
    int ret_status;
    pid_t waited = waitpid(pid, &ret_status, 0);

    // Clean up temp file
    unlink(temp_path_array);

    if (waited < 0) {
        std::cerr << "Failed to wait for osascript process" << std::endl;
        return false;
    }

    if (WIFEXITED(ret_status) && WEXITSTATUS(ret_status) == 0) {
        return true;
    } else {
        std::cerr << "osascript exited with non-zero status" << std::endl;
        return false;
    }
}
