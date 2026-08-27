#include "nexus/core/scheduler/TaskScheduler.hpp"

namespace nexus::core::scheduler {

TaskScheduler::TaskScheduler() {
    start();
}

TaskScheduler::~TaskScheduler() {
    stop();
}

void TaskScheduler::scheduleTask(const std::string& id,
                                 const std::string& name,
                                 std::chrono::milliseconds interval,
                                 bool recurring,
                                 TaskCallback callback) {
    std::lock_guard<std::mutex> lock(mutex_);
    ScheduledTask task;
    task.id = id;
    task.name = name;
    task.interval = interval;
    task.recurring = recurring;
    task.callback = std::move(callback);
    task.nextRun = std::chrono::steady_clock::now() + interval;

    tasks_[id] = std::move(task);
}

void TaskScheduler::scheduleAt(const std::string& id,
                               const std::string& name,
                               std::chrono::system_clock::time_point when,
                               TaskCallback callback) {
    const auto now = std::chrono::system_clock::now();
    const auto delay = when > now
        ? std::chrono::duration_cast<std::chrono::milliseconds>(when - now)
        : std::chrono::milliseconds(0);
    scheduleTask(id, name, delay, /*recurring=*/false, std::move(callback));
}

void TaskScheduler::cancelTask(const std::string& id) {
    std::lock_guard<std::mutex> lock(mutex_);
    tasks_.erase(id);
}

bool TaskScheduler::hasTask(const std::string& id) const {
    std::lock_guard<std::mutex> lock(mutex_);
    return tasks_.find(id) != tasks_.end();
}

std::vector<std::string> TaskScheduler::activeTaskIds() const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<std::string> ids;
    ids.reserve(tasks_.size());
    for (const auto& [id, _] : tasks_) {
        ids.push_back(id);
    }
    return ids;
}

void TaskScheduler::start() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (running_) return;
    running_ = true;
    workerThread_ = std::thread(&TaskScheduler::runWorker, this);
}

void TaskScheduler::stop() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!running_) return;
        running_ = false;
    }
    if (workerThread_.joinable()) {
        workerThread_.join();
    }
}

void TaskScheduler::runWorker() {
    while (true) {
        std::vector<TaskCallback> callbacksToRun;

        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (!running_) break;

            auto now = std::chrono::steady_clock::now();
            for (auto it = tasks_.begin(); it != tasks_.end();) {
                if (now >= it->second.nextRun) {
                    if (it->second.callback) {
                        callbacksToRun.push_back(it->second.callback);
                    }
                    if (it->second.recurring) {
                        it->second.nextRun = now + it->second.interval;
                        ++it;
                    } else {
                        it = tasks_.erase(it);
                    }
                } else {
                    ++it;
                }
            }
        }

        for (const auto& cb : callbacksToRun) {
            cb();
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
}

} // namespace nexus::core::scheduler
