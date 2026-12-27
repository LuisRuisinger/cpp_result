# cpp_result

A Rust-inspired `Result<T, E>` type for C++17 and later.

## Features

- `Ok<T>` / `Err<E>` result values
- `void` specializations
- lvalue reference support
- functional chaining via `map`, `map_err`, `map_or`, `map_or_else`, `and_then`, and `or_else`
- niche storage: `Result<T, void>` and `Result<void, E>` are pointer-sized for types with a
  discoverable niche (`bool`, `float`, `double`, pointers, and enums), and `Result<T&, E&>` packs
  the branch flag into the low bit of the stored pointer
- freestanding support, detected automatically

## Requirements

C++17 or later. Tested with GCC, at C++17, C++20 and C++23, hosted and freestanding.

## Installation

### FetchContent

```cmake
include(FetchContent)

FetchContent_Declare(
        cpp_result
        GIT_REPOSITORY https://github.com/LuisRuisinger/cpp_result.git
        GIT_TAG v0.1.0
)

FetchContent_MakeAvailable(cpp_result)

target_link_libraries(your_target PRIVATE cpp::result)
```

### Installed package

```cmake
find_package(cpp_result 0.1.0 REQUIRED)

target_link_libraries(your_target PRIVATE cpp::result)
```

Both spell the dependency `cpp::result`, so switching between a vendored and an installed copy
needs no source changes.

Include:

```cpp
#include <cpp/result/result.hpp>
```

## Basic Usage

```cpp
#include <iostream>
#include <string>

#include <cpp/result/result.hpp>

using namespace cpp::result;

Result<float, std::string> divide(int a, int b) {
    if (b == 0)
        return Err(std::string("division by zero"));

    return Ok(static_cast<float>(a) / b);
}

int main() {
    auto result = divide(10, 2);

    if (result.is_ok())
        std::cout << result.unwrap_ref() << '\n';

    return 0;
}
```

## Propagating errors

`CPP_RESULT_TRY` unwraps a Result or returns its error from the enclosing function, like Rust's `?`:

```cpp
Result<Config, Error> load(std::string_view path)
{
    CPP_RESULT_TRY(std::string text, read_file(path));  // returns the Err, or initializes text
    CPP_RESULT_TRY(Config config, parse(text));
    CPP_RESULT_TRY(validate(config));                   // no declaration: just propagates
    return Ok(std::move(config));
}
```

The error converts implicitly into the enclosing function's error type. The expression is evaluated
once; a temporary's value and error are moved once, a named Result is copied from and left intact.

The first argument can also bind a reference, assign to an existing object, or be a structured
binding, which goes in parentheses because of its comma:

```cpp
CPP_RESULT_TRY(Item &item, find(key));     // a Result<Item &, E>: refers to the original object
CPP_RESULT_TRY(config.port, parse(text));  // assigns
CPP_RESULT_TRY((auto [w, h]), size());
```

It is a statement in standard C++, so it works with every compiler and, from C++20, in constant
expressions. It cannot be used inside another expression, the form with a declaration cannot be the
body of an unbraced `if` or loop, and a lambda using it needs an explicit return type.

## Namespace

The library lives in `cpp::result`, mirrored by the include path `<cpp/result/result.hpp>`.

Because `cpp` is a generic top-level prefix, the whole library can be relocated by defining
`CPP_RESULT_NAMESPACE` before including the header:

```cpp
#define CPP_RESULT_NAMESPACE acme::outcome
#include <cpp/result/result.hpp>

acme::outcome::Result<int, int> f();
```

Translation units that disagree on `CPP_RESULT_NAMESPACE` produce distinct, unrelated types, so a
mismatch is a compile error at the boundary rather than an ODR violation.

## Freestanding

Freestanding mode is selected automatically from `__STDC_HOSTED__`; there is no opt-in macro. In
this mode the header avoids hosted-only dependencies such as `<iostream>`, `<stdexcept>`, and
exception-based APIs, reaching the few facilities it needs through `CPP_RESULT_NAMESPACE::compat`
instead of `std`.

Freestanding builds need GCC or Clang. MSVC has no freestanding mode, and its kernel mode (`/kernel`)
is not supported; the header rejects both with an `#error`.

