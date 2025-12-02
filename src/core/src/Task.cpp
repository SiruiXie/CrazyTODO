#include "core/Task.h"

#include <chrono>
#include <ctime>
#include <random>

std::string make_unique_id() {
    // Simple unique ID: current timestamp + random number
    auto now = std::chrono::system_clock::now().time_since_epoch().count();
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(10000, 99999);
    return std::to_string(now / 1000000000) + "_" + std::to_string(dis(gen));
}

std::string format_timestamp(int64_t timestamp) {
    if (timestamp <= 0) {
        return "";
    }

    time_t t = static_cast<time_t>(timestamp);
    struct tm *tm_info = localtime(&t);

    char buffer[32];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", tm_info);
    return std::string(buffer);
}

int64_t parse_timestamp(const std::string &datetime_str) {
    if (datetime_str.empty()) {
        return 0;
    }

    struct tm tm_info = {};
    // Try parsing with seconds: "YYYY-MM-DD HH:MM:SS"
    if (sscanf(datetime_str.c_str(), "%d-%d-%d %d:%d:%d", &tm_info.tm_year, &tm_info.tm_mon, &tm_info.tm_mday,
               &tm_info.tm_hour, &tm_info.tm_min, &tm_info.tm_sec)
        == 6) {
        tm_info.tm_year -= 1900;  // years since 1900
        tm_info.tm_mon -= 1;      // months are 0-11
        tm_info.tm_isdst = -1;    // let mktime determine DST
        time_t t = mktime(&tm_info);
        return static_cast<int64_t>(t);
    }

    // Try parsing without seconds: "YYYY-MM-DD HH:MM"
    if (sscanf(datetime_str.c_str(), "%d-%d-%d %d:%d", &tm_info.tm_year, &tm_info.tm_mon, &tm_info.tm_mday,
               &tm_info.tm_hour, &tm_info.tm_min)
        == 5) {
        tm_info.tm_year -= 1900;
        tm_info.tm_mon -= 1;
        tm_info.tm_sec = 0;
        tm_info.tm_isdst = -1;
        time_t t = mktime(&tm_info);
        return static_cast<int64_t>(t);
    }

    return -1;  // Parse error
}

void to_json(json &j, const Task &t) {
    j = {{"id", t.id},
         {"title", t.title},
         {"description", t.description},
         {"dueTime", t.dueTime},
         {"repeatIntervalMinutes", t.repeatIntervalMinutes},
         {"completed", t.completed},
         {"snoozedUntil", t.snoozedUntil},
         {"lastNotifiedAt", t.lastNotifiedAt},
         {"createdAt", t.createdAt},
         {"updatedAt", t.updatedAt}};
}

void from_json(const json &j, Task &t) {
    t.id = j.value("id", "");
    t.title = j.value("title", "");
    t.description = j.value("description", "");
    t.dueTime = j.value("dueTime", 0LL);
    t.repeatIntervalMinutes = j.value("repeatIntervalMinutes", -1);
    t.completed = j.value("completed", false);
    t.snoozedUntil = j.value("snoozedUntil", 0LL);
    t.lastNotifiedAt = j.value("lastNotifiedAt", 0LL);
    t.createdAt = j.value("createdAt", 0LL);
    t.updatedAt = j.value("updatedAt", 0LL);
}
