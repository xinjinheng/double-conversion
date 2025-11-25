// Copyright 2024 the double-conversion project authors. All rights reserved.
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

#ifndef DOUBLE_CONVERSION_SAFE_MODE_H_
#define DOUBLE_CONVERSION_SAFE_MODE_H_

#include "utils.h"

// Enable safe mode with runtime checks
#ifndef DOUBLE_CONVERSION_SAFE_MODE
#define DOUBLE_CONVERSION_SAFE_MODE 0
#endif

// Error codes for safe mode
namespace double_conversion {

enum ErrorCode {
  kNoError = 0,
  kNullPointer,
  kBufferOverflow,
  kNumericOverflow,
  kInvalidParameter,
  kExecutionTimeout,
  kMemoryLimitExceeded,
  kConcurrencyLimitExceeded,
  kUnknownError
};

// Error information structure
struct ErrorInfo {
  ErrorCode code;
  const char* module;
  const char* function;
  const char* message;
  int line;
};

// Thread-local error storage (if supported)
#if DOUBLE_CONVERSION_SAFE_MODE
#if defined(_MSC_VER)
__declspec(thread) extern ErrorInfo g_last_error;
#else
__thread extern ErrorInfo g_last_error;
#endif
#endif

// Safe mode macros
#if DOUBLE_CONVERSION_SAFE_MODE

// Check for null pointer
#define DC_CHECK_NULL(ptr, module, function, line) \
  do { \
    if ((ptr) == DOUBLE_CONVERSION_NULLPTR) { \
      SetLastError(kNullPointer, module, function, "Null pointer detected", line); \
      DOUBLE_CONVERSION_ASSERT(false && "Null pointer detected"); \
    } \
  } while (false)

// Check for buffer overflow
#define DC_CHECK_BUFFER_OVERFLOW(buffer_length, required_length, module, function, line) \
  do { \
    if ((buffer_length) < (required_length)) { \
      SetLastError(kBufferOverflow, module, function, "Buffer overflow detected", line); \
      DOUBLE_CONVERSION_ASSERT(false && "Buffer overflow detected"); \
    } \
  } while (false)

// Check for numeric overflow
#define DC_CHECK_NUMERIC_OVERFLOW(condition, module, function, line) \
  do { \
    if ((condition)) { \
      SetLastError(kNumericOverflow, module, function, "Numeric overflow detected", line); \
      DOUBLE_CONVERSION_ASSERT(false && "Numeric overflow detected"); \
    } \
  } while (false)

// Check for valid parameter
#define DC_CHECK_PARAMETER(condition, module, function, line) \
  do { \
    if (!(condition)) { \
      SetLastError(kInvalidParameter, module, function, "Invalid parameter detected", line); \
      DOUBLE_CONVERSION_ASSERT(false && "Invalid parameter detected"); \
    } \
  } while (false)

// Set last error
void SetLastError(ErrorCode code, const char* module, const char* function, const char* message, int line);

// Get last error
ErrorInfo GetLastError();

// Clear last error
void ClearLastError();

#else  // DOUBLE_CONVERSION_SAFE_MODE

// No-op macros when safe mode is disabled
#define DC_CHECK_NULL(ptr, module, function, line) \
  do { } while (false)

#define DC_CHECK_BUFFER_OVERFLOW(buffer_length, required_length, module, function, line) \
  do { } while (false)

#define DC_CHECK_NUMERIC_OVERFLOW(condition, module, function, line) \
  do { } while (false)

#define DC_CHECK_PARAMETER(condition, module, function, line) \
  do { } while (false)

inline void SetLastError(ErrorCode code, const char* module, const char* function, const char* message, int line) {}
inline ErrorInfo GetLastError() { return {kNoError, nullptr, nullptr, nullptr, 0}; }
inline void ClearLastError() {}

#endif  // DOUBLE_CONVERSION_SAFE_MODE

}  // namespace double_conversion

#endif  // DOUBLE_CONVERSION_SAFE_MODE_H_
