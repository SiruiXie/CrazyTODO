#pragma once

#include <cstdint>
#include <nlohmann/json.hpp>
#include <string>

using json = nlohmann::json;

/**
 * Task struct representing a single todo item.
 *
 * Fields:
 *   - id: Unique identifier (string or UUID-like)
 *   - title: Task title (required)
 *   - description: Optional notes/description
 *   - dueTime: Unix timestamp (seconds) when task should start reminders. 0 = no scheduled time.
 *   - repeatIntervalMinutes: Reminder interval in minutes. -1 = use global default.
 *   - completed: Task completion status
 *   - snoozedUntil: Unix timestamp until which reminders are snoozed. 0 = no snooze.
 *   - lastNotifiedAt: Unix timestamp of last notification (prevents duplicate reminders)
 *   - createdAt: Timestamp when task was created
 *   - updatedAt: Timestamp of last update
 */
struct Task {
    std::string id;
    std::string title;
    std::string description;
    int64_t dueTime;            // Unix timestamp; 0 = immediate or no due time
    int repeatIntervalMinutes;  // -1 = use default, otherwise minutes
    bool completed;
    int64_t snoozedUntil;    // 0 = no snooze
    int64_t lastNotifiedAt;  // 0 = never notified
    int64_t createdAt;
    int64_t updatedAt;

    // Constructor with defaults
    Task()
        : id(""),
          title(""),
          description(""),
          dueTime(0),
          repeatIntervalMinutes(-1),
          completed(false),
          snoozedUntil(0),
          lastNotifiedAt(0),
          createdAt(0),
          updatedAt(0) {}
};

/**
 * Generate a unique ID for a new task.
 * Uses timestamp + random number for simplicity (not a full UUID).
 */
std::string make_unique_id();

/**
 * Format a Unix timestamp (seconds) to a human-readable local time string.
 * Example output: "2025-12-31 14:30:45"
 */
std::string format_timestamp(int64_t timestamp);

/**
 * Parse a local time string to Unix timestamp (seconds).
 * Accepts format: "YYYY-MM-DD HH:MM:SS" or "YYYY-MM-DD HH:MM"
 * Returns -1 if parsing fails.
 */
int64_t parse_timestamp(const std::string& datetime_str);

// JSON serialization support
void to_json(json& j, const Task& t);
void from_json(const json& j, Task& t);
