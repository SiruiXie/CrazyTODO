#include "daemon/EmailNotificationSender.h"

#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>

std::unique_ptr<EmailNotificationSender> EmailNotificationSender::createSimple() {
    return std::make_unique<CurlEmailSender>();
}

bool CurlEmailSender::sendEmail(const EmailConfig& config, const std::string& subject, const std::string& body) {
    if (config.toAddress.empty() || config.smtpServer.empty()) {
        std::cerr << "Invalid email configuration" << std::endl;
        return false;
    }

    // Create email content
    std::ostringstream emailContent;
    emailContent << "From: " << config.senderEmail << "\r\n"
                 << "To: " << config.toAddress << "\r\n"
                 << "Subject: " << subject << "\r\n"
                 << "Content-Type: text/plain; charset=UTF-8\r\n"
                 << "\r\n"
                 << body << "\r\n";

    // Write to temporary file
    const char* temp_dir = "/tmp";
    std::string temp_path = std::string(temp_dir) + "/todo_email_XXXXXX";

    char temp_path_array[temp_path.length() + 1];
    std::strcpy(temp_path_array, temp_path.c_str());

    int fd = mkstemp(temp_path_array);
    if (fd < 0) {
        std::cerr << "Failed to create temp file for email" << std::endl;
        return false;
    }

    std::string content = emailContent.str();
    ssize_t written = write(fd, content.c_str(), content.length());
    close(fd);

    if (written < 0 || written != static_cast<ssize_t>(content.length())) {
        std::cerr << "Failed to write email to temp file" << std::endl;
        unlink(temp_path_array);
        return false;
    }

    // Build curl command
    std::ostringstream curlCmd;
    curlCmd << "curl --ssl-reqd "
            << "--url 'smtps://" << config.smtpServer << ":" << config.smtpPort << "' "
            << "--user '" << config.senderEmail << ":" << config.senderPassword << "' "
            << "--mail-from '" << config.senderEmail << "' "
            << "--mail-rcpt '" << config.toAddress << "' "
            << "--upload-file " << temp_path_array;

    std::string cmd = curlCmd.str();

    // Execute curl in background
    int ret = system(cmd.c_str());

    unlink(temp_path_array);

    if (ret == 0) {
        std::cout << "[Email] Sent to " << config.toAddress << std::endl;
        return true;
    } else {
        std::cerr << "[Email] Failed to send email. curl exit code: " << ret << std::endl;
        return false;
    }
}
