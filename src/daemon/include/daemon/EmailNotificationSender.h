#pragma once

#include <memory>
#include <string>

/**
 * Email notification sender
 */
class EmailNotificationSender {
  public:
    struct EmailConfig {
        std::string toAddress;
        std::string smtpServer;
        int smtpPort = 587;
        std::string senderEmail;
        std::string senderPassword;
        bool useTLS = true;
    };

    virtual ~EmailNotificationSender() = default;
    virtual bool sendEmail(const EmailConfig& config, const std::string& subject, const std::string& body) = 0;
    static std::unique_ptr<EmailNotificationSender> createSimple();
};

/**
 * Simple implementation using curl for SMTP
 */
class CurlEmailSender : public EmailNotificationSender {
  public:
    bool sendEmail(const EmailConfig& config, const std::string& subject, const std::string& body) override;
};
