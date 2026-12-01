#pragma once
#include "mozilla/Logging.h"
#include "mozilla/Maybe.h"
#include "nsString.h"
#include "nsThreadUtils.h"
namespace mozilla::net {
inline mozilla::LazyLogModule gHttpLog("nsHttp");
inline mozilla::LazyLogModule gHttpIOLog("nsHttpIO");
void LogCallingScriptLocation(void* instance);
void LogCallingScriptLocation(void* instance,
                              const mozilla::Maybe<nsCString>& aLogLocation);
}  // namespace mozilla::net
#ifndef LOG
#  define LOG(args) ((void)0)
#  define LOG1(args) ((void)0)
#  define LOG2(args) ((void)0)
#  define LOG3(args) ((void)0)
#  define LOG4(args) ((void)0)
#  define LOG5(args) ((void)0)
#  define LOG_ENABLED() (false)
#  define LOG1_ENABLED() (false)
#  define LOG2_ENABLED() (false)
#  define LOG3_ENABLED() (false)
#  define LOG4_ENABLED() (false)
#  define LOG5_ENABLED() (false)
#endif
