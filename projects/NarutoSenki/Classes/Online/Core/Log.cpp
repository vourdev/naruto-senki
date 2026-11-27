#include "Online/Core/Log.h"

#include <cstdarg>
#include <cstdio>

namespace online
{
namespace
{
void stderrSink(const char *line)
{
	std::fprintf(stderr, "[NARSEN_NET] %s\n", line);
}
LogSink g_sink = stderrSink;
} // namespace

void setLogSink(LogSink sink)
{
	g_sink = sink ? sink : stderrSink;
}

void log(const char *fmt, ...)
{
	char buf[512];
	va_list args;
	va_start(args, fmt);
	std::vsnprintf(buf, sizeof(buf), fmt, args);
	va_end(args);
	g_sink(buf);
}
} // namespace online
