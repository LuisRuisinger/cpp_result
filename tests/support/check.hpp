// SPDX-License-Identifier: MIT

/**
 * @file
 * @brief Minimal check harness.
 *
 * No framework: every test file is its own executable, and a test passes when it compiles (static
 * checks) and its main() returns 0 (runtime checks).
 *
 * Test bodies are written once and run twice where possible:
 *
 *     TEST_CONSTEXPR bool some_test() { ...; CHECK(x); ...; return true; }
 *     CONSTEXPR_CHECK(some_test());   // at compile time on C++20+: UB becomes a compile error
 *     int main() { some_test(); return test::report(); }   // at runtime, under sanitizers in CI
 */

#ifndef CPP_RESULT_TESTS_SUPPORT_CHECK_HPP_
#define CPP_RESULT_TESTS_SUPPORT_CHECK_HPP_

#include <cpp/result/result.hpp>

#if CPP_RESULT_HOSTED
#    include <cstdio>
#endif

// =================================================================================================
// Compile-time checks
// =================================================================================================

/**
 * @brief TEST_CONSTEXPR marks a test body that also runs at compile time, and CONSTEXPR_CHECK()
 * runs it there. Without constexpr support both leave only the runtime test.
 */
#if CPP_RESULT_HAS_CONSTEXPR
#    define TEST_CONSTEXPR       constexpr
#    define CONSTEXPR_CHECK(...) static_assert(__VA_ARGS__)
#else
#    define TEST_CONSTEXPR
#    define CONSTEXPR_CHECK(...) static_assert(true)
#endif

// =================================================================================================
// Runtime checks
// =================================================================================================

namespace test {

/**
 * @brief Number of failed checks so far.
 *
 * @return Reference to the counter.
 */
inline int &failure_count() noexcept
{
    static int count = 0;
    return count;
}

/**
 * @brief Records a failed check, and prints it in a hosted build.
 *
 * Not constexpr on purpose: a CHECK() that fails during constant evaluation calls it, which is a
 * compile error rather than a silent pass.
 *
 * @param expression The checked expression as text.
 * @param file Source file of the check.
 * @param line Line of the check.
 */
inline void fail(const char *expression, const char *file, int line) noexcept
{
#if CPP_RESULT_HOSTED
    std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", file, line, expression);
#else
    (void) expression;
    (void) file;
    (void) line;
#endif
    ++failure_count();
}

/**
 * @brief Sums up the run, for main() to return.
 *
 * @return 0 if every check passed, 1 otherwise.
 */
inline int report() noexcept
{
#if CPP_RESULT_HOSTED
    if (failure_count() != 0)
        std::fprintf(stderr, "%d check(s) failed\n", failure_count());
#endif
    return failure_count() == 0 ? 0 : 1;
}

}  // namespace test

/**
 * @brief Checks a condition, and records a failure without stopping the test.
 *
 * Variadic, so that a condition may contain commas.
 */
#define CHECK(...) \
    ((__VA_ARGS__) ? static_cast<void>(0) : ::test::fail(#__VA_ARGS__, __FILE__, __LINE__))

#endif  // CPP_RESULT_TESTS_SUPPORT_CHECK_HPP_
