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

#ifndef DOUBLE_CONVERSION_ERROR_HANDLING_H_
#define DOUBLE_CONVERSION_ERROR_HANDLING_H_

#include "utils.h"

namespace double_conversion {

// Error code definitions
enum ErrorCode {
  kNoError = 0,
  kNullPointer,
  kBufferOverflow,
  kNumericOverflow,
  kInvalidParameter,
  kExecutionTimeout,
  kMemoryLimitExceeded,
  kConcurrentRequestLimitExceeded,
  kUnsupportedOperation,
  kInternalError
};

// Error information structure
struct ErrorInfo {
  ErrorCode code;
  const char* message;
  const char* function;
  const char* file;
  int line;
  void* context;
};

// Error handler function type
typedef void (*ErrorHandler)(const ErrorInfo& error_info);

// Set the global error handler
void SetErrorHandler(ErrorHandler handler);

// Get the current global error handler
ErrorHandler GetErrorHandler();

// Default error handler that prints to stderr
void DefaultErrorHandler(const ErrorInfo& error_info);

// Format error message into a buffer
int FormatError(const ErrorInfo& error_info, char* buffer, int buffer_length);

// Check if safe mode is enabled
#ifdef DOUBLE_CONVERSION_SAFE_MODE
#define DC_SAFE_MODE_ENABLED 1
#else
#define DC_SAFE_MODE_ENABLED 0
#endif

// Assert macro with error reporting
#ifdef DC_SAFE_MODE_ENABLED
#define DC_ASSERT(condition, error_code, context) \
  do { \
    if (!(condition)) { \
      double_conversion::ReportError(error_code, __FUNCTION__, __FILE__, __LINE__, context); \
      DOUBLE_CONVERSION_ASSERT(condition); \
    } \
  } while (false)
#else
#define DC_ASSERT(condition, error_code, context) \
  DOUBLE_CONVERSION_ASSERT(condition)
#endif

// Check for null pointer
#define DC_CHECK_NULL(ptr, context) \
  DC_ASSERT((ptr) != DOUBLE_CONVERSION_NULLPTR, kNullPointer, context)

// Check for buffer overflow
#define DC_CHECK_BUFFER_SIZE(buffer, required_size, context) \
  DC_ASSERT((buffer).length() >= (required_size), kBufferOverflow, context)

// Check for valid parameter range
#define DC_CHECK_PARAM_RANGE(value, min, max, context) \
  DC_ASSERT(((value) >= (min)) && ((value) <= (max)), kInvalidParameter, context)

// Report an error
void ReportError(ErrorCode code, const char* function, const char* file, int line, void* context);

}  // namespace double_conversion

#endif  // DOUBLE_CONVERSION_ERROR_HANDLING_H_