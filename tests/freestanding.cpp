// SPDX-License-Identifier: MIT

/**
 * @file
 * @brief The freestanding build, compiled with -ffreestanding.
 *
 * The header must pick its freestanding path on its own, avoid hosted headers, and still provide
 * the full non-throwing API through its compat layer.
 */

#include "support/check.hpp"

static_assert(!CPP_RESULT_HOSTED, "this test must be built with -ffreestanding");
static_assert(!CPP_RESULT_HAS_EXCEPTIONS);

namespace {

using cpp::result::Err;
using cpp::result::Ok;
using cpp::result::Result;

/**
 * @brief Enum payload.
 */
enum class state : unsigned char {
    idle,
    busy
};

/**
 * @brief Halves an even number.
 *
 * @param v Number to halve.
 * @return Half of v, or v itself as the error if it is odd.
 */
Result<int, long> half(int v)
{
    if (v % 2 != 0)
        return Err(static_cast<long>(v));
    return Ok(v / 2);
}

// =================================================================================================
// Freestanding API
// =================================================================================================

/**
 * @brief Constant evaluation, with std::construct_at from <memory> where available.
 */
TEST_CONSTEXPR bool constant_evaluation()
{
    CHECK(Result<int, long>(Ok(4)).map([](int v) { return v / 2; }).unwrap() == 2);

    Result<state, void> one_sided = Ok(state::busy);
    CHECK(one_sided.unwrap_ref() == state::busy);

    Result<void, long> err = Err(1L);
    CHECK(err.unwrap_err_ref() == 1L);

    return true;
}

CONSTEXPR_CHECK(constant_evaluation());

/**
 * @brief Accessors, combinators and each kind of storage work at runtime.
 */
bool exercise()
{
    CHECK(half(8).and_then(half).unwrap() == 2);
    CHECK(half(3).unwrap_err() == 3L);
    CHECK(half(4).map([](int v) { return v + 1; }).unwrap_or(0) == 3);
    CHECK(half(5).map_err([](long e) { return e * 2; }).unwrap_err() == 10L);
    CHECK(half(6).map_or_else([](long e) { return e; }, [](int v) { return long{v}; }) == 3L);
    CHECK(half(7).or_else([](long) { return half(2); }).unwrap() == 1);
    CHECK(half(2) == Ok(1));

    Result<state, void> one_sided = Ok(state::busy);
    CHECK(one_sided.is_ok() && one_sided.unwrap_ref() == state::busy);

    int                  target = 0;
    Result<int &, int &> ref = Ok(target);
    CHECK(&ref.unwrap_ref() == &target);

    Result<void, void> unit = Err();
    CHECK(unit.is_err());

    return true;
}

// =================================================================================================
// Rollback
// =================================================================================================

// CPP_RESULT_HAS_EXCEPTIONS is 0 here, but the language's exceptions are usually still on.
#if defined(__cpp_exceptions) || defined(__EXCEPTIONS)
/**
 * @brief Number of owner objects not destroyed yet.
 */
int owners_alive = 0;

/**
 * @brief Counts its live objects in owners_alive.
 */
struct owner {
    int value;
    explicit owner(int v) noexcept
        : value(v)
    {
        ++owners_alive;
    }
    owner(owner &&other) noexcept
        : value(other.value)
    {
        ++owners_alive;
    }
    owner(const owner &other) noexcept
        : value(other.value)
    {
        ++owners_alive;
    }
    owner &operator=(const owner &) = delete;
    ~owner()
    {
        --owners_alive;
    }
};

/**
 * @brief Whether copying a fragile throws.
 */
bool fragile_throws = false;

/**
 * @brief Throws from its copy constructor while fragile_throws is set.
 */
struct fragile {
    int value;
    explicit fragile(int v) noexcept
        : value(v)
    {
    }
    fragile(const fragile &other)
        : value(other.value)
    {
        if (fragile_throws)
            throw 42;
    }
    fragile &operator=(const fragile &) = default;
};

/**
 * @brief A switch of branches whose construction throws restores the old payload, as in a hosted
 * build.
 *
 * It used to skip the rollback and leave the Result naming a payload it had already destroyed.
 */
bool rollback_without_the_hosted_library()
{
    {
        Result<fragile, owner> a = Err(owner(1));
        Result<fragile, owner> b = Ok(fragile(2));
        fragile_throws = true;
        bool caught = false;
        try {
            a = b;
        } catch (int) {
            caught = true;
        }
        fragile_throws = false;
        CHECK(caught);
        CHECK(a.is_err() && a.unwrap_err_ref().value == 1);
    }
    CHECK(owners_alive == 0);  // every owner destroyed exactly once

    return true;
}
#else
/**
 * @brief Nothing to roll back without exceptions.
 */
bool rollback_without_the_hosted_library()
{
    return true;
}
#endif

}  // namespace

/**
 * @brief Runs the tests.
 *
 * Freestanding, main has no special meaning to the compiler: Clang mangles it like any other
 * function unless it is given C linkage.
 */
extern "C" int main()
{
    constant_evaluation();
    exercise();
    rollback_without_the_hosted_library();
    return test::report();
}
