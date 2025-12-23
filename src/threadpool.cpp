#include "threadpool.hpp"

ThreadPool::~ThreadPool()
{
  // declare stopping
  stopping_.store(true);

  // notify workers
  task_condivar_.notify_all();

  // wait for current work to finish
  wait();

  // join work threads
  for (auto &worker : workers_)
  {
    if (worker.joinable())
      worker.join();
  }
}


void ThreadPool::init(size_t thread_count)
{
  // check for reïnit
  // join all threads, then clear the vector
  if (workers_.size() > 0)
  {
    stopping_.store(true);
    task_condivar_.notify_all();
    wait();

    for (auto &worker : workers_)
    {
      if (worker.joinable())
        worker.join();
    }

    workers_.clear();
  }

  // reset bookkeeping
  busy_count_.store(0);
  flushing_.store(false);
  stopping_.store(false);

  // create enough workers
  for (size_t i = 0; i < thread_count; i++) 
  {
    workers_.emplace_back(std::thread(&ThreadPool::work, this));
  }
}


void ThreadPool::submit(std::function<void()>&& task)
{
  // deny submission if flushing or stopping
  if (flushing_.load() || stopping_.load())
    return;

  // queue up task
  {
    std::unique_lock lock (task_mtx_);
    tasks_.push(std::move(task));
  }

  // notify an idle worker
  task_condivar_.notify_one();
}


void ThreadPool::wait()
{
  // to finish waiting, we must:
  // - have empty queue
  // - finish all ongoing tasks

  // also, if we're waiting, no more tasks are accepted
  flushing_.store(true);

  // check for empty queue
  {
    std::unique_lock lock (task_mtx_);
    task_condivar_.wait(lock, [this]()
    {
      return this->tasks_.empty();
    });
  }

  // check for not busy
  {
    std::unique_lock<std::mutex> lock (busy_mtx_);
    busy_condivar_.wait(lock, [this]()
    {
      return this->busy_count_.load() == 0;
    });
  }

  // begin accepting tasks again
  flushing_.store(false);
}


void ThreadPool::work()
{
  while (true)
  {
    // wait for task
    std::function<void()> task;
    {
      std::unique_lock lock (task_mtx_);
      task_condivar_.wait(lock, [this, &task]() 
      {
        return stopping_.load() || !tasks_.empty();
      });

      // wake up on stop, break
      if (stopping_.load())
        break;

      // collect task, pop queue
      task = tasks_.front();
      tasks_.pop();

      // notify if queue is empty
      if (tasks_.empty())
        task_condivar_.notify_all();

      // declare busy
      busy_count_.fetch_add(1);
    }

    // execute task
    task();

    // remove busy
    auto n_busy = busy_count_.fetch_sub(1) - 1;

    // notify wait
    if (n_busy == 0)
      busy_condivar_.notify_all();
  }
}