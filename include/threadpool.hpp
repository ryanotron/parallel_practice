#pragma once

#include <atomic>
#include <condition_variable>
#include <functional>
#include <iostream>
#include <memory>
#include <mutex>
#include <queue>
#include <thread>

class ThreadPool
{
 public:
  ThreadPool() = default;
  ~ThreadPool();

  /*!
    Initialise or reïnitialise
    
    \param [in] thread_count how many threads in the pool
  */
  void init(size_t thread_count);

  /*!
    Submit a new task

    \param [in] task what to do, e.g. lambda
  */
  void submit(std::function<void()>&& task);

  /*!
    Wait until pool has finished all its tasks.
    When this is called, no more task submission will be accepted until it returns
  */
  void wait();

 private:
  // synchro
  std::mutex task_mtx_;
  std::condition_variable task_condivar_;
  std::mutex busy_mtx_;
  std::condition_variable busy_condivar_;

  // bookkeeping
  std::atomic<int> busy_count_;
  std::atomic<bool> flushing_;
  std::atomic<bool> stopping_;
  
  // task queue, workers, and work function
  std::queue< std::function<void()> > tasks_;
  std::vector<std::thread> workers_;
  void work();
};