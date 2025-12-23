#include <chrono>
#include <iostream>

#include "threadpool.hpp"
#include "latch.hpp"

using std::cout;
using std::endl;

int main(int argc, char** argv)
{
  auto t_sleep_ms = 100;
  ThreadPool pool;
  pool.init(8);

  // ================================================================ //
  cout << "thread pool, 8 pool, 5 tasks, 0.1 [s] each" << endl;
  
  auto t_start = std::chrono::steady_clock::now();
  for (int i = 0; i < 5; i++)
  {
    std::this_thread::sleep_for(std::chrono::milliseconds(t_sleep_ms));
  }
  auto t_end = std::chrono::steady_clock::now();
  auto dt = std::chrono::duration_cast<std::chrono::milliseconds>(t_end - t_start).count();
  cout << "  series: " << dt << " [ms]" << endl;

  t_start = std::chrono::steady_clock::now();
  for (int i = 0; i < 5; i++) 
  {
    pool.submit([t_sleep_ms](){
      std::this_thread::sleep_for(std::chrono::milliseconds(t_sleep_ms));
    });
  }
  pool.wait();
  t_end = std::chrono::steady_clock::now();
  dt = std::chrono::duration_cast<std::chrono::milliseconds>(t_end - t_start).count();
  cout << "  pooled: " << dt << " [ms]" << endl;
  
  // ================================================================ //
  cout << "one 8-pool, two batches 4x200 and 4x400" << endl;
  auto t0_ms = 200;
  auto t1_ms = 400;

  t_start = std::chrono::steady_clock::now();
  for (int i = 0; i < 4; i++)
  {
    pool.submit([t0_ms](){
      std::this_thread::sleep_for(std::chrono::milliseconds(t0_ms));
    });
  }

  for (int i = 0; i < 4; i++)
  {
    pool.submit([t1_ms](){
      std::this_thread::sleep_for(std::chrono::milliseconds(t1_ms));
    });
  }
  pool.wait();
  t_end = std::chrono::steady_clock::now();
  dt = std::chrono::duration_cast<std::chrono::milliseconds>(t_end - t_start).count();
  cout << "  no latch: " << dt << " [ms]" << endl;

  t_start = std::chrono::steady_clock::now();
  Latch l0, l1;
  l0.setCount(4);
  l1.setCount(4);

  for (int i = 0; i < 4; i++)
  {
    pool.submit([t0_ms, &l0](){
      std::this_thread::sleep_for(std::chrono::milliseconds(t0_ms));
      l0.decrement();
    });
  }

  for (int i = 0; i < 4; i++)
  {
    pool.submit([t1_ms, &l1](){
      std::this_thread::sleep_for(std::chrono::milliseconds(t1_ms));
      l1.decrement();
    });
  }

  l0.wait();
  t_end = std::chrono::steady_clock::now();
  dt = std::chrono::duration_cast<std::chrono::milliseconds>(t_end - t_start).count();
  cout << "  batch 1: " << dt << " [ms]" << endl;

  l1.wait();
  t_end = std::chrono::steady_clock::now();
  dt = std::chrono::duration_cast<std::chrono::milliseconds>(t_end - t_start).count();
  cout << "  batch 2: " << dt << " [ms]" << endl;

  // ================================================================ //
  cout << "oversubscribing, 8-pool, 8x200 and 8x400" << endl;
  t_start = std::chrono::steady_clock::now();
  l0.setCount(8);
  l1.setCount(8);

  for (int i = 0; i < 8; i++)
  {
    pool.submit([t0_ms, &l0](){
      std::this_thread::sleep_for(std::chrono::milliseconds(t0_ms));
      l0.decrement();
    });
  }

  for (int i = 0; i < 8; i++)
  {
    pool.submit([t1_ms, &l1](){
      std::this_thread::sleep_for(std::chrono::milliseconds(t1_ms));
      l1.decrement();
    });
  }

  l0.wait();
  t_end = std::chrono::steady_clock::now();
  dt = std::chrono::duration_cast<std::chrono::milliseconds>(t_end - t_start).count();
  cout << "  batch 1: " << dt << " [ms]" << endl;

  l1.wait();
  t_end = std::chrono::steady_clock::now();
  dt = std::chrono::duration_cast<std::chrono::milliseconds>(t_end - t_start).count();
  cout << "  batch 2: " << dt << " [ms]" << endl;

  return 0;
}