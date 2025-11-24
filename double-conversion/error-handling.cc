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

#include "error-handling.h"
#include <cstdio>
#include <cstdarg>

namespace double_conversion {

namespace {

// Global error handler
ErrorHandler g_error_handler = DefaultErrorHandler;

// Error message strings
const char* ErrorCodeToString(ErrorCode code) {
  switch (code) {
    case kNoError: return "No error";
    case kNullPointer: return "Null pointer";
    case kBufferOverflow: return "Buffer overflow";
    case kNumericOverflow: return "Numeric overflow";
    case kInvalidParameter: return "Invalid parameter";
    case kExecutionTimeout: return "Execution timeout";
    case kMemoryLimitExceeded: return "Memory limit exceeded";
    case kConcurrentRequestLimitExceeded: return "Concurrent request limit exceeded";
    case kUnsupportedOperation: return "Unsupported operation";
    case kInternalError: return "Internal error";
    default: return "Unknown error";
  }
}

}  // namespace

void SetErrorHandler(ErrorHandler handler) {
  if (handler != DOUBLE_CONVERSION_NULLPTR) {
    g_error_handler = handler;
  }
}

ErrorHandler GetErrorHandler() {
  return g_error_handler;
}

void DefaultErrorHandler(const ErrorInfo& error_info) {
  char buffer[512];
  FormatError(error_info, buffer, sizeof(buffer));
  fprintf(stderr, "%s\n", buffer);
}

int FormatError(const ErrorInfo& error_info, char* buffer, int buffer_length) {
  if (buffer == DOUBLE_CONVERSION_NULLPTR || buffer_length <= 0) {
    return 0;
  }
  return snprintf(buffer, static_cast<size_t>(buffer_length),
                  "Error in %s at %s:%d: %s (code: %d)",
                  error_info.function != DOUBLE_CONVERSION_NULLPTR ? error_info.function : "unknown",
                  error_info.file != DOUBLE_CONVERSION_NULLPTR ? error_info.file : "unknown",
                  error_info.line,
                  error_info.message != DOUBLE_CONVERSION_NULLPTR ? error_info.message : ErrorCodeToString(error_info.code),
                  error_info.code);
}

void ReportError(ErrorCode code, const char* function, const char* file, int line, void* context) {
  ErrorInfo error_info = {
    code,
    ErrorCodeToString(code),
    function,
    file,
    line,
    context
  };
  if (g_error_handler != DOUBLE_CONVERSION_NULLPTR) {
    g_error_handler(error_info);
  }
}

}  // namespace double_conversion