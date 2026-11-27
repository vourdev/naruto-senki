// Online Battle core logging. The core has no engine dependency: OnlineService routes the
// sink to CCLog("[NARSEN_NET] ...") on device; tests keep the stderr default.
#pragma once

namespace online
{
using LogSink = void (*)(const char *line);

void setLogSink(LogSink sink);
void log(const char *fmt, ...)
#if defined(__GNUC__) || defined(__clang__)
	__attribute__((format(printf, 1, 2)))
#endif
	;
} // namespace online
