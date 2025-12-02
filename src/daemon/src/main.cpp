#include <atomic>
#include <chrono>
#include <csignal>
#include <iostream>
#include <thread>

#include "core/TaskRepository.h"
#include "daemon/NotificationSender.h"
#include "daemon/ReminderService.h"

// Global flag for graceful shutdown
static std::atomic<bool> g_should_exit(false);

void signal_handler(int signal) {
    if (signal == SIGINT || signal == SIGTERM) {
        std::cout << "\n[DAEMON] Received shutdown signal, exiting gracefully..." << std::endl;
        g_should_exit = true;
    }
}

int main(int argc, char* argv[]) {
    std::cout << "[DAEMON] Todo Daemon started" << std::endl;

    // Parse command-line arguments
    std::string config_path = "";  // Uses default if empty
    if (argc > 1) {
        std::string arg1(argv[1]);
        if (arg1 == "--config" && argc > 2) {
            config_path = argv[2];
        }
    }

    // Set up signal handlers for graceful shutdown
    std::signal(SIGINT, signal_handler);
    std::signal(SIGTERM, signal_handler);

    // Initialize components
    TaskRepository repo(config_path);
    if (!repo.load()) {
        std::cerr << "[DAEMON] Failed to load initial task repository" << std::endl;
        return 1;
    }

    auto notification_sender = NotificationSender::createForPlatform();
    ReminderService reminder_service(repo, std::move(notification_sender));

    Config config = repo.getConfig();
    std::cout << "[DAEMON] Configuration loaded:" << std::endl;
    std::cout << "  - Default reminder interval: " << config.defaultReminderIntervalMinutes << " minutes" << std::endl;
    std::cout << "  - Check interval: " << config.checkIntervalSeconds << " seconds" << std::endl;

    // Main daemon loop
    int check_count = 0;
    while (!g_should_exit) {
        try {
            // Reload config and tasks from file (in case GUI modified them)
            if (!repo.load()) {
                std::cerr << "[DAEMON] Failed to reload tasks, continuing..." << std::endl;
            } else {
                check_count++;
                if (check_count % 10 == 0) {
                    std::cout << "[DAEMON] Reloaded tasks from file (check #" << check_count << ")" << std::endl;
                }
            }

            // Check tasks and send notifications
            reminder_service.checkAndNotify();

            // Sleep until next check
            int sleep_seconds = repo.getConfig().checkIntervalSeconds;
            std::cout << "[DAEMON] Next check in " << sleep_seconds << " seconds..." << std::endl;

            // Sleep in small increments so we can respond quickly to signals
            for (int i = 0; i < sleep_seconds && !g_should_exit; ++i) {
                std::this_thread::sleep_for(std::chrono::seconds(1));
            }
        } catch (const std::exception& e) {
            std::cerr << "[DAEMON] Exception in main loop: " << e.what() << std::endl;
            // Continue running despite exception
            std::this_thread::sleep_for(std::chrono::seconds(5));
        }
    }

    std::cout << "[DAEMON] Shutdown complete" << std::endl;
    return 0;
}
