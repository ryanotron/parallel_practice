#include "latch.hpp"

Latch::Latch()
{
  count_.store(0);
}

void Latch::setCount(int n)
{
  // setting negative makes no sense
  auto nn = std::max(0, n);
  count_.store(nn);
}

void Latch::decrement()
{
  // already zero, not going negative
  if (count_.load() == 0)
    return;

  // safely decrement
  auto old_count = count_.load();
  while (old_count > 0)
  {
    if (count_.compare_exchange_weak(old_count, old_count-1))
      break;
  }

  // notify on zero
  if (old_count == 1)
    count_condivar_.notify_all();
}

void Latch::wait()
{
  // count_ already zero, return immediately
  if (count_.load() == 0)
    return;

  // wait until zero
  std::unique_lock lock (count_mtx_);
  count_condivar_.wait(lock, [this]() 
  {
    return count_.load() == 0;
  });
}