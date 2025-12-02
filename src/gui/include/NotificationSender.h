#ifndef NOTIFICATIONSENDER_H
#define NOTIFICATIONSENDER_H

#include <memory>
#include <string>

class NotificationSender {
  public:
    virtual ~NotificationSender() = default;
    virtual void send(const std::string &title, const std::string &body) = 0;
    static std::unique_ptr<NotificationSender> createForPlatform();
};

#endif  // NOTIFICATIONSENDER_H
