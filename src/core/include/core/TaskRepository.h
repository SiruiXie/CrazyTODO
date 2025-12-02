#pragma once

#include <mutex>
#include <string>
#include <vector>

#include "core/Task.h"

/**
 * Configuration struct for global reminder settings.
 */
struct Config {
    int defaultReminderIntervalMinutes = 5;
    int checkIntervalSeconds = 10;  // Reduced for faster testing
};

/**
 * TaskRepository handles persistent storage and retrieval of tasks and
 * configuration.
 *
 * - Loads/saves from/to JSON file: ~/.local_todo_daemon/tasks.json
 * - Thread-safe reads/writes via mutex
 * - Atomic write (uses temporary file + rename)
 */
class TaskRepository {
  public:
    /**
     * Constructor.
     * @param path Path to tasks.json file. If empty, uses default
     * ~/.local_todo_daemon/tasks.json
     */
    explicit TaskRepository(const std::string &path = "");

    /**
     * Load tasks and config from file.
     * If file doesn't exist, creates directory structure and initializes with
     * defaults.
     * @return true on success, false on error
     */
    bool load();

    /**
     * Save tasks and config to file (atomically via temp + rename).
     * @return true on success, false on error
     */
    bool save();

    /**
     * Get reference to task list (non-const version for modifications).
     * WARNING: Caller must ensure thread safety. Typically called before
     * modification followed immediately by save(). Avoid holding the reference
     * across async operations.
     */
    std::vector<Task> &tasks();

    /**
     * Get const reference to task list.
     */
    const std::vector<Task> &tasks() const;

    /**
     * Get configuration.
     */
    Config getConfig() const;

    /**
     * Set configuration.
     */
    void setConfig(const Config &cfg);

  private:
    std::string file_path_;
    std::vector<Task> tasks_;
    Config config_;
    mutable std::mutex mutex_;

    /**
     * Expand ~ to home directory.
     */
    std::string expand_home(const std::string &path) const;

    /**
     * Ensure directory exists (creates if needed).
     */
    bool ensure_directory(const std::string &dir_path) const;
};
