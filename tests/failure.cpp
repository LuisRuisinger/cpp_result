// SPDX-License-Identifier: MIT
//
// Failure paths. CPP_RESULT_ERROR is routed into an exception (the documented customisation point)
// so every wrong-branch access is observable in process.

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <stdexcept>
#include <string>

namespace test {

inline int panics = 0;  // how often the handler ran

struct panic {
    const char *file = "";
    int         line = 0;
    std::string message;

    panic(const char *file_name, int line_number, const char * /*function*/, const char *msg)
        : file(file_name),
          line(line_number),
          message(msg)
    {
    }
};

}  // namespace test

// Two statements on purpose: a check that succeeds must run neither.
#define CPP_RESULT_ERROR(file, line, function, message) \
    ++::test::panics;                                   \
    throw ::test::panic(file, line, function, message)

#include "support/check.hpp"

namespace {

using cpp::result::Err;
using cpp::result::Ok;
using cpp::result::Result;

template <typename Exception = test::panic, typename Fn>
bool throws(Fn &&fn)
{
    try {
        fn();
    } catch (const Exception &) {
        return true;
    }
    return false;
}

bool wrong_branch_access_fails()
{
    Result<int, long> ok = Ok(1);
    Result<int, long> err = Err(2L);

    CHECK(throws([&] { static_cast<void>(err.unwrap_ref()); }));
    CHECK(throws([&] { static_cast<void>(err.unwrap()); }));
    CHECK(throws([] { static_cast<void>(Result<int, long>(Err(2L)).unwrap()); }));
    CHECK(throws([&] { static_cast<void>(ok.unwrap_err_ref()); }));
    CHECK(throws([] { static_cast<void>(Result<int, long>(Ok(1)).unwrap_err()); }));
    CHECK(throws([] { Result<void, long>(Err(2L)).unwrap(); }));
    CHECK(throws([] { Result<int, void>(Ok(1)).unwrap_err(); }));

    const int before = test::panics;
    CHECK(!throws([&] { static_cast<void>(ok.unwrap_ref()); }));
    CHECK(!throws([&] { static_cast<void>(ok.expect("unused")); }));
    CHECK(!throws([&] { static_cast<void>(err.unwrap_err_ref()); }));
    CHECK(test::panics == before);

    return true;
}

bool reports_message_and_call_site()
{
    Result<int, long> err = Err(1L);
    int               line = 0;

    try {
        line = __LINE__ + 1;
        static_cast<void>(err.expect("custom message"));
        CHECK(false);
    } catch (const test::panic &p) {
        CHECK(p.message == "custom message");
        CHECK(std::strstr(p.file, "failure.cpp") != nullptr);  // the caller, not the header
        CHECK(p.line == line);
    }

    try {
        line = __LINE__ + 1;
        static_cast<void>(err.unwrap());
        CHECK(false);
    } catch (const test::panic &p) {
        CHECK(p.line == line);
    }

    return true;
}

bool unwrap_or_throw()
{
    Result<int, std::runtime_error> ok = Ok(1);
    CHECK(ok.unwrap_or_throw() == 1);

    // The error is thrown as its own type.
    CHECK(throws<std::runtime_error>([] {
        static_cast<void>(
            Result<int, std::runtime_error>(Err(std::runtime_error("boom"))).unwrap_or_throw());
    }));
    // An Err without a payload throws the library's own, public exception type.
    CHECK(throws<cpp::result::bad_result_access>([] {
        Result<void, void>(Err()).unwrap_or_throw();
    }));

    return true;
}

// Converts to a pointer forged to the niche sentinel (the address 1), through a conversion that may
// throw: building the Result is then not noexcept, so only the library's own guarantee stops the
// report from unwinding.
struct forged_address {
    operator std::int32_t *() const  // NOLINT(google-explicit-constructor)
    {
        return reinterpret_cast<std::int32_t *>(std::uintptr_t{1});
    }
};

// Storing the sentinel is a broken precondition. It is reported through CPP_RESULT_ERROR and never
// throws: this file's throwing handler ends in std::terminate() instead of unwinding. Runs last: it
// ends the process.
[[noreturn]] void forged_pointer_terminates()
{
    std::set_terminate([] { std::_Exit(test::report()); });

    try {
        Result<std::int32_t *, void> forged = Ok(forged_address{});
        static_cast<void>(forged);
    } catch (...) {
        CHECK(false);  // the report unwound into the caller instead of terminating
    }

    CHECK(false);  // reached only if the forged pointer was stored
    std::_Exit(test::report());
}

}  // namespace

int main()
{
    wrong_branch_access_fails();
    reports_message_and_call_site();
    unwrap_or_throw();
    forged_pointer_terminates();
}
