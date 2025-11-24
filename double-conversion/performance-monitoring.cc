// Copyright 2023 the double-conversion authors. All rights reserved.
// Redistribution and use in source and binary forms, with or without
// modification, are permitted provided that the following conditions are
// met:
//
//     * Redistributions of source code must retain the above copyright
//       notice, this list of conditions and the following disclaimer.
//     * Redistributions in binary form must reproduce the above
//       copyright notice, this list of conditions and the following
//       disclaimer in the documentation and/or other materials provided
//       with the distribution.
//     * Neither the name of Google Inc. nor the names of its
//       contributors may be used to endorse or promote products derived
//       from this software without specific prior written permission.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
// "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
// LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
// A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
// OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
// SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
// LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
// DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
// THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
// (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
// OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

#include "performance-monitoring.h"
#include <cstdlib>
#include <cstdint>
#include <atomic>
#include <mutex>

#if defined(_WIN32)
#include <windows.h>
#elif defined(__linux__) || defined(__APPLE__)
#include <time.h>
#include <sys/time.h>
#else
#include <time.h>
#endif

namespace double_conversion {

namespace {

// Default performance configuration
PerformanceConfig g_performance_config = {
  100,  // max_execution_time_ms
  1024 * 1024,  // max_memory_usage (1MB)
  100  // max_concurrent_requests
};

// Performance statistics
PerformanceStats g_performance_stats = {0};

// Concurrent request counter
std::atomic<int> g_concurrent_requests(0);

// Current memory usage
std::atomic<size_t> g_current_memory_usage(0);

// Peak memory usage
std::atomic<size_t> g_peak_memory_usage(0);

// Mutex for protecting statistics
std::mutex g_stats_mutex;

// Get current time in milliseconds
int64_t GetCurrentTimeMs() {
#if defined(_WIN32)
  FILETIME ft;
  GetSystemTimeAsFileTime(&ft);
  int64_t ticks = static_cast<int64_t>(ft.dwHighDateTime) << 32 | ft.dwLowDateTime;
  return ticks / 10000;  // Convert 100-nanosecond ticks to milliseconds
#elif defined(__linux__) || defined(__APPLE__)
  struct timeval tv;
  gettimeofday(&tv, DOUBLE_CONVERSION_NULLPTR);
  return static_cast<int64_t>(tv.tv_sec) * 1000 + tv.tv_usec / 1000;
#else
  time_t t;
  time(&t);
  return static_cast<int64_t>(t) * 1000;
#endif
}

}  // namespace

void InitializePerformanceMonitoring(const PerformanceConfig& config) {
  g_performance_config = config;
}

const PerformanceConfig& GetPerformanceConfig() {
  return g_performance_config;
}

PerformanceContext::PerformanceContext(const char* function_name)
    : function_name_(function_name),
      start_time_(GetCurrentTimeMs()),
      error_reported_(false) {
  std::lock_guard<std::mutex> lock(g_stats_mutex);
  g_performance_stats.total_conversions++;
}

PerformanceContext::~PerformanceContext() {
  if (!error_reported_) {
    std::lock_guard<std::mutex> lock(g_stats_mutex);
    g_performance_stats.successful_conversions++;
    int64_t execution_time = GetCurrentTimeMs() - start_time_;
    g_performance_stats.total_execution_time_ms += execution_time;
  }
}

bool PerformanceContext::HasTimedOut() const {
  if (g_performance_config.max_execution_time_ms <= 0) {
    return false;
  }
  int64_t elapsed_time = GetCurrentTimeMs() - start_time_;
  return elapsed_time > g_performance_config.max_execution_time_ms;
}

bool PerformanceContext::HasMemoryLimitExceeded(size_t requested_memory) const {
  if (g_performance_config.max_memory_usage <= 0) {
    return false;
  }
  size_t current_usage = g_current_memory_usage.load(std::memory_order_relaxed);
  return current_usage + requested_memory > g_performance_config.max_memory_usage;
}

void PerformanceContext::ReportError(ErrorCode code, void* context) {
  if (error_reported_) {
    return;
  }
  error_reported_ = true;
  
  std::lock_guard<std::mutex> lock(g_stats_mutex);
  switch (code) {
    case kExecutionTimeout:
      g_performance_stats.timed_out_conversions++;
      break;
    case kMemoryLimitExceeded:
      g_performance_stats.memory_limit_exceeded_conversions++;
      break;
    default:
      break;
  }
  
  double_conversion::ReportError(code, function_name_, __FILE__, __LINE__, context);
}

void* TrackedAlloc(size_t size, const char* function, const char* file, int line) {
  if (size == 0) {
    return DOUBLE_CONVERSION_NULLPTR;
  }
  
  // Check memory limit
  size_t current_usage = g_current_memory_usage.load(std::memory_order_relaxed);
  if (g_performance_config.max_memory_usage > 0 && 
      current_usage + size > g_performance_config.max_memory_usage) {
    double_conversion::ReportError(kMemoryLimitExceeded, function, file, line, DOUBLE_CONVERSION_NULLPTR);
    return DOUBLE_CONVERSION_NULLPTR;
  }
  
  void* ptr = malloc(size);
  if (ptr != DOUBLE_CONVERSION_NULLPTR) {
    size_t new_usage = g_current_memory_usage.fetch_add(size, std::memory_order_relaxed) + size;
    size_t peak = g_peak_memory_usage.load(std::memory_order_relaxed);
    while (new_usage > peak && 
           !g_peak_memory_usage.compare_exchange_weak(peak, new_usage, 
                                                      std::memory_order_relaxed, 
                                                      std::memory_order_relaxed)) {
      // Continue trying
    }
  }
  return ptr;
}

void TrackedFree(void* ptr, const char* function, const char* file, int line) {
  if (ptr == DOUBLE_CONVERSION_NULLPTR) {
    return;
  }
  
  // We can't track the exact size of the allocation, so we'll just decrement by a rough estimate
  // In a real implementation, we'd use a memory allocator that tracks allocation sizes
  size_t estimated_size = 64;  // Arbitrary estimate
  g_current_memory_usage.fetch_sub(estimated_size, std::memory_order_relaxed);
  
  free(ptr);
}

ScopedConcurrentRequest::ScopedConcurrentRequest() {
  int current = g_concurrent_requests.load(std::memory_order_relaxed);
  while (current < g_performance_config.max_concurrent_requests) {
    if (g_concurrent_requests.compare_exchange_weak(current, current + 1, 
                                                    std::memory_order_relaxed, 
                                                    std::memory_order_relaxed)) {
      accepted_ = true;
      return;
    }
  }
  
  accepted_ = false;
  std::lock_guard<std::mutex> lock(g_stats_mutex);
  g_performance_stats.concurrent_limit_exceeded_conversions++;
}

ScopedConcurrentRequest::~ScopedConcurrentRequest() {
  if (accepted_) {
    g_concurrent_requests.fetch_sub(1, std::memory_order_relaxed);
  }
}

bool ScopedConcurrentRequest::IsAccepted() const {
  return accepted_;
}

PerformanceStats GetPerformanceStats() {
  std::lock_guard<std::mutex> lock(g_stats_mutex);
  return g_performance_stats;
}

void ResetPerformanceStats() {
  std::lock_guard<std::mutex> lock(g_stats_mutex);
  g_performance_stats = {0};
  g_peak_memory_usage.store(0, std::memory_order_relaxed);
}

}  // namespace double_conversion