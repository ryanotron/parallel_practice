#pragma once

#include <atomic>
#include <condition_variable>
#include <future>
#include <mutex>

class Latch
{
 public:
  Latch();
  ~Latch() = default;

  /*!
    set countdown start
    \param [in] n count down from n
  */
  void setCount(int n);

  /*!
    decrement count
  */
  void decrement();

  /*!
    wait until count is zero
  */
  void wait();
  
 private:
  std::mutex count_mtx_;
  std::condition_variable count_condivar_;
  std::atomic<int> count_;
};