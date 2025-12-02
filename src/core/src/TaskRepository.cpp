#include "core/TaskRepository.h"

#include <sys/stat.h>
#include <sys/types.h>

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

#ifdef __unix__
#    include <cstring>
#endif
#ifdef __APPLE__
#    include <cstring>
#endif

using json = nlohmann::json;

TaskRepository::TaskRepository(const std::string &path) : file_path_(path) {
    if (file_path_.empty()) {
        // Use default path: ~/.local_todo_daemon/tasks.json
        file_path_ = expand_home("~/.local_todo_daemon/tasks.json");
    } else {
        file_path_ = expand_home(path);
    }
}

std::string TaskRepository::expand_home(const std::string &path) const {
    if (path.empty() || path[0] != '~') {
        return path;
    }

    const char *home = std::getenv("HOME");
    if (!home) {
        return path;  // Fallback if HOME not set
    }

    return std::string(home) + path.substr(1);
}

// Helper function to create nested directories
static bool create_directories(const std::string &path) {
    size_t pos = 0;
    while ((pos = path.find('/', pos + 1)) != std::string::npos) {
        std::string dir = path.substr(0, pos);
        if (!dir.empty()) {
            struct stat info;
            if (stat(dir.c_str(), &info) != 0) {
                // Directory doesn't exist, try to create it
                if (mkdir(dir.c_str(), 0755) != 0) {
                    // Failed to create
                    perror("mkdir");
                    return false;
                }
            }
        }
    }
    return true;
}

bool TaskRepository::ensure_directory(const std::string &dir_path) const {
    // Check if directory exists
    struct stat info;
    if (stat(dir_path.c_str(), &info) == 0 && S_ISDIR(info.st_mode)) {
        return true;
    }

    // Try to create all parent directories
    if (!create_directories(dir_path)) {
        return false;
    }

    // Try to create the final directory
    if (mkdir(dir_path.c_str(), 0755) != 0) {
        // Check if it now exists (created by another process)
        if (stat(dir_path.c_str(), &info) == 0 && S_ISDIR(info.st_mode)) {
            return true;
        }
        std::cerr << "Failed to create directory: " << dir_path << std::endl;
        return false;
    }

    return true;
}

bool TaskRepository::load() {
    std::lock_guard<std::mutex> lock(mutex_);

    // Extract directory from file path
    size_t last_slash = file_path_.find_last_of("/");
    std::string dir_path = (last_slash != std::string::npos) ? file_path_.substr(0, last_slash) : ".";

    // Ensure directory exists
    if (!ensure_directory(dir_path)) {
        std::cerr << "Failed to create directory: " << dir_path << std::endl;
        return false;
    }

    // Try to open and read file
    std::ifstream file(file_path_);
    if (!file.is_open()) {
        // File doesn't exist, create with defaults
        std::cout << "Tasks file not found, creating with defaults: " << file_path_ << std::endl;
        config_ = Config();
        tasks_.clear();
        return save();
    }

    try {
        json data;
        file >> data;
        file.close();

        // Parse config
        if (data.contains("config")) {
            config_.defaultReminderIntervalMinutes = data["config"].value("defaultReminderIntervalMinutes", 5);
            config_.checkIntervalSeconds = data["config"].value("checkIntervalSeconds", 60);
        } else {
            config_ = Config();
        }

        // Parse tasks
        tasks_.clear();
        if (data.contains("tasks")) {
            for (const auto &task_json : data["tasks"]) {
                Task t;
                from_json(task_json, t);
                tasks_.push_back(t);
            }
        }

        std::cout << "Loaded " << tasks_.size() << " tasks from " << file_path_ << std::endl;
        return true;
    } catch (const std::exception &e) {
        std::cerr << "Error parsing tasks file: " << e.what() << std::endl;
        file.close();
        return false;
    }
}

bool TaskRepository::save() {
    std::lock_guard<std::mutex> lock(mutex_);

    try {
        json data;

        // Serialize config
        data["config"] = {{"defaultReminderIntervalMinutes", config_.defaultReminderIntervalMinutes},
                          {"checkIntervalSeconds", config_.checkIntervalSeconds}};

        // Serialize tasks
        data["tasks"] = json::array();
        for (const auto &task : tasks_) {
            json task_json;
            to_json(task_json, task);
            data["tasks"].push_back(task_json);
        }

        // Atomic write: write to temp file, then rename
        std::string temp_path = file_path_ + ".tmp";
        std::ofstream temp_file(temp_path);
        if (!temp_file.is_open()) {
            std::cerr << "Failed to open temp file for writing: " << temp_path << std::endl;
            return false;
        }

        temp_file << data.dump(2) << std::endl;  // Pretty print with indent 2
        temp_file.close();

        // Atomic rename
        if (std::rename(temp_path.c_str(), file_path_.c_str()) != 0) {
            std::cerr << "Failed to rename temp file to: " << file_path_ << std::endl;
            return false;
        }

        std::cout << "Saved " << tasks_.size() << " tasks to " << file_path_ << std::endl;
        return true;
    } catch (const std::exception &e) {
        std::cerr << "Error saving tasks file: " << e.what() << std::endl;
        return false;
    }
}

std::vector<Task> &TaskRepository::tasks() {
    return tasks_;
}

const std::vector<Task> &TaskRepository::tasks() const {
    return tasks_;
}

Config TaskRepository::getConfig() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return config_;
}

void TaskRepository::setConfig(const Config &cfg) {
    std::lock_guard<std::mutex> lock(mutex_);
    config_ = cfg;
}
