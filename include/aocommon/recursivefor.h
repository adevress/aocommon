#ifndef AOCOMMON_RECURSIVE_FOR_H_
#define AOCOMMON_RECURSIVE_FOR_H_

#include "system.h"
#include "threadpool.h"

#include <sched.h>

#include <condition_variable>
#include <functional>
#include <map>
#include <mutex>
#include <thread>
#include <vector>

namespace aocommon {

/**
 * Parallellizes a recursive loop. The iterations are executed in a
 * first in last out progression, meaning that the iterations corresponding with
 * the latest call to @ref RecursiveFor::Run() will have highest priority.
 * Nevertheless, at least one thread (the calling thread) will stay assigned to
 * perform iterations. Iterations are scheduled dynamically.
 *
 * The global thread pool remains occupied as long as the RecursiveFor is alive.
 * Other uses of the thread pool (e.g. with @ref DynamicFor or @ref StaticFor)
 * are therefore not allowed during the lifetime of the @ref RecursiveFor.
 *
 * A reason to use this class over for example only a @ref DynamicFor for the
 * outer loop, is if the outer loop may not have enough iterations to keep all
 * threads busy. An example is to loop over number of directions and number of
 * sources in Dp3: the number of directions may be one, which would cause serial
 * processing. Similarly, the number of sources per direction may be low, and
 * only parallelizing over sources may thus also not be efficient.
 */
class RecursiveFor {
 public:
  RecursiveFor() {
    ThreadPool::GetInstance().StartParallelExecution(
        [&](size_t thread_index) { RunIterations(thread_index); });
  }

  RecursiveFor(const RecursiveFor&) = delete;
  RecursiveFor& operator=(const RecursiveFor&) = delete;

  ~RecursiveFor() {
    std::unique_lock<std::mutex> lock(mutex_);
    stopped_ = true;
    on_progress_.notify_all();
    lock.unlock();
    ThreadPool::GetInstance().FinishParallelExecution();
  }

  /**
   * Iteratively call a function in parallel.
   *
   * The provided function is expected to accept two size_t parameters, the loop
   * index and the thread id, e.g.:
   *   void loopFunction(size_t iteration, size_t threadID);
   * It is called (end-start) times.
   *
   * The function blocks until all iterations have been done.
   */
  template <typename Func>
  void Run(size_t start, size_t end, Func func) {
    std::unique_lock<std::mutex> lock(mutex_);
    size_t thisPriority = priority_;
    ++priority_;
    lock.unlock();

    size_t progress = end - start;

    // Queue tasks for all iterations
    while (start != end) {
      WriteTask(thisPriority, std::bind(func, start, std::placeholders::_1),
                progress);
      ++start;
    }
    FinishSpecificPriority(0, thisPriority, progress);
  }

 private:
  void RunIterations(size_t thread_index) {
    std::pair<std::function<void(size_t)>, size_t*> func;
    while (ReadHighestPriority(func)) {
      func.first(thread_index);

      std::unique_lock<std::mutex> lock(mutex_);
      --(*func.second);  // decrease progress counter (requires lock)
      on_progress_.notify_all();
    }
  }

  void FinishSpecificPriority(size_t thread_index, size_t priority,
                              size_t& progress) {
    std::pair<std::function<void(size_t)>, size_t*> func;
    while (ReadSpecificPriority(priority, func, progress)) {
      func.first(thread_index);

      std::unique_lock<std::mutex> lock(mutex_);
      --progress;
      on_progress_.notify_all();
    }
  }

  bool ReadHighestPriority(
      std::pair<std::function<void(size_t)>, size_t*>& func) {
    std::unique_lock<std::mutex> lock(mutex_);
    while (!stopped_ && tasks_.empty()) on_progress_.wait(lock);
    if (!tasks_.empty()) {
      func = std::move(tasks_.begin()->second);
      tasks_.erase(tasks_.begin());
      on_progress_.notify_all();
      return true;
    } else {
      return false;
    }
  }

  bool ReadSpecificPriority(
      size_t priority, std::pair<std::function<void(size_t)>, size_t*>& func,
      size_t& progress) {
    std::unique_lock<std::mutex> lock(mutex_);
    auto iter = tasks_.find(priority);
    while (!stopped_ && progress > 0 && iter == tasks_.end()) {
      on_progress_.wait(lock);
      iter = tasks_.find(priority);
    }
    if (iter != tasks_.end()) {
      func = std::move(iter->second);
      tasks_.erase(iter);
      on_progress_.notify_all();
      return true;
    } else {
      return false;
    }
  }

  void WriteTask(size_t priority, std::function<void(size_t)>&& func,
                 size_t& progress) {
    std::unique_lock<std::mutex> lock(mutex_);
    tasks_.emplace(priority, std::pair(std::move(func), &progress));
    on_progress_.notify_all();
  }

  bool stopped_ = false;
  size_t priority_ = 0;
  // Priority, (function, progress*)
  using Task = std::pair<std::function<void(size_t)>, size_t*>;
  std::multimap<size_t, Task, std::greater<size_t>> tasks_;
  std::mutex mutex_;
  std::condition_variable on_progress_;
};

}  // namespace aocommon

#endif