Errors trap via `__builtin_trap()` by default; see [Custom error handler](#custom-error-handler) to
change that.

`unwrap_or_throw()` is only available for hosted builds with exceptions enabled, and requires `E`
to derive from `std::exception`; the error is thrown as its own type. A `Result<T, void>` holding an
Err throws `cpp::result::bad_result_access`.

## Custom error handler

A failed check, such as `unwrap()` on an Err, calls `CPP_RESULT_ERROR(file, line, function, message)`.
Define it before including the header to use your own handler:

```cpp
[[noreturn]] void my_panic(const char *file, int line, const char *function, const char *message);

#define CPP_RESULT_ERROR(file, line, function, message) my_panic(file, line, function, message)
#include <cpp/result/result.hpp>
```

`file`, `line` and `function` are where your code called `unwrap()` or `expect()`; for the library's
internal checks they point into the header. `message` is a string literal, or whatever you passed to
`expect()`, so a handler taking `const char *` only accepts such messages there.

**The handler must not return.** `unwrap()` on an Err has no value to give back, so if the handler
returns, the code goes on to read one that does not exist, which is undefined behavior. The library
adds no check of its own after the handler.

If the handler calls a function of yours, mark that function `[[noreturn]]`, as `my_panic` above. This
is recommended, not required: a function that always throws or aborts works without it. But the
compiler cannot tell that from a declaration alone, and with the attribute it can warn, where the
function is defined, if the function may return after all.

Allowed, because control never comes back:

```cpp
// Several statements are fine
#define CPP_RESULT_ERROR(file, line, function, message)                        \
    std::fprintf(stderr, "%s:%d: %s: %s\n", file, line, function, message);    \
    std::abort()

// Throwing
#define CPP_RESULT_ERROR(file, line, function, message) \
    (void) (file), (void) (line), (void) (function);    \
    throw std::runtime_error(message)

// Halting, for example on a microcontroller
#define CPP_RESULT_ERROR(file, line, function, message)                \
    (void) (file), (void) (line), (void) (function), (void) (message); \
    disable_interrupts();                                              \
    for (;;)                                                           \
        wait_for_interrupt()
```

Cast arguments the handler does not use to `void`, as above. Otherwise the header's accessors can end
up with unused parameters, which `-Wextra` reports.

Not allowed, because they return:

```cpp
// Only logs
#define CPP_RESULT_ERROR(file, line, function, message) std::puts(message)

// Does nothing
#define CPP_RESULT_ERROR(file, line, function, message) ((void) 0)

// Returns when NDEBUG is defined, because assert() then does nothing
#define CPP_RESULT_ERROR(file, line, function, message) assert(false)

// Returns whenever recoverable is true
#define CPP_RESULT_ERROR(file, line, function, message) \
    if (!recoverable)                                   \
        std::abort()
```

To carry on after an error, handle it instead of unwrapping it: use `is_ok()`, `unwrap_or()`,
`map_or()` or `CPP_RESULT_TRY`.

Two more rules:

- **Use the same handler in every translation unit.** Different ones violate the one-definition rule:
  the linker keeps a single copy of each accessor, so one file's errors can end up in another file's
  handler. Defining it once for the whole build, or in one header that wraps this one, avoids that.
- **A throwing handler cannot be caught everywhere.** Storing a reserved niche value, such as a
  pointer forged to the address 1 in a `Result<int *, void>`, is reported from a `noexcept` function,
  so a throw there ends in `std::terminate()`.

`CPP_RESULT_ASSERT(condition)` checks internal invariants and can be replaced the same way.

## constexpr

From C++20, `Result` works in constant expressions, hosted and freestanding (with a standard library
whose `<memory>` provides `std::construct_at`). `CPP_RESULT_HAS_CONSTEXPR` is `1` when that is the case.

```cpp
constexpr int half(int v)
{
    return cpp::result::Result<int, int>(cpp::result::Ok(v)).map([](int x) { return x / 2; }).unwrap();
}

static_assert(half(4) == 2);
```

A few storage strategies stay runtime-only, because constant evaluation forbids what they rely on:

- niche storage for `bool` and pointers (`Result<bool, void>`, `Result<T *, void>`), which reserve a
  bit pattern that is not a valid value of the type;
- references paired with a small or reference error (`Result<T &, E &>`, `Result<T &, int>`), which tag
  the pointer's low bit.

C++17 builds are runtime-only: beginning an object's lifetime at compile time needs `std::construct_at`.

## Notes

Consuming methods such as `unwrap`, `unwrap_err`, `map`, and `and_then` are `&&`-qualified:

```cpp
auto value = std::move(result).unwrap();
```

Inspection methods such as `is_ok`, `is_err`, `unwrap_ref`, and `unwrap_err_ref` do not consume the
result. `unwrap_ref` and `unwrap_err_ref` borrow, so they are only available on lvalues: on a
temporary the reference would dangle once bound. Consume a temporary with `unwrap()` instead, which
returns by value:

```cpp
make().unwrap_ref();  // error: use of deleted function
make().unwrap();      // ok
```

Everything under `cpp::result::detail` is an implementation detail and is not part of the public
API. The public surface is `Result`, the `Ok` / `Err` factories, and the `cpp::result::wrapper`
types they return.

## Configuration

| Macro | Default | Effect |
| --- | --- | --- |
| `CPP_RESULT_NAMESPACE` | `cpp::result` | Relocates the library's namespace |
| `CPP_RESULT_ERROR(file, line, function, message)` | `std::cerr` + `std::terminate` (hosted), `__builtin_trap()` (freestanding) | Unrecoverable error path, must not return; see [above](#custom-error-handler) |
| `CPP_RESULT_ASSERT(c)` | `assert` (hosted), trap on failure (freestanding) | Internal assertions |
| `ENUM_SENTINEL_PROBE_CANDIDATE_COUNT` | `32` | Enum niche probe depth; lower reduces compile time |

CMake options (top-level builds only, except `CPP_RESULT_INSTALL`):

| Option | Default | Effect |
| --- | --- | --- |
| `CPP_RESULT_INSTALL` | on when top-level | Generate install rules |
| `CPP_RESULT_ENABLE_CLANG_TIDY` | `OFF` | Run clang-tidy over the test targets |
| `CPP_RESULT_ENABLE_SANITIZERS` | `OFF` | Build tests with ASan + UBSan |
| `CPP_RESULT_TEST_STANDARDS` | `17;23` | C++ standards each test is built for |
| `CPP_RESULT_WARNINGS_AS_ERRORS` | `ON` | Treat warnings as errors in the test suite |

## License

MIT. See [LICENSE](LICENSE).
