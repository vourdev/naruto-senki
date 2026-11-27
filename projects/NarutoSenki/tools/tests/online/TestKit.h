// Minimal C++ test kit for the online core (no engine, no third-party framework).
#pragma once
#include <cstdio>
#include <functional>
#include <sstream>
#include <string>
#include <vector>

namespace testkit
{
struct Case
{
	const char *name;
	std::function<void()> fn;
};

inline std::vector<Case> &registry()
{
	static std::vector<Case> cases;
	return cases;
}

inline bool &currentFailed()
{
	static bool failed = false;
	return failed;
}

struct Registrar
{
	Registrar(const char *name, std::function<void()> fn) { registry().push_back({name, std::move(fn)}); }
};

template <typename A, typename B>
std::string show(const A &a, const B &b)
{
	std::ostringstream os;
	os << a << " != " << b;
	return os.str();
}
} // namespace testkit

#define TK_CAT2(a, b) a##b
#define TK_CAT(a, b) TK_CAT2(a, b)
#define TEST(name)                                                   \
	static void name();                                              \
	static testkit::Registrar TK_CAT(reg_, name)(#name, name);       \
	static void name()

#define CHECK(cond)                                                                       \
	do                                                                                    \
	{                                                                                     \
		if (!(cond))                                                                      \
		{                                                                                 \
			std::printf("  check failed: %s (%s:%d)\n", #cond, __FILE__, __LINE__);       \
			testkit::currentFailed() = true;                                              \
		}                                                                                 \
	} while (0)

#define CHECK_EQ(a, b)                                                                                        \
	do                                                                                                        \
	{                                                                                                         \
		if (!((a) == (b)))                                                                                    \
		{                                                                                                     \
			std::printf("  check failed: %s == %s -> %s (%s:%d)\n", #a, #b, testkit::show((a), (b)).c_str(), \
						__FILE__, __LINE__);                                                                  \
			testkit::currentFailed() = true;                                                                  \
		}                                                                                                     \
	} while (0)
