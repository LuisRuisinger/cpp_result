// SPDX-License-Identifier: MIT

/**
 * @file
 * @brief State, accessors and the control flow of the combinators.
 *
 * The TEST_CONSTEXPR bodies also run at compile time on C++20 and later, where undefined behavior
 * is a compile error.
 */

// =================================================================================================
// Standard library
// =================================================================================================

#include <memory>
#include <string>
#include <type_traits>
#include <utility>

#include "support/check.hpp"

/**
 * @brief TEST_CONSTEXPR and CONSTEXPR_CHECK() for tests that use std::string, which is constexpr
 * only with a C++20 library that implements it.
 */
#if CPP_RESULT_HAS_CONSTEXPR && defined(__cpp_lib_constexpr_string) && \
    __cpp_lib_constexpr_string >= 201907L
#    define TEST_CONSTEXPR_STRING       constexpr
#    define CONSTEXPR_STRING_CHECK(...) static_assert(__VA_ARGS__)
#else
#    define TEST_CONSTEXPR_STRING
#    define CONSTEXPR_STRING_CHECK(...) static_assert(true)
#endif

namespace {

using cpp::result::Err;
using cpp::result::Ok;
using cpp::result::Result;

using value_result = Result<int, long>;

/**
 * @brief Halves an even number.
 *
 * @param v Number to halve.
 * @return Half of v, or v itself as the error if it is odd.
 */
TEST_CONSTEXPR value_result half(int v)
{
    if (v % 2 != 0)
        return Err(static_cast<long>(v));
    return Ok(v / 2);
}

// =================================================================================================
// Accessors and combinators
// =================================================================================================

/**
 * @brief Accessors return the active payload, and assignment switches branches.
 */
TEST_CONSTEXPR bool accessors()
{
    value_result ok = Ok(1);
    value_result err = Err(2L);

    CHECK(ok.is_ok() && err.is_err());
    CHECK(ok.unwrap_ref() == 1 && err.unwrap_err_ref() == 2L);
    CHECK(ok.unwrap_or(5) == 1 && err.unwrap_or(5) == 5);
    CHECK(value_result(Ok(3)).unwrap() == 3);
    CHECK(ok == Ok(1) && ok != Err(1L));

    // Assignment switches branches.
    ok = err;
    CHECK(ok.is_err() && ok.unwrap_err_ref() == 2L);

    Result<void, long> unit = Ok();
    unit.unwrap();
    unit = Err(3L);
    CHECK(unit.unwrap_err_ref() == 3L);

    return true;
}

CONSTEXPR_CHECK(accessors());

/**
 * @brief Combinators run the active branch's callback only, and stop at the first error.
 */
TEST_CONSTEXPR bool combinators()
{
    int  calls = 0;
    auto counted_half = [&calls](int v) {
        ++calls;
        return half(v);
    };

    // Only the active branch's callback runs.
    CHECK(value_result(Ok(2)).map([](int v) { return v * 2; }).unwrap() == 4);
    CHECK(value_result(Err(3L)).map(counted_half).unwrap_err() == 3L);
    CHECK(value_result(Err(3L)).map_err([](long e) { return -e; }).unwrap_err() == -3L);
    CHECK(calls == 0);

    // 12 -> 6 -> 3, then 3 is odd: the third step never runs.
    auto failed = half(12).and_then(counted_half).and_then(counted_half).and_then(counted_half);
    CHECK(calls == 2 && failed.unwrap_err_ref() == 3L);

    auto recover = [](long e) { return value_result(Ok(static_cast<int>(e))); };
    CHECK(value_result(Err(4L)).or_else(recover).unwrap() == 4);
    CHECK(value_result(Ok(2)).map_or(-1, [](int v) { return v; }) == 2);
    CHECK(
        value_result(Err(1L)).map_or_else(
            [](long e) { return -e; },
            [](int v) { return long{v}; }) == -1L);

    // A void callback yields a void branch.
    auto observed = value_result(Ok(1)).map([](int) {});
    static_assert(std::is_same_v<decltype(observed), Result<void, long>>);

    return true;
}

CONSTEXPR_CHECK(combinators());

// =================================================================================================
// Payload types
// =================================================================================================

/**
 * @brief Payloads with their own destructor and copy operations, constexpr from C++20.
 */
TEST_CONSTEXPR_STRING bool non_trivial_payloads()
{
    Result<std::string, int> ok = Ok(std::string("value"));
    Result<std::string, int> copy = ok;
    CHECK(copy.unwrap_ref() == "value" && std::move(ok).unwrap() == "value");

    copy = Err(1);
    CHECK(copy.is_err());

    Result<std::string, void> one_sided = Ok(std::string("x"));
    CHECK(std::move(one_sided).map([](std::string &&s) { return s.size(); }).unwrap() == 1U);

    return true;
}

CONSTEXPR_STRING_CHECK(non_trivial_payloads());

/**
 * @brief Payloads that can be moved but not copied, within a branch and across.
 */
bool move_only_payloads()
{
    Result<std::unique_ptr<int>, int> owned = Ok(std::make_unique<int>(7));
    CHECK(*std::move(owned).unwrap() == 7);

    // Move assignment of a move-only payload, within a branch and across.
    Result<std::unique_ptr<int>, int> target = Ok(std::make_unique<int>(1));
    Result<std::unique_ptr<int>, int> source = Ok(std::make_unique<int>(2));
    target = std::move(source);
    CHECK(*target.unwrap_ref() == 2);
    target = Result<std::unique_ptr<int>, int>(Err(3));
    CHECK(target.unwrap_err_ref() == 3);
    target = Result<std::unique_ptr<int>, int>(Ok(std::make_unique<int>(4)));
    CHECK(*target.unwrap_ref() == 4);

    // Explicit constructors need direct-initialization.
    Result<std::unique_ptr<int>, int> adopted(Ok(new int(5)));
    CHECK(*adopted.unwrap_ref() == 5);

    return true;
}

}  // namespace

int main()
{
    accessors();
    combinators();
    non_trivial_payloads();
    move_only_payloads();

    return test::report();
}
