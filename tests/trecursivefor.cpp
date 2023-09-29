#include <iostream>
#include <cmath>

#include <unistd.h>  // for usleep

#include <aocommon/recursivefor.h>

#include <boost/test/unit_test.hpp>

using namespace aocommon;

namespace {
void RunSingleLoop() {
  RecursiveFor loop;
  std::mutex mutex;
  std::vector<size_t> counts(10, 0);
  loop.Run(0, 10, [&](size_t iter, size_t) {
    std::unique_lock<std::mutex> lock(mutex);
    counts[iter]++;
  });
  std::vector<size_t> ref(10, 1);
  BOOST_CHECK_EQUAL_COLLECTIONS(counts.begin(), counts.end(), ref.begin(),
                                ref.end());
}
}  // namespace

BOOST_AUTO_TEST_SUITE(recursive_for)

BOOST_AUTO_TEST_CASE(empty) { BOOST_CHECK_NO_THROW(RecursiveFor()); }

BOOST_AUTO_TEST_CASE(serial_single_loop) {
  ThreadPool::GetInstance().SetNThreads(1);
  RunSingleLoop();
}

BOOST_AUTO_TEST_CASE(parallel_single_loop) {
  ThreadPool::GetInstance().SetNThreads(4);
  RunSingleLoop();
}

BOOST_AUTO_TEST_CASE(recursive) {
  ThreadPool::GetInstance().SetNThreads(4);
  RecursiveFor loop;
  std::mutex mutex;
  std::vector<size_t> counts(800, 0);
  loop.Run(0, 100, [&](size_t iter1, size_t) {
    loop.Run(0, 8, [&](size_t iter2, size_t) {
      std::unique_lock<std::mutex> lock(mutex);
      counts[iter1 + iter2 * 100]++;
    });
  });
  std::vector<size_t> ref(800, 1);
  BOOST_CHECK_EQUAL_COLLECTIONS(counts.begin(), counts.end(), ref.begin(),
                                ref.end());
}

BOOST_AUTO_TEST_CASE(slow_task) {
  constexpr size_t kNThread = 4;
  ThreadPool::GetInstance().SetNThreads(kNThread);
  std::mutex mutex;
  RecursiveFor loop;
  std::vector<size_t> counts(5 * kNThread, 0);
  loop.Run(0, 5 * kNThread, [&](size_t iter, size_t) {
    usleep(1000);
    std::unique_lock<std::mutex> lock(mutex);
    counts[iter]++;
  });
  std::vector<size_t> ref(5 * kNThread, 1);
  BOOST_CHECK_EQUAL_COLLECTIONS(counts.begin(), counts.end(), ref.begin(),
                                ref.end());
}

BOOST_AUTO_TEST_CASE(reuse) {
  ThreadPool::GetInstance().SetNThreads(4);
  RecursiveFor pool;
  for (size_t i = 0; i != 100; ++i) {
    volatile double x = 0.1;
    pool.Run(0, 100, [&](size_t iter, size_t) { (void)std::sin(x); });
  }
}

BOOST_AUTO_TEST_SUITE_END()
