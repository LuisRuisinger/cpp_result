# Changelog

All notable changes to this project are documented here. Versions follow
[Semantic Versioning](https://semver.org/); before 1.0, a minor bump marks a breaking change and a
patch bump marks new features or fixes.

Every PR adds its user-facing changes under `Unreleased`. A release PR renames that section to the
new version and bumps the `CPP_RESULT_VERSION_*` macros in `include/cpp/result/result.hpp`; merging
it to `master` tags and publishes the release.

## [Unreleased]

## [0.2.0] - 2026-12-27

- Breaking: the header is now `<cpp/result/result.hpp>` instead of `<result/result.hpp>`, the
  namespace is `cpp::result` instead of `lsr::result`, and the CMake target is `cpp::result` instead
  of `lsr::result`, in the package `cpp_result` instead of `result`.
- Breaking: CMake 3.23 or newer is required, up from 3.16.
- Breaking: `map_or` and `map_or_else` take the fallback first and the callback second, like Rust:
  `map_or(fallback, fn)` instead of `map_or(fn, fallback)`.
- Breaking: `RESULT_ERROR` is now `CPP_RESULT_ERROR`, always called as
  `CPP_RESULT_ERROR(file, line, function, message)`, so a custom handler needs a single
  four-parameter definition.
- Failed `unwrap` and `expect` calls now report the line of the call.
- Fixed: `unwrap("message")` compiled and reported the message as the file name. It is rejected now;
  use `expect("message")`.
- Fixed: a custom `CPP_RESULT_ERROR` that expands to several statements ran all but the first even
  when the check succeeded.
- `CPP_RESULT_TRY(declaration, expr)` and `CPP_RESULT_TRY(expr)`: unwrap a Result or return its error
  from the enclosing function, like Rust's `?`. Standard C++, so it works with every compiler.
- Niche storage: `Result<T, void>` and `Result<void, E>` are no larger than their payload for `bool`,
  references, and pointers to types aligned to 2 or more, and `Result<T&, E&>` packs the branch flag
  into the stored pointer if both types are aligned to 2 or more.
- Breaking: `float`, `double` and enums no longer have a niche, because any of their representations
  can be a valid value. One-sided Results of these types use a separate flag and are larger than in
  0.1.0.
- Freestanding support with GCC and Clang, detected automatically. MSVC kernel mode is rejected with
  an `#error`.
- Corrected value categories and lifetimes when forwarding through accessors and combinators.
- CMake package: installable `cpp::result` target with a `find_package` config.
- Fixed: `map`, `map_err`, `map_or` and `map_or_else` returned a dangling reference when the
  callback returned a reference into a value payload.
- Fixed: `Result` is usable in constant expressions on C++20 and later, as its `constexpr`
  markings promised; helper functions in the conversion path were missing `constexpr`.
- Fixed: warnings under `-Wshadow` (GCC) and `-Wpedantic` at C++17 (Clang) in the header.
- constexpr from C++20 extended to non-trivial payloads, one-sided references and freestanding
  builds; `CPP_RESULT_HAS_CONSTEXPR` reports availability.
- No storage reads through an inactive union member any more: reference niches store a plain
  value, and the bool/pointer niches and tagged references inspect bytes through `unsigned char` to
  find the active branch.
- Fewer moves: callbacks borrow the payload in place, propagated branches and callback results move
  straight into the new Result, and one-sided Results construct in place. `map` went from 6 moves to
  4, propagation from 5 to 3, `Result<T, void>` construction from 4 to 2.
- `map`, `map_err` and `map_or` construct a by-value callback result directly in the new Result
  (no temporary, no move), so a chain of maps adds no moves beyond the callbacks' own, and `map` /
  `map_err` can produce payloads that cannot be moved at all (`std::atomic`, pinned types).
- Fixed: `unwrap()` and friends on an rvalue one-sided Result (`Result<T, void>`) returned `T&&` into
  the dying temporary; consuming accessors now always return by value.
- `bad_result_access` (thrown by `unwrap_or_throw()` on an Err without a payload) moved from
  `cpp::result::detail` to `cpp::result`, so it can be caught by name.
- `unwrap_ref()` and `unwrap_err_ref()` are deleted on rvalues: borrowing from a temporary dangles
  once bound. Use `unwrap()` / `unwrap_err()` on temporaries.

## [0.1.0] - 2026-05-23

- Initial release.
