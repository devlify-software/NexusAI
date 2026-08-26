#pragma once

#include <chrono>
#include <functional>
#include <future>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

namespace nexus::core::scheduler {

using TaskCallback = std::function<void()>;

struct ScheduledTask {
    std::string id;
    std::string name;
    std::chrono::milliseconds interval;
    bool recurring = false;
    TaskCallback callback;
    std::chrono::steady_clock::time_point nextRun;
};

class TaskScheduler final {
public:
    TaskScheduler();
    ~TaskScheduler();

    TaskScheduler(const TaskScheduler&) = delete;
    TaskScheduler& operator=(const TaskScheduler&) = delete;

    void scheduleTask(const std::string& id,
                      const std::string& name,
                      std::chrono::milliseconds interval,
                      bool recurring,
                      TaskCallback callback);

    void cancelTask(const std::string& id);
    [[nodiscard]] bool hasTask(const std::string& id) const;
    [[nodiscard]] std::vector<std::string> activeTaskIds() const;

    void start();
    void stop();

private:
    void runWorker();

    mutable std::mutex mutex_;
    std::unordered_map<std::string, ScheduledTask> tasks_;
    std::thread workerThread_;
    bool running_ = false;
};

} // namespace nexus::core::scheduler
