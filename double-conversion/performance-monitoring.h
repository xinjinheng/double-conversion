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

#ifndef DOUBLE_CONVERSION_PERFORMANCE_MONITORING_H_
#define DOUBLE_CONVERSION_PERFORMANCE_MONITORING_H_

#include "error-handling.h"
#include "utils.h"

namespace double_conversion {

// Performance monitoring configuration
struct PerformanceConfig {
  // Maximum allowed execution time for a single conversion (in milliseconds)
  int max_execution_time_ms;
  // Maximum allowed memory for temporary buffers (in bytes)
  size_t max_memory_usage;
  // Maximum allowed concurrent conversion requests
  int max_concurrent_requests;
};

// Initialize performance monitoring with the given configuration
void InitializePerformanceMonitoring(const PerformanceConfig& config);

// Get the current performance configuration
const PerformanceConfig& GetPerformanceConfig();

// Performance monitoring context
class PerformanceContext {
 public:
  PerformanceContext(const char* function_name);
  ~PerformanceContext();

  // Check if execution time has exceeded the limit
  bool HasTimedOut() const;
  // Check if memory usage has exceeded the limit
  bool HasMemoryLimitExceeded(size_t requested_memory) const;
  // Report an error
  void ReportError(ErrorCode code, void* context = DOUBLE_CONVERSION_NULLPTR);

 private:
  const char* function_name_;
  int64_t start_time_;
  bool error_reported_;
};

// Memory allocation tracking
void* TrackedAlloc(size_t size, const char* function, const char* file, int line);
void TrackedFree(void* ptr, const char* function, const char* file, int line);

// Concurrent request tracking
class ScopedConcurrentRequest {
 public:
  ScopedConcurrentRequest();
  ~ScopedConcurrentRequest();

  // Check if the request was accepted (i.e., didn't exceed the limit)
  bool IsAccepted() const;

 private:
  bool accepted_;
};

// Performance statistics
struct PerformanceStats {
  int64_t total_conversions;
  int64_t successful_conversions;
  int64_t timed_out_conversions;
  int64_t memory_limit_exceeded_conversions;
  int64_t concurrent_limit_exceeded_conversions;
  int64_t total_execution_time_ms;
  size_t peak_memory_usage;
};

// Get the current performance statistics
PerformanceStats GetPerformanceStats();

// Reset performance statistics
void ResetPerformanceStats();

}  // namespace double_conversion

// Macros for performance monitoring
#ifdef DOUBLE_CONVERSION_SAFE_MODE
#define DC_PERFORMANCE_CONTEXT() \
  double_conversion::PerformanceContext dc_perf_context(__FUNCTION__)

#define DC_CHECK_TIMEOUT() \
  do { \
    if (dc_perf_context.HasTimedOut()) { \
      dc_perf_context.ReportError(double_conversion::kExecutionTimeout); \
      return /* default value */; \
    } \
  } while (false)

#define DC_CHECK_MEMORY_LIMIT(size) \
  do { \
    if (dc_perf_context.HasMemoryLimitExceeded(size)) { \
      dc_perf_context.ReportError(double_conversion::kMemoryLimitExceeded); \
      return /* default value */; \
    } \
  } while (false)

#define DC_SCOPED_CONCURRENT_REQUEST() \
  do { \
    double_conversion::ScopedConcurrentRequest dc_concurrent_request; \
    if (!dc_concurrent_request.IsAccepted()) { \
      double_conversion::ReportError(double_conversion::kConcurrentRequestLimitExceeded, __FUNCTION__, __FILE__, __LINE__, DOUBLE_CONVERSION_NULLPTR); \
      return /* default value */; \
    } \
  } while (false)

#define DC_ALLOC(size) \
  double_conversion::TrackedAlloc(size, __FUNCTION__, __FILE__, __LINE__)

#define DC_FREE(ptr) \
  double_conversion::TrackedFree(ptr, __FUNCTION__, __FILE__, __LINE__)
#else
#define DC_PERFORMANCE_CONTEXT()
#define DC_CHECK_TIMEOUT()
#define DC_CHECK_MEMORY_LIMIT(size)
#define DC_SCOPED_CONCURRENT_REQUEST()
#define DC_ALLOC(size) malloc(size)
#define DC_FREE(ptr) free(ptr)
#endif

#endif  // DOUBLE_CONVERSION_PERFORMANCE_MONITORING_H_