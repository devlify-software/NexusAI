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

    /// Schedules a one-shot callback to run at an absolute wall-clock time
    /// (e.g. a reminder due at a specific date/time), rather than an
    /// interval from now. If `when` has already passed, the callback runs
    /// on the next worker tick instead of being dropped. Internally this
    /// just computes the equivalent delay and defers to scheduleTask() —
    /// ScheduledTask itself still tracks time via steady_clock, which
    /// isn't affected by wall-clock/system-time changes once scheduled.
    void scheduleAt(const std::string& id,
                    const std::string& name,
                    std::chrono::system_clock::time_point when,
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
