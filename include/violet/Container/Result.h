// 🌺💜 Violet: Extended C++ standard library
// Copyright (c) 2025-2027 Noelware, LLC. <team@noelware.org>, et al.
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.

#pragma once

#include "detail/TaggedUnion.h"

#include <violet/SourceLocation.h>
#include <violet/Violet.h>

// ~> Bazel:   --@violet//violet/buildsystem/bazel/flags:backwards_stl=expected
// ~> CMake:   -DVIOLET_BACKWARDS_STL_EXPECTED=ON
// ~> Meson:   -Dviolet_backwards_stl_expected=true
// ~> Foreign: -DVIOLET_FEATURE_BACKWARDS_STL_EXPECTED=1 in `$CC` / `$CXX`
// --------------------------------------------------------------------------------
// This allows `violet::Result` to be fully compatible with `std:expected` (C++23),
// atleast with `violet::Result` <-> `std::expected` but not be API compatible.
#ifndef VIOLET_FEATURE_BACKWARDS_STL_EXPECTED
#define VIOLET_FEATURE_BACKWARDS_STL_EXPECTED 0
#endif

// ~> Bazel:   --@violet//violet/buildsystem/bazel/flags:backwards_stl=absl_status
// ~> CMake:   -DVIOLET_BACKWARDS_STL_ABSL_STATUS=ON
// ~> Meson:   -Dviolet_backwards_stl_absl_status=true
// ~> Foreign: -DVIOLET_FEATURE_BACKWARDS_ABSL_STATUS=1 in `$CC` / `$CXX`
// --------------------------------------------------------------------------------
// This allows `violet::Result` to be fully compatible with `absl::StatusOr`,
// atleast with `violet::Result` <-> `absl::StatusOr` but not be API compatible.
#if defined(VIOLET_FEATURE_ABSEIL) && VIOLET_FEATURE(ABSEIL)
#ifndef VIOLET_FEATURE_BACKWARDS_ABSL_STATUS
#define VIOLET_FEATURE_BACKWARDS_ABSL_STATUS 0
#endif
#else
#define VIOLET_FEATURE_BACKWARDS_ABSL_STATUS 0
#endif

#if VIOLET_REQUIRE_STL(202302L) && VIOLET_FEATURE(BACKWARDS_STL_EXPECTED)
#include <expected>
#endif

#if VIOLET_FEATURE(BACKWARDS_ABSL_STATUS)
#include "absl/status/status.h"
#include "absl/status/statusor.h"
#endif

#include <type_traits>
#include <utility>

namespace violet {

template<typename T, typename E>
struct Result;

template<typename E>
struct Err;

#if VIOLET_FEATURE(BACKWARDS_ABSL_STATUS)
/// Identity hook so `Result<T, absl::Status>` works with no extra code. See [`absl_status_convertible`].
NOELDOC_SINCE("current")
inline auto ToAbslStatus(const absl::Status& status) -> const absl::Status&
{
    return status;
}

/// Identity hook so `Result<T, absl::Status>` works with no extra code. See [`absl_status_convertible`].
NOELDOC_SINCE("current")
inline auto FromAbslStatus(std::type_identity<absl::Status>, const absl::Status& status) -> absl::Status
{
    return status;
}

/// Satisfied by error types that can convert to and from [`absl::Status`].
///
/// An error type opts in by defining two functions in its own namespace, which are found
/// through argument-dependent lookup (the same idea as Abseil's `AbslStringify`):
///
/// ```cpp
/// namespace mylib {
///
/// struct ParseError final { /* ... */ };
///
/// auto ToAbslStatus(const ParseError& error) -> absl::Status;
/// auto FromAbslStatus(std::type_identity<ParseError>, const absl::Status& status) -> ParseError;
///
/// } // namespace mylib
/// ```
///
/// `ToAbslStatus` must never return an OK status; [`Result`] reports that as `absl::InternalError`.
///
/// ## Remarks
/// Only available when the `BACKWARDS_STL_ABSL_STATUS` feature is enabled.
///
/// @since current
template<typename E>
concept absl_status_convertible = requires(const E& error, const absl::Status& status) {
    { ToAbslStatus(error) } -> std::convertible_to<absl::Status>;
    { FromAbslStatus(std::type_identity<E>{}, status) } -> std::convertible_to<E>;
};
#endif

namespace NOELDOC_HIDE result_internal {

template<typename T, typename E>
struct Storage: private container_internal::TaggedUnion<T, E> {
    using base = container_internal::TaggedUnion<T, E>;
    using base::base;

    [[nodiscard]]
    NOELDOC_SINCE("26.02") constexpr auto Ok() const noexcept -> bool
    {
        return this->template Holds<0L>();
    }

    [[nodiscard]]
    NOELDOC_SINCE("26.02") constexpr auto Err() const noexcept -> bool
    {
        return this->template Holds<1L>();
    }

    [[nodiscard]]
    NOELDOC_SINCE("26.02") constexpr auto Value(SourceLocation loc = std::source_location::current()) & noexcept -> T&
    {
        VIOLET_DEBUG_ASSERT_LOC(this->Ok(), "invalid invariant", loc);
        return this->template Get<0L>();
    }

    [[nodiscard]]
    NOELDOC_SINCE("26.02") constexpr auto Value(SourceLocation loc = std::source_location::current()) const& noexcept
        -> const T&
    {
        VIOLET_DEBUG_ASSERT_LOC(this->Ok(), "invalid invariant", loc);
        return this->template Get<0L>();
    }

    [[nodiscard]]
    NOELDOC_SINCE("26.02") constexpr auto Value(SourceLocation loc = std::source_location::current()) && noexcept -> T&&
    {
        VIOLET_DEBUG_ASSERT_LOC(this->Ok(), "invalid invariant", loc);
        return VIOLET_MOVE(*this).template Get<0L>();
    }

    [[nodiscard]]
    NOELDOC_SINCE("26.02") constexpr auto Value(SourceLocation loc = std::source_location::current()) const&& noexcept
        -> const T&&
    {
        VIOLET_DEBUG_ASSERT_LOC(this->Ok(), "invalid invariant", loc);
        return VIOLET_MOVE(*this).template Get<0L>();
    }

    [[nodiscard]]
    NOELDOC_SINCE("26.02") constexpr auto Error(SourceLocation loc = std::source_location::current()) & noexcept -> E&
    {
        VIOLET_DEBUG_ASSERT_LOC(this->Err(), "invalid invariant", loc);
        return this->template Get<1L>();
    }

    [[nodiscard]]
    NOELDOC_SINCE("26.02") constexpr auto Error(SourceLocation loc = std::source_location::current()) const& noexcept
        -> const E&
    {
        VIOLET_DEBUG_ASSERT_LOC(this->Err(), "invalid invariant", loc);
        return this->template Get<1L>();
    }

    [[nodiscard]]
    NOELDOC_SINCE("26.02") constexpr auto Error(SourceLocation loc = std::source_location::current()) && noexcept -> E&&
    {
        VIOLET_DEBUG_ASSERT_LOC(this->Err(), "invalid invariant", loc);
        return VIOLET_MOVE(*this).template Get<1L>();
    }

    [[nodiscard]]
    NOELDOC_SINCE("26.02") constexpr auto Error(SourceLocation loc = std::source_location::current()) const&& noexcept
        -> const E&&
    {
        VIOLET_DEBUG_ASSERT_LOC(this->Err(), "invalid invariant", loc);
        return VIOLET_MOVE(*this).template Get<1L>();
    }
};

template<typename T, typename E>
struct Storage<T&, E>: private container_internal::TaggedUnion<std::remove_reference_t<T>*, E> {
    using base = container_internal::TaggedUnion<std::remove_reference_t<T>*, E>;

    constexpr VIOLET_EXPLICIT Storage(std::in_place_index_t<0>, T& ref) noexcept
        : base(std::in_place_index<0>, std::addressof(ref))
    {
    }

    constexpr VIOLET_IMPLICIT Storage(std::in_place_index_t<0>, std::remove_reference_t<T>&&) = delete;

    template<typename... Args>
    constexpr VIOLET_EXPLICIT Storage(std::in_place_index_t<1>, Args&&... args) noexcept(
        std::is_nothrow_constructible_v<E, Args...>)
        : base(std::in_place_index<1>, VIOLET_FWD(Args, args)...)
    {
    }

    [[nodiscard]]
    NOELDOC_SINCE("26.02") constexpr auto Ok() const noexcept -> bool
    {
        return this->template Holds<0L>();
    }

    [[nodiscard]]
    NOELDOC_SINCE("26.02") constexpr auto Err() const noexcept -> bool
    {
        return this->template Holds<1L>();
    }

    [[nodiscard]]
    NOELDOC_SINCE("26.02") constexpr auto Value(SourceLocation loc = std::source_location::current()) const& noexcept
        -> T&
    {
        VIOLET_DEBUG_ASSERT_LOC(this->Ok(), "invalid invariant", loc);
        return *this->template Get<0L>();
    }

    [[nodiscard]]
    NOELDOC_SINCE("26.02") constexpr auto Error(SourceLocation loc = std::source_location::current()) & noexcept -> E&
    {
        VIOLET_DEBUG_ASSERT_LOC(this->Err(), "invalid invariant", loc);
        return this->template Get<1L>();
    }

    [[nodiscard]]
    NOELDOC_SINCE("26.02") constexpr auto Error(SourceLocation loc = std::source_location::current()) const& noexcept
        -> const E&
    {
        VIOLET_DEBUG_ASSERT_LOC(this->Err(), "invalid invariant", loc);
        return this->template Get<1L>();
    }

    [[nodiscard]]
    NOELDOC_SINCE("26.02") constexpr auto Error(SourceLocation loc = std::source_location::current()) && noexcept -> E&&
    {
        VIOLET_DEBUG_ASSERT_LOC(this->Err(), "invalid invariant", loc);
        return VIOLET_MOVE(*this).template Get<1L>();
    }

    [[nodiscard]]
    NOELDOC_SINCE("26.02") constexpr auto Error(SourceLocation loc = std::source_location::current()) const&& noexcept
        -> const E&&
    {
        VIOLET_DEBUG_ASSERT_LOC(this->Err(), "invalid invariant", loc);
        return VIOLET_MOVE(*this).template Get<1L>();
    }
};

template<typename E>
struct Storage<void, E> {
    constexpr VIOLET_IMPLICIT Storage() noexcept = default;
    constexpr VIOLET_EXPLICIT Storage(std::in_place_index_t<0>) noexcept { }

    template<typename... Args>
    constexpr VIOLET_EXPLICIT Storage(std::in_place_index_t<1>, Args&&... args)
        : n_error(new E(VIOLET_FWD(Args, args)...))
    {
    }

    constexpr ~Storage()
    {
        delete this->n_error;
    }

    constexpr Storage(const Storage& other)
        requires std::is_copy_constructible_v<E>
        : n_error(other.n_error != nullptr ? new E(*other.n_error) : nullptr)
    {
    }

    constexpr Storage(Storage&& other) noexcept
        : n_error(std::exchange(other.n_error, nullptr))
    {
    }

    constexpr auto operator=(const Storage& other) -> Storage&
        requires(std::is_copy_constructible_v<E> && std::is_copy_assignable_v<E>)
    {
        if (this == &other) {
            return *this;
        }

        if (this->n_error != nullptr && other.n_error != nullptr) {
            *this->n_error = *other.n_error;
        } else {
            E* copy = other.n_error != nullptr ? new E(*other.n_error) : nullptr;
            delete std::exchange(this->n_error, copy);
        }

        return *this;
    }

    constexpr auto operator=(Storage&& other) noexcept -> Storage&
    {
        if (this != &other) {
            delete std::exchange(this->n_error, std::exchange(other.n_error, nullptr));
        }

        return *this;
    }

    [[nodiscard]]
    NOELDOC_SINCE("26.02") constexpr auto Ok() const noexcept -> bool
    {
        return this->n_error == nullptr;
    }

    [[nodiscard]]
    NOELDOC_SINCE("26.02") constexpr auto Err() const noexcept -> bool
    {
        return this->n_error != nullptr;
    }

    [[nodiscard]]
    NOELDOC_SINCE("26.02") constexpr auto Error(SourceLocation loc = std::source_location::current()) & noexcept -> E&
    {
        VIOLET_DEBUG_ASSERT_LOC(this->Err(), "invalid variant", loc);
        return *this->n_error;
    }

    [[nodiscard]]
    NOELDOC_SINCE("26.02") constexpr auto Error(SourceLocation loc = std::source_location::current()) const& noexcept
        -> const E&
    {
        VIOLET_DEBUG_ASSERT_LOC(this->Err(), "invalid variant", loc);
        return *this->n_error;
    }

    [[nodiscard]]
    NOELDOC_SINCE("26.02") constexpr auto Error(SourceLocation loc = std::source_location::current()) && noexcept -> E&&
    {
        VIOLET_DEBUG_ASSERT_LOC(this->Err(), "invalid variant", loc);
        return VIOLET_MOVE(*this->n_error);
    }

    [[nodiscard]]
    NOELDOC_SINCE("26.02") constexpr auto Error(SourceLocation loc = std::source_location::current()) const&& noexcept
        -> const E&&
    {
        VIOLET_DEBUG_ASSERT_LOC(this->Err(), "invalid variant", loc);
        return VIOLET_MOVE(*this->n_error);
    }

private:
    E* n_error = nullptr; // TODO(@auguwu/Noel): switch to `ptr::NonNull` once stablized
};

template<typename T>
inline constexpr bool is_unexpected_v = false;

#if VIOLET_REQUIRE_STL(202302L) && VIOLET_FEATURE(BACKWARDS_STL_EXPECTED)
template<typename E>
inline constexpr bool is_unexpected_v<std::unexpected<E>> = true;
#endif

template<typename T>
inline constexpr bool is_in_place_index_v = false;

template<std::size_t I>
inline constexpr bool is_in_place_index_v<std::in_place_index_t<I>> = true;

template<typename R>
using map_result_t = std::conditional_t<std::is_lvalue_reference_v<R>, R, std::remove_cvref_t<R>>;

template<typename Self>
using self_value_t = std::remove_cvref_t<Self>::value_type;

template<typename Fun, typename Self>
concept invocable_with_value = (std::is_void_v<self_value_t<Self>> && std::invocable<Fun>)
    || (!std::is_void_v<self_value_t<Self>>
        && requires(Fun&& fun, Self&& self) { std::invoke(VIOLET_FWD(Fun, fun), VIOLET_FWD(Self, self).Value()); });

template<typename T, typename U>
concept values_equality_comparable = !std::is_void_v<T> && !std::is_void_v<U>
    && std::equality_comparable_with<const T&, const std::remove_reference_t<U>&>;

template<typename Fun, typename Self>
    requires invocable_with_value<Fun, Self>
constexpr auto InvokeWithValue(Fun&& fun, Self&& self) -> decltype(auto)
{
    if constexpr (std::is_void_v<self_value_t<Self>>) {
        return std::invoke(VIOLET_FWD(Fun, fun));
    } else {
        return std::invoke(VIOLET_FWD(Fun, fun), VIOLET_FWD(Self, self).Value());
    }
}

template<typename Fun, typename Self>
using value_invoke_result_t = decltype(InvokeWithValue(std::declval<Fun>(), std::declval<Self>()));

template<typename Fun, typename Self>
using error_invoke_result_t = std::invoke_result_t<Fun, decltype(std::declval<Self>().Error())>;

/// Whether a `Result<T, E>` can be built from a `Result<U, F>` whose value is read as `ValueSource`
/// and whose error is read as `ErrorSource`:
/// - `void` converts only from `void`;
/// - an object `T` converts from any non-`void` `U` it can be constructed from, unless `T` can be
///   constructed from the source `Result` itself (`Result<Result<U, F>, E>` wraps instead);
/// - a reference `T&` converts only from another reference `U&` with `U*` convertible to `T*`, so it
///   never binds into the source's own storage.
template<typename T, typename E, typename U, typename Source, typename ValueSource, typename ErrorSource>
concept convertible_result = std::constructible_from<E, ErrorSource>
    && ((std::is_void_v<T> && std::is_void_v<U>)
        || (std::is_object_v<T> && !std::is_void_v<U> && std::constructible_from<T, ValueSource>
            && !std::constructible_from<T, Source>)
        || (std::is_lvalue_reference_v<T> && std::is_lvalue_reference_v<U>
            && std::is_convertible_v<std::remove_reference_t<U>*, std::remove_reference_t<T>*>));

/// Whether the conversion in [`convertible_result`] should be implicit.
template<typename T, typename E, typename ValueSource, typename ErrorSource>
inline constexpr bool implicit_result_conversion_v
    = std::is_convertible_v<ErrorSource, E> && (!std::is_object_v<T> || std::is_convertible_v<ValueSource, T>);

#if VIOLET_FEATURE(BACKWARDS_ABSL_STATUS)
// Converts `error` to a non-OK `absl::Status`. An OK status in the error position is a bug in
/// the `ToAbslStatus` hook (and `absl::StatusOr` would reject it), so it becomes `InternalError`.
template<typename E>
auto IntoAbslStatus(const E& error) -> absl::Status
{
    absl::Status status = ToAbslStatus(error);
    VIOLET_UNLIKELY_IF(status.ok())
    {
        VIOLET_DEBUG_ASSERT(false, "`ToAbslStatus` returned an OK `absl::Status` for an error");
        return absl::InternalError("`ToAbslStatus` returned an OK `absl::Status` for an error");
    }

    return status;
}

/// Converts a non-OK `absl::Status` to `E` through its `FromAbslStatus` hook.
template<typename E>
auto ConvertFromAbslStatus(const absl::Status& status) -> E
{
    using ::violet::FromAbslStatus;
    return FromAbslStatus(std::type_identity<E>{}, status);
}
#endif

} // namespace NOELDOC_HIDE result_internal

#if (VIOLET_REQUIRE_STL(202302L) && VIOLET_FEATURE(BACKWARDS_STL_EXPECTED)) || VIOLET_FEATURE(NOELDOC)
/// Returns **true** if `T` is an instance of `std::expected<T, E>`.
template<typename T>
NOELDOC_SINCE("26.05.07")
constexpr inline bool is_std_expected_v = instanceof_v<std::expected, T>;

static_assert(is_std_expected_v<std::expected<String, Int32>>);
static_assert(!is_std_expected_v<bool>);
#else
/// Always returns **false**: `std::expected` interop needs C++23 and the `BACKWARDS_STL_EXPECTED` feature.
template<typename T>
NOELDOC_SINCE("26.05.07")
constexpr inline bool is_std_expected_v = false;
#endif

/// Concept for detecting nested [`violet::Result`] types.
///
/// **nested_result** determines whether a type `T` is a **nested `Result<Result<U, E>, E>`** for some `U`.
/// This is useful for implementing functions like [`Result::transpose`] where only nested [`Result`]s
/// should be normalized.
///
/// ## Example
/// ```cpp
/// #include <violet/Container/Result.h>
///
/// using inner = violet::Result<int, std::string>;
/// using outer = violet::Result<inner, std::string>;
///
/// static_assert(violet::nested_result<outer, std::string>);
/// static_assert(!violet::nested_result<int, std::string>);
/// ```
///
/// @since 26.02.03
template<typename T, typename E>
concept nested_result = instanceof_v<Result, T> && std::same_as<typename T::error_type, E>;

/// Type trait that detects whether a type `T` is a `Result<..., ...>`.
///
/// ## Example
/// ```cpp
/// #include <violet/Container/Result.h>
/// #include <type_traits>
///
/// static_assert(violet::is_result_v<violet::Result<int, std::string>>);
/// static_assert(!violet::is_result_v<int>);
/// ```
template<typename T>
struct VIOLET_API NOELDOC_SINCE("26.02.03") is_result: std::false_type { };

template<typename T, typename E>
struct VIOLET_API NOELDOC_SINCE("26.02.03") is_result<Result<T, E>>: std::true_type { };

#if VIOLET_REQUIRE_STL(202302L) && VIOLET_FEATURE(BACKWARDS_STL_EXPECTED)
template<typename T, typename E>
struct VIOLET_API NOELDOC_SINCE("26.02.03") is_result<std::expected<T, E>>: std::true_type { };
#endif

template<typename T>
NOELDOC_SINCE("26.02.03")
[[maybe_unused]] static constexpr bool is_result_v = is_result<T>::value;

/// A type-trait to extract the inner value and error types from an [`Result`] type.
///
/// The primary template is intentionally left undefined. It is meant to be specialized
/// on arbitrary result types, mainly used in the `VIOLET_TRY_VOID` macro.
///
/// @tparam T The type from which to extract an inner value and error type.
template<typename T>
struct VIOLET_API NOELDOC_SINCE("26.03.05") result_type;

/// Specialization of [`result_type`] for [`violet::Result`].
template<typename U, typename E>
struct VIOLET_API NOELDOC_SINCE("26.03.05") result_type<Result<U, E>> final {
    using value_type = U;
    using error_type = E;
};

#if (VIOLET_REQUIRE_STL(202302L) && VIOLET_FEATURE(BACKWARDS_STL_EXPECTED)) || VIOLET_FEATURE(NOELDOC)
/// Specialization of [`result_type`] for [`std::expected`].
template<typename U, typename E>
struct VIOLET_API NOELDOC_SINCE("26.05.07") result_type<std::expected<U, E>> final {
    using value_type = U;
    using error_type = E;
};
#endif

/// Convenience alias for accessing the extracted inner value type.
///
/// It is the equivalent to `typename violet::result_type<T>::value_type`.
///
/// @since 26.03.05
/// @tparam T which optional wrapper whose inner type should be extracted.
template<typename T>
using result_value_type_t = result_type<T>::value_type;

/// Convenience alias for accessing the extracted inner error type.
///
/// It is the equivalent to `typename violet::result_type<T>::error_type`.
///
/// @since 26.03.05
/// @tparam T which optional wrapper whose inner type should be extracted.
template<typename T>
using result_error_type_t = result_type<T>::error_type;

/// Marks a value as an error, so it can be converted into a failed [`Result`].
///
/// `Err<E>` is a thin wrapper around `E` with no runtime overhead. It's how you say "this is the error case" when
/// returning or assigning a [`Result<T, E>`], so that an error type which happens to be convertible to `T` (or the
/// other way around) can never be mistaken for a success.
///
/// It is Violet's counterpart to C++23's [`std::unexpected`]. Violet only requires C++20, so `Err`
/// is available everywhere, and with the [Backwards STL feature] on C++23 it converts to
/// and from `std::unexpected` and `std::expected`.
///
/// [Backwards STL feature]: #
///
/// ## Remarks
/// - `Err<E>` never converts to `E`; read the error with [`Err::Error`].
/// - An `Err<F>` converts into an `Err<E>` (and a failed `Result<T, E>`) whenever `E` can be built
///   from `F`, which is what lets [`VIOLET_TRY`] propagate a concrete error such as
///   [`violet::io::Error`] out of a function returning a broader one such as [`violet::anyhow::Error`].
///   The conversion is implicit exactly when `F` converts implicitly to `E`.
/// - `E` must be a complete, cv-unqualified object type that isn't an array, a raw pointer,
///   [`std::in_place_t`], or another `Err`. In particular, `Err("oops")` doesn't compile (it would
///   deduce `Err<const char*>`); write `Err(String("oops"))` instead.
///
/// ## Example
/// ```cpp
/// #include <violet/Container/Result.h>
///
/// using namespace violet;
///
/// auto ParsePort(Str input) -> Result<UInt16, String>
/// {
///     UInt16 port = 0;
///     auto [_, ec] = std::from_chars(input.data(), input.data() + input.size(), port);
///     if (ec != std::errc{ }) {
///         return Err(String("not a valid port number"));
///     }
///
///     return port;
/// }
///
/// auto res = ParsePort("http");
/// VIOLET_ASSERT0(res.Err() && res.Error() == "not a valid port number");
/// ```
///
/// @tparam E the error type
template<typename E>
struct NOELDOC_SINCE("26.02") Err final {
    static_assert(
        std::is_object_v<E>, "`Err<E>` requires `E` to be an object type (not `void`, a reference, or a function)");

    static_assert(!std::is_array_v<E>, "`Err<E>` must not wrap an array type");
    static_assert(!std::is_const_v<E> && !std::is_volatile_v<E>, "`Err<E>` must not be cv-qualified");
    static_assert(!std::is_pointer_v<E>, "`Err<E>` must not wrap a raw pointer; wrap an owning or value type instead");
    static_assert(std::is_move_constructible_v<E> || std::is_copy_constructible_v<E>,
        "`Err<E>` requires `E` to be movable or copyable");

    static_assert(!instanceof_v<violet::Err, E>, "`Err<Err<E>>` is ill-formed");
    static_assert(!std::same_as<E, std::in_place_t>, "`Err<E>` must not wrap `std::in_place_t`");

#if VIOLET_REQUIRE_STL(202302L) && VIOLET_FEATURE(BACKWARDS_STL_EXPECTED)
    static_assert(!std::same_as<E, std::unexpect_t>, "`Err<E>` must not wrap `std::unexpect_t`");
    static_assert(!result_internal::is_unexpected_v<E>, "`Err<std::unexpected<E>>` is ill-formed; use `Err<E>`");
#endif

    /// The wrapped error type.
    using error_type = E;

    VIOLET_DISALLOW_CONSTEXPR_CONSTRUCTOR(Err);

    /// Wraps `error`, copying or moving it into place.
    ///
    /// Also accepts anything `E` can be built from, so `Err<String>("oops")` builds the `String`
    /// directly from the literal.
    ///
    /// @param error the error to wrap
    template<typename F = E>
        requires(!std::same_as<std::remove_cvref_t<F>, Err> && !instanceof_v<violet::Err, std::remove_cvref_t<F>>
            && !result_internal::is_unexpected_v<std::remove_cvref_t<F>>
            && !std::same_as<std::remove_cvref_t<F>, std::in_place_t> && std::constructible_from<E, F &&>)
    constexpr VIOLET_EXPLICIT Err(F&& error) noexcept(std::is_nothrow_constructible_v<E, F&&>)
        : n_value(VIOLET_FWD(F, error))
    {
    }

    /// Constructs the error in place from two or more arguments.
    ///
    /// ## Example
    /// ```cpp
    /// auto err = violet::Err<violet::experimental::Pair<Int32, String>>(404, String("not found"));
    /// ```
    ///
    /// @param args arguments forwarded to `E`'s constructor
    template<typename... Args>
        requires(sizeof...(Args) >= 2 && std::constructible_from<E, Args && ...>)
    constexpr VIOLET_EXPLICIT Err(Args&&... args) noexcept(std::is_nothrow_constructible_v<E, Args&&...>)
        : n_value(VIOLET_FWD(Args, args)...)
    {
    }

    /// Converts an `Err<F>` into an `Err<E>` by copying its error.
    ///
    /// The C++ counterpart of Rust's [`From`]/[`Into`] blanket implementations for error propagation.
    /// Implicit when `F` converts implicitly to `E`.
    ///
    /// [`From`]: https://doc.rust-lang.org/std/convert/trait.From.html
    /// [`Into`]: https://doc.rust-lang.org/std/convert/trait.Into.html
    ///
    /// @param other the error to convert
    template<typename F>
        requires(!std::same_as<F, E> && std::constructible_from<E, const F&>)
    constexpr VIOLET_EXPLICIT(!std::convertible_to<const F&, E>)
        Err(const Err<F>& other) noexcept(std::is_nothrow_constructible_v<E, const F&>)
        : n_value(other.Error())
    {
    }

    /// Converts an `Err<F>` into an `Err<E>` by moving its error.
    ///
    /// ## Example
    /// ```cpp
    /// auto Load(PathRef path) -> violet::Result<Config, violet::anyhow::Error>
    /// {
    ///     // `VIOLET_TRY` returns `Err<io::Error>`, which converts into `Err<anyhow::Error>`.
    ///     VIOLET_TRY(const auto text, violet::filesystem::ReadToString(path));
    ///     return Config::Parse(text);
    /// }
    /// ```
    ///
    /// @param other the error to convert; left in a moved-from state
    template<typename F>
        requires(!std::same_as<F, E> && std::constructible_from<E, F &&>)
    constexpr VIOLET_EXPLICIT(!std::convertible_to<F&&, E>)
        Err(Err<F>&& other) noexcept(std::is_nothrow_constructible_v<E, F&&>)
        : n_value(VIOLET_MOVE(other).Error())
    {
    }

#if VIOLET_REQUIRE_STL(202302L) && VIOLET_FEATURE(BACKWARDS_STL_EXPECTED)
    /// Converts a [`std::unexpected<F>`] into an `Err<E>` by copying its error.
    ///
    /// ## Remarks
    /// Only available on C++23 with the [Backwards STL feature] enabled.
    ///
    /// [Backwards STL feature]: #
    ///
    /// @param other the `std::unexpected` to convert
    template<typename F>
        requires std::constructible_from<E, const F&>
    NOELDOC_SINCE("26.05.07")
    constexpr VIOLET_EXPLICIT(!std::convertible_to<const F&, E>)
        Err(const std::unexpected<F>& other) noexcept(std::is_nothrow_constructible_v<E, const F&>)
        : n_value(other.error())
    {
    }

    /// Converts a [`std::unexpected<F>`] into an `Err<E>` by moving its error.
    ///
    /// ## Remarks
    /// Only available on C++23 with the [Backwards STL feature] enabled.
    ///
    /// [Backwards STL feature]: #
    ///
    /// @param other the `std::unexpected` to convert; left in a moved-from state
    template<typename F>
        requires std::constructible_from<E, F&&>
    NOELDOC_SINCE("26.05.07")
    constexpr VIOLET_EXPLICIT(!std::convertible_to<F&&, E>)
        Err(std::unexpected<F>&& other) noexcept(std::is_nothrow_constructible_v<E, F&&>)
        : n_value(VIOLET_MOVE(other).error())
    {
    }
#endif

    /// Returns a reference to the wrapped error.
    [[nodiscard]]
    constexpr auto Error() & noexcept VIOLET_LIFETIMEBOUND -> E&
    {
        return this->n_value;
    }

    /// Returns a const reference to the wrapped error.
    [[nodiscard]]
    constexpr auto Error() const& noexcept VIOLET_LIFETIMEBOUND -> const E&
    {
        return this->n_value;
    }

    /// Moves the wrapped error out.
    [[nodiscard]]
    constexpr auto Error() && noexcept VIOLET_LIFETIMEBOUND -> E&&
    {
        return VIOLET_MOVE(this->n_value);
    }

    /// Returns the wrapped error as a const rvalue.
    [[nodiscard]]
    constexpr auto Error() const&& noexcept VIOLET_LIFETIMEBOUND -> const E&&
    {
        return VIOLET_MOVE(this->n_value);
    }

#if VIOLET_REQUIRE_STL(202302L) && VIOLET_FEATURE(BACKWARDS_STL_EXPECTED)
    /// Converts into a [`std::unexpected<F>`] holding a copy of the error.
    ///
    /// ## Remarks
    /// Only available on C++23 with the [Backwards STL feature] enabled.
    ///
    /// [Backwards STL feature]: #
    template<typename F>
        requires std::constructible_from<F, const E&>
    constexpr VIOLET_EXPLICIT(!std::convertible_to<const E&, F>) operator std::unexpected<F>() const& noexcept(
        std::is_nothrow_constructible_v<F, const E&>)
    {
        return std::unexpected<F>(this->n_value);
    }

    /// Converts into a [`std::unexpected<F>`] by moving the error.
    template<typename F>
        requires std::constructible_from<F, E&&>
    constexpr VIOLET_EXPLICIT(!std::convertible_to<E&&, F>) operator std::unexpected<F>() && noexcept(
        std::is_nothrow_constructible_v<F, E&&>)
    {
        return std::unexpected<F>(VIOLET_MOVE(this->n_value));
    }

    /// Converts into a failed [`std::expected<T, F>`] holding a copy of the error, so that
    /// `return violet::Err(...);` works in a function returning `std::expected`.
    ///
    /// ## Remarks
    /// Only available on C++23 with the [Backwards STL feature] enabled.
    ///
    /// [Backwards STL feature]: #
    ///
    /// ## Example
    /// ```cpp
    /// auto Open(PathRef path) -> std::expected<File, String>
    /// {
    ///     if (path.Empty()) {
    ///         return violet::Err(String("empty path"));
    ///     }
    ///
    ///     // ...
    /// }
    /// ```
    template<typename T, typename F>
        requires std::constructible_from<F, const E&>
    constexpr VIOLET_EXPLICIT(!std::convertible_to<const E&, F>) operator std::expected<T, F>() const& noexcept(
        std::is_nothrow_constructible_v<F, const E&>)
    {
        return std::expected<T, F>(std::unexpect, this->n_value);
    }

    /// Converts into a failed [`std::expected<T, F>`] by moving the error.
    template<typename T, typename F>
        requires std::constructible_from<F, E&&>
    constexpr VIOLET_EXPLICIT(!std::convertible_to<E&&, F>) operator std::expected<T, F>() && noexcept(
        std::is_nothrow_constructible_v<F, E&&>)
    {
        return std::expected<T, F>(std::unexpect, VIOLET_MOVE(this->n_value));
    }
#endif

private:
    VIOLET_NO_UNIQUE_ADDRESS E n_value;
};

/// Deduces `Err<E>` from the argument's decayed type, so `Err(String("oops"))` is an `Err<String>`.
template<typename E>
Err(E) -> Err<E>;

#if VIOLET_REQUIRE_STL(202302L) && VIOLET_FEATURE(BACKWARDS_STL_EXPECTED)
/// Deduces `Err<E>` from a [`std::unexpected<E>`], so `Err(std::unexpected(e))` unwraps it.
///
/// ## Remarks
/// Only available on C++23 with the [Backwards STL feature] enabled.
///
/// [Backwards STL feature]: #
template<typename E>
Err(std::unexpected<E>) -> Err<E>;
#endif

/// Marks a value as a success, so it can be converted into a successful [`Result`].
///
/// `Ok<T>` is a thin wrapper around a `T` with no runtime overhead. It's the counterpart of
/// [`Err`]: `return Ok(value);` reads as the success case in the same way `return Err(error);`
/// reads as the failure case.
///
/// Using it is optional, since [`Result<T, E>`] already converts from a plain `T`. It's useful in
/// generic code, and wherever spelling out which side you mean makes the code clearer.
///
/// ## Remarks
/// - `Ok<T>` never converts to `T`; read the value with [`Ok::Value`].
/// - An `Ok<U>` converts into an `Ok<T>` (and a successful `Result<T, E>`) whenever `T` can be
///   built from `U`. The conversion is implicit exactly when `U` converts implicitly to `T`.
/// - `T` must be a complete object type that isn't an array, [`std::in_place_t`], or another `Ok`.
///   Arrays decay when deduced, so `Ok("text")` is an `Ok<const char*>`.
///
/// ## Example
/// ```cpp
/// #include <violet/Container/Result.h>
///
/// using namespace violet;
///
/// auto Divide(Int32 lhs, Int32 rhs) -> Result<Int32, String>
/// {
///     if (rhs == 0) {
///         return Err(String("division by zero"));
///     }
///
///     return Ok(lhs / rhs);
/// }
///
/// auto res = Divide(10, 2);
/// VIOLET_ASSERT0(res.Ok() && res.Value() == 5);
/// ```
///
/// @tparam T the value type
template<typename T>
struct NOELDOC_SINCE("26.02") Ok final {
    static_assert(
        std::is_object_v<T>, "`Ok<T>` requires `T` to be an object type (not `void`, a reference, or a function)");
    static_assert(!std::is_array_v<T>, "`Ok<T>` must not wrap an array type");
    static_assert(std::is_destructible_v<T>, "`Ok<T>` requires `T` to be destructible");
    static_assert(std::is_move_constructible_v<T> || std::is_copy_constructible_v<T>,
        "`Ok<T>` requires `T` to be movable or copyable");
    static_assert(!instanceof_v<violet::Ok, T>, "`Ok<Ok<T>>` is ill-formed");
    static_assert(!std::same_as<T, std::in_place_t>, "`Ok<T>` must not wrap `std::in_place_t`");

    /// The wrapped value type.
    using value_type = T;

    NOELDOC_SINCE("26.05.01")
    VIOLET_DISALLOW_CONSTEXPR_CONSTRUCTOR(Ok);

    /// Wraps `value`, copying or moving it into place.
    ///
    /// Also accepts anything `T` can be built from, so `Ok<String>("hi")` builds the `String`
    /// directly from the literal.
    ///
    /// @param value the value to wrap
    template<typename U = T>
        requires(!std::same_as<std::remove_cvref_t<U>, Ok> && !instanceof_v<violet::Ok, std::remove_cvref_t<U>>
            && !std::same_as<std::remove_cvref_t<U>, std::in_place_t> && std::constructible_from<T, U &&>)
    NOELDOC_SINCE("26.05.01")
    constexpr VIOLET_EXPLICIT Ok(U&& value) noexcept(std::is_nothrow_constructible_v<T, U&&>)
        : n_value(VIOLET_FWD(U, value))
    {
    }

    /// Constructs the value in place from two or more arguments.
    ///
    /// ## Example
    /// ```cpp
    /// auto ok = violet::Ok<std::pair<String, Int32>>(String("answer"), 42);
    /// ```
    ///
    /// @param args arguments forwarded to `T`'s constructor
    template<typename... Args>
        requires(sizeof...(Args) >= 2 && std::constructible_from<T, Args && ...>)
    NOELDOC_SINCE("26.05.01")
    constexpr VIOLET_EXPLICIT Ok(Args&&... args) noexcept(std::is_nothrow_constructible_v<T, Args&&...>)
        : n_value(VIOLET_FWD(Args, args)...)
    {
    }

    /// Converts an `Ok<U>` into an `Ok<T>` by copying its value.
    ///
    /// Implicit when `U` converts implicitly to `T`.
    ///
    /// @param other the value to convert
    template<typename U>
        requires(!std::same_as<U, T> && std::constructible_from<T, const U&>)
    NOELDOC_SINCE("current")
    constexpr VIOLET_EXPLICIT(!std::convertible_to<const U&, T>)
        Ok(const Ok<U>& other) noexcept(std::is_nothrow_constructible_v<T, const U&>)
        : n_value(other.Value())
    {
    }

    /// Converts an `Ok<U>` into an `Ok<T>` by moving its value.
    ///
    /// ## Example
    /// ```cpp
    /// violet::Ok<Int32> small(42);
    /// violet::Ok<Int64> wide = VIOLET_MOVE(small);
    /// ```
    ///
    /// @param other the value to convert; left in a moved-from state
    template<typename U>
        requires(!std::same_as<U, T> && std::constructible_from<T, U &&>)
    NOELDOC_SINCE("26.05.01")
    constexpr VIOLET_EXPLICIT(!std::convertible_to<U&&, T>)
        Ok(Ok<U>&& other) noexcept(std::is_nothrow_constructible_v<T, U&&>)
        : n_value(VIOLET_MOVE(other).Value())
    {
    }

    /// Returns a reference to the wrapped value.
    NOELDOC_SINCE("current")
    [[nodiscard]]
    constexpr auto Value() & noexcept VIOLET_LIFETIMEBOUND -> T&
    {
        return this->n_value;
    }

    /// Returns a const reference to the wrapped value.
    NOELDOC_SINCE("current")
    [[nodiscard]]
    constexpr auto Value() const& noexcept VIOLET_LIFETIMEBOUND -> const T&
    {
        return this->n_value;
    }

    /// Moves the wrapped value out.
    NOELDOC_SINCE("current")
    [[nodiscard]]
    constexpr auto Value() && noexcept VIOLET_LIFETIMEBOUND -> T&&
    {
        return VIOLET_MOVE(this->n_value);
    }

    /// Returns the wrapped value as a const rvalue.
    NOELDOC_SINCE("current")
    [[nodiscard]]
    constexpr auto Value() const&& noexcept VIOLET_LIFETIMEBOUND -> const T&&
    {
        return VIOLET_MOVE(this->n_value);
    }

#if VIOLET_REQUIRE_STL(202302L) && VIOLET_FEATURE(BACKWARDS_STL_EXPECTED)
    /// Converts into a successful [`std::expected<U, E>`] holding a copy of the value, so that
    /// `return violet::Ok(...);` works in a function returning `std::expected`.
    ///
    /// ## Remarks
    /// Only available on C++23 with the [Backwards STL feature] enabled.
    ///
    /// [Backwards STL feature]: #
    ///
    /// ## Example
    /// ```cpp
    /// auto Half(Int32 value) -> std::expected<Int32, String>
    /// {
    ///     return violet::Ok(value / 2);
    /// }
    /// ```
    template<typename U, typename E>
        requires std::constructible_from<U, const T&>
    NOELDOC_SINCE("26.05.01")
    constexpr VIOLET_EXPLICIT(!std::convertible_to<const T&, U>) operator std::expected<U, E>() const& noexcept(
        std::is_nothrow_constructible_v<U, const T&>)
    {
        return std::expected<U, E>(std::in_place, this->n_value);
    }

    /// Converts into a successful [`std::expected<U, E>`] by moving the value.
    template<typename U, typename E>
        requires std::constructible_from<U, T&&>
    NOELDOC_SINCE("current")
    constexpr VIOLET_EXPLICIT(!std::convertible_to<T&&, U>) operator std::expected<U, E>() && noexcept(
        std::is_nothrow_constructible_v<U, T&&>)
    {
        return std::expected<U, E>(std::in_place, VIOLET_MOVE(this->n_value));
    }
#endif

private:
    VIOLET_NO_UNIQUE_ADDRESS T n_value;
};

/// Deduces `Ok<T>` from the argument's decayed type, so `Ok(42)` is an `Ok<Int32>` and
/// `Ok("text")` is an `Ok<const char*>`.
template<typename T>
NOELDOC_SINCE("26.05.01")
Ok(T) -> Ok<T>;

/// Either a successful value of type `T` or an error of type `E`, the counterpart of Rust's
/// [`std::result::Result`] and C++23's [`std::expected`].
///
/// A `Result` is how a Violet function says it can fail without throwing. Callers have to look
/// at it (the type is `[[nodiscard]]`) and then either use the value, handle the error, or float
/// the error up with [`VIOLET_TRY`].
///
/// `T` can be:
/// - an object type, stored inline next to `E`;
/// - `void`, for operations that succeed with no value (`Result<void, E>` is a single pointer that
///   is null on success);
/// - an lvalue reference `U&`, which refers to an object owned elsewhere. Assigning rebinds,
///   constness is shallow, and moving a `Result<U&, E>` never moves the referent, the same rules
///   as `std::optional<U&>`.
///
/// [`std::result::Result`]: https://doc.rust-lang.org/std/result/enum.Result.html
///
/// ## Remarks
/// - Build a success from a plain value (`return value;`) or with [`Ok`], and a failure with
///   [`Err`]. An `E` is never implicitly treated as an error, so a `Result<String, String>` can't
///   mix the two up.
/// - [`Result::Value`] and [`Result::Error`] check the active side with a debug assertion only;
///   in release builds, reading the wrong side is undefined behavior. Use [`Result::Unwrap`] or
///   [`Result::Expect`] when you want a guaranteed panic instead.
/// - Copy, move, and destruction are trivial whenever `T` and `E` are, so `Result<int, int>` is
///   trivially copyable and passed in registers.
///
/// ## Example
/// ```cpp
/// #include <violet/Container/Result.h>
///
/// using namespace violet;
///
/// auto ParsePort(Str input) -> Result<UInt16, String>
/// {
///     UInt16 port = 0;
///     auto [_, ec] = std::from_chars(input.data(), input.data() + input.size(), port);
///     if (ec != std::errc{ }) {
///         return Err(String("not a valid port number"));
///     }
///
///     return port;
/// }
///
/// auto Listen(Str input) -> Result<void, String>
/// {
///     UInt16 port = VIOLET_TRY(ParsePort(input));
///     println("listening on port {}", port);
///
///     return { };
/// }
///
/// auto doubled = ParsePort("8080").Map([](UInt16 port) { return port * 2; });
/// VIOLET_ASSERT0(doubled == Ok(16160));
/// ```
///
/// @tparam T the value type: an object type, `void`, or an lvalue reference
/// @tparam E the error type
template<typename T, typename E>
struct [[nodiscard("check error state before discarding")]] NOELDOC_SINCE("26.02") Result
    : result_internal::Storage<T, E> {
    static_assert(!std::is_rvalue_reference_v<T>, "`Result<T&&, E>` is ill-formed");
    static_assert(std::is_object_v<T> || std::is_void_v<T> || std::is_lvalue_reference_v<T>,
        "`Result<T, E>` requires `T` to be an object type, `void`, or an lvalue reference");

    static_assert(!std::is_array_v<std::remove_reference_t<T>>, "`Result<T, E>` must not wrap an array type");
    static_assert(
        !instanceof_v<violet::Ok, std::remove_cvref_t<T>> && !instanceof_v<violet::Err, std::remove_cvref_t<T>>,
        "`Result<Ok<T>, E>` and `Result<Err<E>, E>` are ill-formed");

    static_assert(!std::is_object_v<T>
            || (std::is_destructible_v<T> && (std::is_move_constructible_v<T> || std::is_copy_constructible_v<T>)),
        "`Result<T, E>` requires `T` to be destructible and movable or copyable");

    static_assert(std::is_object_v<E>, "`Result<T, E>` requires `E` to be an object type");
    static_assert(!std::is_array_v<E>, "`Result<T, E>` must not wrap an array error type");
    static_assert(
        !std::is_const_v<E> && !std::is_volatile_v<E>, "`Result<T, E>` must not have a cv-qualified error type");

    static_assert(std::is_destructible_v<E> && (std::is_move_constructible_v<E> || std::is_copy_constructible_v<E>),
        "`Result<T, E>` requires `E` to be destructible and movable or copyable");

    static_assert(!instanceof_v<violet::Ok, E> && !instanceof_v<violet::Err, E>,
        "`Result<T, Ok<E>>` and `Result<T, Err<E>>` are ill-formed");

private:
    static constexpr bool kIsVoid = std::is_void_v<T>;
    static constexpr bool kIsReference = std::is_lvalue_reference_v<T>;

    using storage_type = result_internal::Storage<T, E>;

public:
    /// The value type. For `Result<U&, E>` this is `U` (keeping any `const`).
    using value_type = std::remove_reference_t<T>;

    /// The error type.
    using error_type = E;

    /// What [`Result::Unwrap`] and its relatives return: `T` by value, `U&` for
    /// `Result<U&, E>`, and `void` for `Result<void, E>`.
    using unwrap_type = std::conditional_t<kIsReference, T, value_type>;

    /// Constructs a successful `Result<void, E>`.
    ///
    /// ## Example
    /// ```cpp
    /// auto Flush() -> violet::Result<void, String>
    /// {
    ///     return { };
    /// }
    /// ```
    constexpr VIOLET_IMPLICIT Result() noexcept
        requires kIsVoid
    = default;

    /// Constructs a successful `Result` holding `value`, copying or moving it into place.
    ///
    /// Implicit when `U` converts implicitly to `T`, so `return value;` works in a function
    /// returning `Result<T, E>`.
    ///
    /// @param value the value to hold
    template<typename U = value_type>
        requires(!kIsVoid && !kIsReference && !std::same_as<std::remove_cvref_t<U>, Result>
            && !instanceof_v<violet::Ok, std::remove_cvref_t<U>> && !instanceof_v<violet::Err, std::remove_cvref_t<U>>
            && !result_internal::is_in_place_index_v<std::remove_cvref_t<U>>
            && !is_std_expected_v<std::remove_cvref_t<U>> && !result_internal::is_unexpected_v<std::remove_cvref_t<U>>
            && std::constructible_from<T, U &&>)
    constexpr VIOLET_EXPLICIT(!std::convertible_to<U&&, T>)
        Result(U&& value) noexcept(std::is_nothrow_constructible_v<T, U&&>)
        : storage_type(std::in_place_index<0>, VIOLET_FWD(U, value))
    {
    }

    /// Constructs a successful `Result<U&, E>` that refers to `ref`.
    ///
    /// ## Example
    /// ```cpp
    /// auto Find(std::map<String, Widget>& widgets, Str name) -> violet::Result<Widget&, String>
    /// {
    ///     if (auto it = widgets.find(name); it != widgets.end()) {
    ///         return it->second;
    ///     }
    ///
    ///     return violet::Err(String("no such widget"));
    /// }
    /// ```
    ///
    /// @param ref the object to refer to; it must outlive every use of this `Result`
    template<typename U>
        requires(kIsReference && std::is_convertible_v<U*, value_type*>)
    constexpr VIOLET_IMPLICIT Result(U& ref) noexcept
        : storage_type(std::in_place_index<0>, static_cast<value_type&>(ref))
    {
    }

    /// Binding a `Result<U&, E>` to a temporary is rejected, since it would dangle.
    template<typename U>
        requires(kIsReference && !std::is_lvalue_reference_v<U>
                    && std::is_convertible_v<std::remove_reference_t<U>*, value_type*>)
    constexpr Result(U&&) = delete;

    /// Constructs a successful `Result` from an [`Ok<U>`], copying its value.
    ///
    /// @param ok the value to convert
    template<typename U>
        requires(!kIsVoid && !kIsReference && std::constructible_from<T, const U&>)
    constexpr VIOLET_EXPLICIT(!std::convertible_to<const U&, T>)
        Result(const violet::Ok<U>& ok) noexcept(std::is_nothrow_constructible_v<T, const U&>)
        : storage_type(std::in_place_index<0>, ok.Value())
    {
    }

    /// Constructs a successful `Result` from an [`Ok<U>`], moving its value.
    ///
    /// @param ok the value to convert; left in a moved-from state
    template<typename U>
        requires(!kIsVoid && !kIsReference && std::constructible_from<T, U &&>)
    constexpr VIOLET_EXPLICIT(!std::convertible_to<U&&, T>)
        Result(violet::Ok<U>&& ok) noexcept(std::is_nothrow_constructible_v<T, U&&>)
        : storage_type(std::in_place_index<0>, VIOLET_MOVE(ok).Value())
    {
    }

    /// Constructs a failed `Result` from an [`Err<F>`], copying its error.
    ///
    /// Implicit when `F` converts implicitly to `E`, which is what lets [`VIOLET_TRY`] return a
    /// narrower error from a function with a broader error type.
    ///
    /// @param err the error to convert
    template<typename F>
        requires std::constructible_from<E, const F&>
    constexpr VIOLET_EXPLICIT(!std::convertible_to<const F&, E>)
        Result(const violet::Err<F>& err) noexcept(std::is_nothrow_constructible_v<E, const F&>)
        : storage_type(std::in_place_index<1>, err.Error())
    {
    }

    /// Constructs a failed `Result` from an [`Err<F>`], moving its error.
    ///
    /// @param err the error to convert; left in a moved-from state
    template<typename F>
        requires std::constructible_from<E, F&&>
    constexpr VIOLET_EXPLICIT(!std::convertible_to<F&&, E>)
        Result(violet::Err<F>&& err) noexcept(std::is_nothrow_constructible_v<E, F&&>)
        : storage_type(std::in_place_index<1>, VIOLET_MOVE(err).Error())
    {
    }

    /// Converts a `Result<U, F>` into a `Result<T, E>`, copying its value or error.
    ///
    /// Available when `T` can be built from `U` and `E` from `F`; implicit when both conversions
    /// are. A `Result<void, F>` converts only to a `Result<void, E>`, and a `Result<U&, F>` only to
    /// a `Result<T&, E>` whose `T` is `U` or one of its bases.
    ///
    /// ## Remarks
    /// When `T` can itself be built from a `Result<U, F>` (for example `Result<Result<U, F>, E>`),
    /// this constructor steps aside and the source is stored as the value instead.
    ///
    /// ## Example
    /// ```cpp
    /// auto ReadConfig(PathRef path) -> violet::Result<String, violet::io::experimental::Error>
    /// {
    ///     // `io::ReadToString` returns `Result<String, io::Error>`; `io::experimental::Error`
    ///     // can be built from an `io::Error`, so the result converts as it is returned.
    ///     return violet::io::ReadToString(path);
    /// }
    /// ```
    ///
    /// @param other the `Result` to convert
    template<typename U, typename F>
        requires(!std::same_as<Result<U, F>, Result>
            && result_internal::convertible_result<T, E, U, const Result<U, F>&, std::add_lvalue_reference_t<const U>,
                const F&>)
    NOELDOC_SINCE("current")
    constexpr VIOLET_EXPLICIT(
        (!result_internal::implicit_result_conversion_v<T, E, std::add_lvalue_reference_t<const U>, const F&>))
        Result(const Result<U, F>& other)
        : storage_type(convertFrom(other))
    {
    }

    /// Converts a `Result<U, F>` into a `Result<T, E>`, moving its value or error.
    ///
    /// @param other the `Result` to convert; its value or error is left in a moved-from state
    template<typename U, typename F>
        requires(!std::same_as<Result<U, F>, Result>
            && result_internal::convertible_result<T, E, U, Result<U, F> &&, std::add_rvalue_reference_t<U>, F &&>)
    NOELDOC_SINCE("current")
    constexpr VIOLET_EXPLICIT(
        (!result_internal::implicit_result_conversion_v<T, E, std::add_rvalue_reference_t<U>, F&&>))
        Result(Result<U, F>&& other)
        : storage_type(convertFrom(VIOLET_MOVE(other)))
    {
    }

    /// Constructs a successful `Result` whose value is built in place from `args`.
    ///
    /// For `Result<void, E>` this takes no arguments; for `Result<U&, E>` it takes the lvalue to
    /// refer to.
    ///
    /// ## Example
    /// ```cpp
    /// violet::Result<std::vector<int>, String> res(std::in_place_index<0>, 3, 7); // { 7, 7, 7 }
    /// ```
    ///
    /// @param args arguments forwarded to `T`'s constructor
    template<typename... Args>
        requires((kIsVoid && sizeof...(Args) == 0) || (!kIsVoid && std::constructible_from<T, Args && ...>))
    constexpr VIOLET_EXPLICIT Result(std::in_place_index_t<0>, Args&&... args) noexcept(
        kIsVoid || std::is_nothrow_constructible_v<T, Args&&...>)
        : storage_type(std::in_place_index<0>, VIOLET_FWD(Args, args)...)
    {
    }

    /// Constructs a failed `Result` whose error is built in place from `args`.
    ///
    /// @param args arguments forwarded to `E`'s constructor
    template<typename... Args>
        requires std::constructible_from<E, Args&&...>
    constexpr VIOLET_EXPLICIT Result(std::in_place_index_t<1>, Args&&... args) noexcept(
        !kIsVoid && std::is_nothrow_constructible_v<E, Args&&...>)
        : storage_type(std::in_place_index<1>, VIOLET_FWD(Args, args)...)
    {
    }

    constexpr Result(const Result&) = default;
    constexpr Result(Result&&) = default;
    constexpr auto operator=(const Result&) -> Result& = default;
    constexpr auto operator=(Result&&) -> Result& = default;
    constexpr ~Result() = default;

#if VIOLET_REQUIRE_STL(202302L) && VIOLET_FEATURE(BACKWARDS_STL_EXPECTED)
    /// Converts a [`std::expected<U, F>`] into a `Result<T, E>`, copying its value or error.
    ///
    /// ## Remarks
    /// Only available on C++23 with the [Backwards STL feature] enabled.
    ///
    /// [Backwards STL feature]: #
    ///
    /// @param other the `std::expected` to convert
    template<typename U, typename F>
        requires(
            !kIsVoid && !kIsReference && std::constructible_from<T, const U&> && std::constructible_from<E, const F&>)
    NOELDOC_SINCE("26.05.07")
    constexpr VIOLET_EXPLICIT(!std::convertible_to<const U&, T> || !std::convertible_to<const F&, E>)
        Result(const std::expected<U, F>& other)
        : storage_type(other.has_value() ? storage_type(std::in_place_index<0>, *other)
                                         : storage_type(std::in_place_index<1>, other.error()))
    {
    }

    /// Converts a [`std::expected<U, F>`] into a `Result<T, E>`, moving its value or error.
    template<typename U, typename F>
        requires(!kIsVoid && !kIsReference && std::constructible_from<T, U &&> && std::constructible_from<E, F &&>)
    NOELDOC_SINCE("26.05.07")
    constexpr VIOLET_EXPLICIT(!std::convertible_to<U&&, T> || !std::convertible_to<F&&, E>)
        Result(std::expected<U, F>&& other)
        : storage_type(other.has_value() ? storage_type(std::in_place_index<0>, *VIOLET_MOVE(other))
                                         : storage_type(std::in_place_index<1>, VIOLET_MOVE(other).error()))
    {
    }

    /// Converts a [`std::expected<void, F>`] into a `Result<void, E>`.
    template<typename F>
        requires(kIsVoid && std::constructible_from<E, const F&>)
    NOELDOC_SINCE("26.05.07")
    constexpr VIOLET_EXPLICIT(!std::convertible_to<const F&, E>) Result(const std::expected<void, F>& other)
        : storage_type(other.has_value() ? storage_type{} : storage_type(std::in_place_index<1>, other.error()))
    {
    }

    /// Converts a [`std::expected<void, F>`] into a `Result<void, E>`, moving its error.
    template<typename F>
        requires(kIsVoid && std::constructible_from<E, F &&>)
    NOELDOC_SINCE("26.05.07")
    constexpr VIOLET_EXPLICIT(!std::convertible_to<F&&, E>) Result(std::expected<void, F>&& other)
        : storage_type(
              other.has_value() ? storage_type{} : storage_type(std::in_place_index<1>, VIOLET_MOVE(other).error()))
    {
    }
#endif

#if VIOLET_FEATURE(BACKWARDS_ABSL_STATUS)
    /// Converts an [`absl::StatusOr<U>`] into a `Result<T, E>`, copying its value or converting
    /// its status with `FromAbslStatus`.
    ///
    /// ## Remarks
    /// Only available when the `BACKWARDS_STL_ABSL_STATUS` feature is enabled, and when `E`
    /// satisfies [`absl_status_convertible`].
    ///
    /// ## Example
    /// ```cpp
    /// absl::StatusOr<int> parsed = ParseInt("42");
    ///
    /// violet::Result<int, absl::Status> res = parsed;
    /// VIOLET_ASSERT0(res == violet::Ok(42));
    /// ```
    ///
    /// @param other the `absl::StatusOr` to convert
    template<typename U>
        requires(!kIsVoid && !kIsReference && std::constructible_from<T, const U&> && absl_status_convertible<E>)
    NOELDOC_SINCE("current")
    VIOLET_EXPLICIT(!std::convertible_to<const U&, T>) Result(const absl::StatusOr<U>& other)
        : storage_type(other.ok()
                  ? storage_type(std::in_place_index<0>, *other)
                  : storage_type(std::in_place_index<1>, result_internal::ConvertFromAbslStatus<E>(other.status())))
    {
    }

    /// See [`Result::Result(const absl::StatusOr<U>&)`]; the value is moved.
    template<typename U>
        requires(!kIsVoid && !kIsReference && std::constructible_from<T, U &&> && absl_status_convertible<E>)
    NOELDOC_SINCE("current")
    VIOLET_EXPLICIT(!std::convertible_to<U&&, T>) Result(absl::StatusOr<U>&& other)
        : storage_type(other.ok()
                  ? storage_type(std::in_place_index<0>, *VIOLET_MOVE(other))
                  : storage_type(std::in_place_index<1>, result_internal::ConvertFromAbslStatus<E>(other.status())))
    {
    }

    /// Converts an [`absl::Status`] into a `Result<void, E>`: an OK status becomes `Ok`, anything
    /// else becomes `Err`.
    ///
    /// Only `Result<void, E>` has this constructor. A non-`void` `Result` would have no value to
    /// hold for an OK status; build its error explicitly with `violet::Err(status)`.
    ///
    /// ## Example
    /// ```cpp
    /// auto Save(const Config& config) -> violet::Result<void, violet::io::experimental::Error>
    /// {
    ///     return WriteProto(config); // returns `absl::Status`
    /// }
    /// ```
    ///
    /// @param status the status to convert
    NOELDOC_SINCE("current")
    VIOLET_IMPLICIT Result(const absl::Status& status)
        requires(kIsVoid && absl_status_convertible<E>)
        : storage_type(status.ok()
                  ? storage_type()
                  : storage_type(std::in_place_index<1>, result_internal::ConvertFromAbslStatus<E>(status)))
    {
    }

    /// Converts an `Err<absl::Status>` into a failed `Result<T, E>` through `FromAbslStatus`, for
    /// error types that can't be built from an `absl::Status` directly.
    ///
    /// This is what lets [`VIOLET_TRY`] on an `absl::StatusOr` return its error from a function
    /// whose error type is, for example, `violet::io::experimental::Error`.
    ///
    /// @param err the error to convert
    NOELDOC_SINCE("current")
    VIOLET_IMPLICIT Result(const violet::Err<absl::Status>& err)
        requires(!std::constructible_from<E, const absl::Status&> && absl_status_convertible<E>)
        : storage_type(std::in_place_index<1>, result_internal::ConvertFromAbslStatus<E>(err.Error()))
    {
    }

    /// See [`Result::Result(const Err<absl::Status>&)`].
    NOELDOC_SINCE("current")
    VIOLET_IMPLICIT Result(violet::Err<absl::Status>&& err)
        requires(!std::constructible_from<E, absl::Status &&> && absl_status_convertible<E>)
        : storage_type(std::in_place_index<1>, result_internal::ConvertFromAbslStatus<E>(VIOLET_MOVE(err).Error()))
    {
    }
#endif

    /// Returns **true** if this holds a value and `pred(value)` returns **true**. For
    /// `Result<void, E>`, `pred` takes no arguments.
    ///
    /// ## Example
    /// ```cpp
    /// violet::Result<int, String> res = 8;
    /// VIOLET_ASSERT0(res.OkAnd([](int value) { return value % 2 == 0; }));
    /// ```
    ///
    /// @param pred the predicate to test the value with
    template<typename Pred>
        requires(result_internal::invocable_with_value<Pred, const Result&>
            && std::convertible_to<result_internal::value_invoke_result_t<Pred, const Result&>, bool>)
    [[nodiscard]]
    constexpr auto OkAnd(Pred&& pred) const -> bool
    {
        return this->Ok() && static_cast<bool>(result_internal::InvokeWithValue(VIOLET_FWD(Pred, pred), *this));
    }

    /// Returns **true** if this holds an error and `pred(error)` returns **true**.
    ///
    /// @param pred the predicate to test the error with
    template<typename Pred>
        requires(std::invocable<Pred, const E&> && std::convertible_to<std::invoke_result_t<Pred, const E&>, bool>)
    [[nodiscard]]
    constexpr auto ErrAnd(Pred&& pred) const -> bool
    {
        return this->Err() && static_cast<bool>(std::invoke(VIOLET_FWD(Pred, pred), this->Error()));
    }

#if VIOLET_FEATURE(BACKWARDS_ABSL_STATUS)
    /// Converts this into an [`absl::StatusOr`], copying the value or converting the error with
    /// `ToAbslStatus`.
    ///
    /// ## Example
    /// ```cpp
    /// auto Lookup(Str key) -> absl::StatusOr<String>
    /// {
    ///     return FindInCache(key).IntoStatusOr(); // `violet::Result<String, io::experimental::Error>`
    /// }
    /// ```
    [[nodiscard]] NOELDOC_SINCE("current") auto IntoStatusOr() const& -> absl::StatusOr<value_type>
        requires(!kIsVoid && !kIsReference && std::copy_constructible<value_type> && absl_status_convertible<E>)
    {
        if (this->Err()) {
            return result_internal::IntoAbslStatus(this->Error());
        }

        return absl::StatusOr<value_type>(std::in_place, this->Value());
    }

    /// See [`Result::IntoStatusOr`]; the value is moved.
    [[nodiscard]] NOELDOC_SINCE("current") auto IntoStatusOr() && -> absl::StatusOr<value_type>
        requires(!kIsVoid && !kIsReference && absl_status_convertible<E>)
    {
        if (this->Err()) {
            return result_internal::IntoAbslStatus(this->Error());
        }

        return absl::StatusOr<value_type>(std::in_place, VIOLET_MOVE(*this).Value());
    }

    /// Returns `absl::OkStatus()` if this holds a value (dropping it), or the error converted
    /// with `ToAbslStatus` otherwise.
    ///
    /// ## Example
    /// ```cpp
    /// auto Flush() -> absl::Status
    /// {
    ///     return WriteAll(buffer).IntoStatus(); // `violet::Result<UInt64, io::experimental::Error>`
    /// }
    /// ```
    [[nodiscard]] NOELDOC_SINCE("current") auto IntoStatus() const -> absl::Status
        requires absl_status_convertible<E>
    {
        return this->Ok() ? absl::OkStatus() : result_internal::IntoAbslStatus(this->Error());
    }
#endif

    /// Returns `Ok(fun(value))` if this holds a value, or the same error otherwise.
    ///
    /// For `Result<void, E>`, `fun` takes no arguments. If `fun` returns an lvalue reference,
    /// the result is a `Result<U&, E>` referring to it; if it returns `void`, the result is a
    /// `Result<void, E>`.
    ///
    /// The counterpart of Rust's [`Result::map`](https://doc.rust-lang.org/std/result/enum.Result.html#method.map).
    ///
    /// ## Example
    /// ```cpp
    /// violet::Result<String, int> name = String("violet");
    ///
    /// auto length = name.Map([](const String& s) { return s.size(); });
    /// VIOLET_ASSERT0(length == violet::Ok(6UL));
    /// ```
    ///
    /// @param fun the function to apply to the value
    template<typename Fun>
        requires result_internal::invocable_with_value<Fun, Result&>
    [[nodiscard]]
    constexpr auto Map(Fun&& fun) &
    {
        return mapImpl(*this, VIOLET_FWD(Fun, fun));
    }

    /// See [`Result::Map`].
    template<typename Fun>
        requires result_internal::invocable_with_value<Fun, const Result&>
    [[nodiscard]]
    constexpr auto Map(Fun&& fun) const&
    {
        return mapImpl(*this, VIOLET_FWD(Fun, fun));
    }

    /// See [`Result::Map`]; the value (or error) is moved into the result.
    template<typename Fun>
        requires result_internal::invocable_with_value<Fun, Result&&>
    [[nodiscard]]
    constexpr auto Map(Fun&& fun) &&
    {
        return mapImpl(VIOLET_MOVE(*this), VIOLET_FWD(Fun, fun));
    }

    /// Returns `Err(fun(error))` if this holds an error, or the same value otherwise.
    ///
    /// The counterpart of Rust's
    /// [`Result::map_err`](https://doc.rust-lang.org/std/result/enum.Result.html#method.map_err).
    ///
    /// ## Example
    /// ```cpp
    /// auto ReadConfig(PathRef path) -> violet::Result<String, violet::anyhow::Error>
    /// {
    ///     return violet::filesystem::ReadToString(path).MapErr([&](violet::io::Error err) {
    ///         return violet::anyhow::Error(VIOLET_MOVE(err)).Context("failed to read config");
    ///     });
    /// }
    /// ```
    ///
    /// @param fun the function to apply to the error
    template<typename Fun>
        requires std::invocable<Fun, E&>
    [[nodiscard]]
    constexpr auto MapErr(Fun&& fun) &
    {
        return mapErrImpl(*this, VIOLET_FWD(Fun, fun));
    }

    /// See [`Result::MapErr`].
    template<typename Fun>
        requires std::invocable<Fun, const E&>
    [[nodiscard]]
    constexpr auto MapErr(Fun&& fun) const&
    {
        return mapErrImpl(*this, VIOLET_FWD(Fun, fun));
    }

    /// See [`Result::MapErr`]; the error (or value) is moved into the result.
    template<typename Fun>
        requires std::invocable<Fun, E&&>
    [[nodiscard]]
    constexpr auto MapErr(Fun&& fun) &&
    {
        return mapErrImpl(VIOLET_MOVE(*this), VIOLET_FWD(Fun, fun));
    }

    /// Returns `fun(value)` if this holds a value, or the same error otherwise. `fun` must
    /// return a `Result<U, E>` with the same error type.
    ///
    /// Use it to chain steps that can each fail. The counterpart of Rust's
    /// [`Result::and_then`](https://doc.rust-lang.org/std/result/enum.Result.html#method.and_then).
    ///
    /// ## Example
    /// ```cpp
    /// auto ParseConfig(Str text) -> violet::Result<Config, String>;
    ///
    /// auto config = ReadText("app.toml").AndThen([](String text) { return ParseConfig(text); });
    /// ```
    ///
    /// @param fun the next step, called with the value
    template<typename Fun>
        requires result_internal::invocable_with_value<Fun, Result&>
    [[nodiscard]]
    constexpr auto AndThen(Fun&& fun) &
    {
        return andThenImpl(*this, VIOLET_FWD(Fun, fun));
    }

    /// See [`Result::AndThen`].
    template<typename Fun>
        requires result_internal::invocable_with_value<Fun, const Result&>
    [[nodiscard]]
    constexpr auto AndThen(Fun&& fun) const&
    {
        return andThenImpl(*this, VIOLET_FWD(Fun, fun));
    }

    /// See [`Result::AndThen`]; the value (or error) is moved.
    template<typename Fun>
        requires result_internal::invocable_with_value<Fun, Result&&>
    [[nodiscard]]
    constexpr auto AndThen(Fun&& fun) &&
    {
        return andThenImpl(VIOLET_MOVE(*this), VIOLET_FWD(Fun, fun));
    }

    /// Returns `fun(error)` if this holds an error, or the same value otherwise. `fun` must
    /// return a `Result<T, F>` with the same value type.
    ///
    /// Use it to recover from, or replace, an error. The counterpart of Rust's
    /// [`Result::or_else`](https://doc.rust-lang.org/std/result/enum.Result.html#method.or_else).
    ///
    /// ## Example
    /// ```cpp
    /// auto config = LoadConfig("app.toml").OrElse([](const violet::io::Error&) {
    ///     return LoadConfig("/etc/app/app.toml");
    /// });
    /// ```
    ///
    /// @param fun the fallback, called with the error
    template<typename Fun>
        requires std::invocable<Fun, E&>
    [[nodiscard]] NOELDOC_SINCE("current") constexpr auto OrElse(Fun&& fun) &
    {
        return orElseImpl(*this, VIOLET_FWD(Fun, fun));
    }

    /// See [`Result::OrElse`].
    template<typename Fun>
        requires std::invocable<Fun, const E&>
    [[nodiscard]] NOELDOC_SINCE("current") constexpr auto OrElse(Fun&& fun) const&
    {
        return orElseImpl(*this, VIOLET_FWD(Fun, fun));
    }

    /// See [`Result::OrElse`]; the error (or value) is moved.
    template<typename Fun>
        requires std::invocable<Fun, E&&>
    [[nodiscard]] NOELDOC_SINCE("current") constexpr auto OrElse(Fun&& fun) &&
    {
        return orElseImpl(VIOLET_MOVE(*this), VIOLET_FWD(Fun, fun));
    }

    /// Returns `fun(value)` if this holds a value, or `fallback` otherwise.
    ///
    /// The counterpart of Rust's
    /// [`Result::map_or`](https://doc.rust-lang.org/std/result/enum.Result.html#method.map_or).
    ///
    /// ## Example
    /// ```cpp
    /// violet::Result<String, int> res = violet::Err(404);
    /// VIOLET_ASSERT0(res.MapOr(0UL, [](const String& s) { return s.size(); }) == 0);
    /// ```
    ///
    /// @param fallback the value returned for an `Err`
    /// @param fun the function to apply to the value
    template<typename U, typename Fun>
        requires(result_internal::invocable_with_value<Fun, const Result&>
            && std::convertible_to<result_internal::value_invoke_result_t<Fun, const Result&>, std::remove_cvref_t<U>>)
    [[nodiscard]]
    constexpr auto MapOr(U&& fallback, Fun&& fun) const& -> std::remove_cvref_t<U>
    {
        return mapOrImpl(*this, VIOLET_FWD(U, fallback), VIOLET_FWD(Fun, fun));
    }

    /// See [`Result::MapOr`]; the value is moved into `fun`.
    template<typename U, typename Fun>
        requires(result_internal::invocable_with_value<Fun, Result &&>
            && std::convertible_to<result_internal::value_invoke_result_t<Fun, Result &&>, std::remove_cvref_t<U>>)
    [[nodiscard]]
    constexpr auto MapOr(U&& fallback, Fun&& fun) && -> std::remove_cvref_t<U>
    {
        return mapOrImpl(VIOLET_MOVE(*this), VIOLET_FWD(U, fallback), VIOLET_FWD(Fun, fun));
    }

    /// Returns `fun(value)` if this holds a value, or `fallback(error)` otherwise.
    ///
    /// The counterpart of Rust's
    /// [`Result::map_or_else`](https://doc.rust-lang.org/std/result/enum.Result.html#method.map_or_else).
    ///
    /// ## Example
    /// ```cpp
    /// String message = LoadUser(id).MapOrElse(
    ///     [](const violet::io::Error& err) { return std::format("error: {}", err); },
    ///     [](const User& user) { return std::format("hello, {}", user.Name); });
    /// ```
    ///
    /// @param fallback called with the error for an `Err`
    /// @param fun the function to apply to the value
    template<typename Default, typename Fun>
        requires(result_internal::invocable_with_value<Fun, const Result&> && std::invocable<Default, const E&>
            && std::convertible_to<std::invoke_result_t<Default, const E&>,
                std::remove_cvref_t<result_internal::value_invoke_result_t<Fun, const Result&>>>)
    [[nodiscard]]
    constexpr auto MapOrElse(Default&& fallback, Fun&& fun) const&
    {
        return mapOrElseImpl(*this, VIOLET_FWD(Default, fallback), VIOLET_FWD(Fun, fun));
    }

    /// See [`Result::MapOrElse`]; the value or error is moved into the callback.
    template<typename Default, typename Fun>
        requires(result_internal::invocable_with_value<Fun, Result &&> && std::invocable<Default, E &&>
            && std::convertible_to<std::invoke_result_t<Default, E &&>,
                std::remove_cvref_t<result_internal::value_invoke_result_t<Fun, Result &&>>>)
    [[nodiscard]]
    constexpr auto MapOrElse(Default&& fallback, Fun&& fun) &&
    {
        return mapOrElseImpl(VIOLET_MOVE(*this), VIOLET_FWD(Default, fallback), VIOLET_FWD(Fun, fun));
    }

    /// Returns `fun(value)` if this holds a value, or a value-initialized result otherwise.
    ///
    /// The counterpart of Rust's
    /// [`Result::map_or_default`](https://doc.rust-lang.org/std/result/enum.Result.html#method.map_or_default).
    ///
    /// @param fun the function to apply to the value
    template<typename Fun>
        requires(result_internal::invocable_with_value<Fun, const Result&>
            && std::default_initializable<
                std::remove_cvref_t<result_internal::value_invoke_result_t<Fun, const Result&>>>)
    [[nodiscard]]
    constexpr auto MapOrDefault(Fun&& fun) const&
    {
        using R = std::remove_cvref_t<result_internal::value_invoke_result_t<Fun, const Result&>>;
        return this->Ok() ? R(result_internal::InvokeWithValue(VIOLET_FWD(Fun, fun), *this)) : R{};
    }

    /// See [`Result::MapOrDefault`]; the value is moved into `fun`.
    template<typename Fun>
        requires(result_internal::invocable_with_value<Fun, Result &&>
            && std::default_initializable<std::remove_cvref_t<result_internal::value_invoke_result_t<Fun, Result &&>>>)
    [[nodiscard]]
    constexpr auto MapOrDefault(Fun&& fun) &&
    {
        using R = std::remove_cvref_t<result_internal::value_invoke_result_t<Fun, Result&&>>;
        return this->Ok() ? R(result_internal::InvokeWithValue(VIOLET_FWD(Fun, fun), VIOLET_MOVE(*this))) : R{};
    }

    /// Turns a `Result<Result<U, E>, E>` into a `Result<U, E>`.
    ///
    /// The counterpart of Rust's
    /// [`Result::flatten`](https://doc.rust-lang.org/std/result/enum.Result.html#method.flatten).
    ///
    /// ## Example
    /// ```cpp
    /// violet::Result<violet::Result<int, String>, String> nested = violet::Result<int, String>(42);
    /// VIOLET_ASSERT0(VIOLET_MOVE(nested).Flatten() == violet::Ok(42));
    /// ```
    [[nodiscard]] NOELDOC_SINCE("current") constexpr auto Flatten() const& -> T
        requires(nested_result<T, E> && std::copy_constructible<T>)
    {
        return this->Ok() ? this->Value() : T(std::in_place_index<1>, this->Error());
    }

    /// See [`Result::Flatten`]; the inner `Result` (or error) is moved.
    [[nodiscard]] NOELDOC_SINCE("current") constexpr auto Flatten() && -> T
        requires nested_result<T, E>
    {
        return this->Ok() ? VIOLET_MOVE(*this).Value() : T(std::in_place_index<1>, VIOLET_MOVE(*this).Error());
    }

    /// Renamed to [`Result::Flatten`], which matches what it does (Rust's `transpose` converts
    /// between `Result<Option<T>>` and `Option<Result<T>>`).
    VIOLET_DEPRECATED_BECAUSE("current", "renamed to `Flatten()`")
    [[nodiscard]] constexpr auto Transpose() && -> T
        requires nested_result<T, E>
    {
        return VIOLET_MOVE(*this).Flatten();
    }

    /// Calls `fun` with the value (or with nothing, for `Result<void, E>`) if this holds one,
    /// then returns this `Result` unchanged, for logging or debugging inside a chain.
    ///
    /// ## Example
    /// ```cpp
    /// auto port = ParsePort(input)
    ///     .Inspect([](UInt16 port) { violet::Println("parsed port {}", port); })
    ///     .UnwrapOr(8080);
    /// ```
    ///
    /// @param fun called with a const reference to the value
    template<typename Fun>
        requires result_internal::invocable_with_value<Fun, const Result&>
    constexpr auto Inspect(Fun&& fun) & -> Result&
    {
        if (this->Ok()) {
            result_internal::InvokeWithValue(VIOLET_FWD(Fun, fun), std::as_const(*this));
        }

        return *this;
    }

    /// See [`Result::Inspect`].
    template<typename Fun>
        requires result_internal::invocable_with_value<Fun, const Result&>
    constexpr auto Inspect(Fun&& fun) const& -> const Result&
    {
        if (this->Ok()) {
            result_internal::InvokeWithValue(VIOLET_FWD(Fun, fun), *this);
        }

        return *this;
    }

    /// See [`Result::Inspect`]; returns the `Result` by value so chains on temporaries don't dangle.
    template<typename Fun>
        requires result_internal::invocable_with_value<Fun, const Result&>
    constexpr auto Inspect(Fun&& fun) && -> Result
    {
        if (this->Ok()) {
            result_internal::InvokeWithValue(VIOLET_FWD(Fun, fun), std::as_const(*this));
        }

        return VIOLET_MOVE(*this);
    }

    /// Calls `fun` with the error if this holds one, then returns this `Result` unchanged.
    /// @param fun called with a const reference to the error
    template<typename Fun>
        requires std::invocable<Fun, const E&>
    constexpr auto InspectErr(Fun&& fun) & -> Result&
    {
        if (this->Err()) {
            std::invoke(VIOLET_FWD(Fun, fun), std::as_const(*this).Error());
        }

        return *this;
    }

    /// See [`Result::InspectErr`].
    template<typename Fun>
        requires std::invocable<Fun, const E&>
    constexpr auto InspectErr(Fun&& fun) const& -> const Result&
    {
        if (this->Err()) {
            std::invoke(VIOLET_FWD(Fun, fun), this->Error());
        }

        return *this;
    }

    /// See [`Result::InspectErr`]; returns the `Result` by value so chains on temporaries don't dangle.
    template<typename Fun>
        requires std::invocable<Fun, const E&>
    constexpr auto InspectErr(Fun&& fun) && -> Result
    {
        if (this->Err()) {
            std::invoke(VIOLET_FWD(Fun, fun), std::as_const(*this).Error());
        }

        return VIOLET_MOVE(*this);
    }

    /// Returns the value, or panics if this holds an error.
    ///
    /// Returns `T` by value (copied from an lvalue, moved from an rvalue), `U&` for
    /// `Result<U&, E>`, and nothing for `Result<void, E>`.
    ///
    /// ## Panics
    /// Panics through Violet's panic system, reported at `loc`. The message includes the error
    /// when `E` is formattable. The installed panic hook (see [`panic::SetHook`] and
    /// [`panic::InstallDefaultPanicHook`]) receives the message, then the process terminates or
    /// aborts depending on [`panic::SetStrategy`]. Nothing is printed unless a hook is installed.
    ///
    /// ## Example
    /// ```cpp
    /// violet::Result<int, String> res = 42;
    /// VIOLET_ASSERT0(res.Unwrap() == 42);
    /// ```
    ///
    /// @param loc where the call happens; reported in the panic
    constexpr auto Unwrap(SourceLocation loc = std::source_location::current()) const& -> unwrap_type
        requires(kIsVoid || kIsReference || std::copy_constructible<value_type>)
    {
        return unwrapImpl(*this, "called `Unwrap()` on an `Err` value", loc);
    }

    /// See [`Result::Unwrap`]; moves the value out.
    constexpr auto Unwrap(SourceLocation loc = std::source_location::current()) && -> unwrap_type
    {
        return unwrapImpl(VIOLET_MOVE(*this), "called `Unwrap()` on an `Err` value", loc);
    }

    /// Returns the value, or panics with `message` if this holds an error.
    ///
    /// Prefer this over [`Result::Unwrap`] when the failure is a bug, and say why it shouldn't
    /// happen: `Expect("config was validated at startup")`.
    ///
    /// ## Panics
    /// Same as [`Result::Unwrap`], with `message` (followed by the error, when `E` is
    /// formattable) as the panic message.
    ///
    /// @param message what to panic with
    /// @param loc where the call happens; reported in the panic
    NOELDOC_SINCE("current")
    constexpr auto Expect(Str message, SourceLocation loc = std::source_location::current()) const& -> unwrap_type
        requires(kIsVoid || kIsReference || std::copy_constructible<value_type>)
    {
        return unwrapImpl(*this, message, loc);
    }

    /// See [`Result::Expect`]; moves the value out.
    NOELDOC_SINCE("current")
    constexpr auto Expect(Str message, SourceLocation loc = std::source_location::current()) && -> unwrap_type
    {
        return unwrapImpl(VIOLET_MOVE(*this), message, loc);
    }

    /// Returns the error, or panics if this holds a value.
    ///
    /// ## Panics
    /// Same as [`Result::Unwrap`]; the message includes the value when `T` is formattable.
    ///
    /// @param loc where the call happens; reported in the panic
    constexpr auto UnwrapErr(SourceLocation loc = std::source_location::current()) const& -> E
        requires std::copy_constructible<E>
    {
        return unwrapErrImpl(*this, "called `UnwrapErr()` on an `Ok` value", loc);
    }

    /// See [`Result::UnwrapErr`]; moves the error out.
    constexpr auto UnwrapErr(SourceLocation loc = std::source_location::current()) && -> E
    {
        return unwrapErrImpl(VIOLET_MOVE(*this), "called `UnwrapErr()` on an `Ok` value", loc);
    }

    /// Returns the error, or panics with `message` if this holds a value.
    ///
    /// @param message what to panic with
    /// @param loc where the call happens; reported in the panic
    NOELDOC_SINCE("current")
    constexpr auto ExpectErr(Str message, SourceLocation loc = std::source_location::current()) const& -> E
        requires std::copy_constructible<E>
    {
        return unwrapErrImpl(*this, message, loc);
    }

    /// See [`Result::ExpectErr`]; moves the error out.
    NOELDOC_SINCE("current")
    constexpr auto ExpectErr(Str message, SourceLocation loc = std::source_location::current()) && -> E
    {
        return unwrapErrImpl(VIOLET_MOVE(*this), message, loc);
    }

    /// Returns the value, or `fallback` if this holds an error.
    ///
    /// `fallback` is always evaluated; use [`Result::UnwrapOrElse`] if computing it is expensive.
    ///
    /// ## Example
    /// ```cpp
    /// UInt16 port = ParsePort(input).UnwrapOr(8080);
    /// ```
    ///
    /// @param fallback the value returned for an `Err`
    template<typename U>
        requires(
            !kIsVoid && !kIsReference && std::copy_constructible<value_type> && std::convertible_to<U &&, value_type>)
    [[nodiscard]]
    constexpr auto UnwrapOr(U&& fallback) const& -> value_type
    {
        return this->Ok() ? this->Value() : static_cast<value_type>(VIOLET_FWD(U, fallback));
    }

    /// See [`Result::UnwrapOr`]; the value is moved out.
    template<typename U>
        requires(!kIsVoid && !kIsReference && std::convertible_to<U &&, value_type>)
    [[nodiscard]]
    constexpr auto UnwrapOr(U&& fallback) && -> value_type
    {
        return this->Ok() ? VIOLET_MOVE(*this).Value() : static_cast<value_type>(VIOLET_FWD(U, fallback));
    }

    /// Returns the referent, or `fallback` if this holds an error. Only for `Result<U&, E>`.
    ///
    /// @param fallback the object to refer to for an `Err`; it must outlive the returned reference
    template<typename U>
        requires(kIsReference && std::is_convertible_v<U*, value_type*>)
    [[nodiscard]]
    constexpr auto UnwrapOr(U& fallback) const noexcept -> T
    {
        return this->Ok() ? this->Value() : static_cast<T>(fallback);
    }

    /// Falling back to a temporary in a `Result<U&, E>` is rejected, since the reference would dangle.
    template<typename U>
        requires(kIsReference && !std::is_lvalue_reference_v<U>)
    constexpr auto UnwrapOr(U&&) const -> T = delete;

    /// Returns the value, or `fun(error)` if this holds an error.
    ///
    /// ## Example
    /// ```cpp
    /// String name = LookupName(id).UnwrapOrElse([](const violet::io::Error& err) {
    ///     return std::format("<unknown: {}>", err);
    /// });
    /// ```
    ///
    /// @param fun called with the error to produce a fallback value
    template<typename Fun>
        requires(!kIsVoid && (kIsReference || std::copy_constructible<value_type>)
            && std::invocable<Fun, const E&> && std::convertible_to<std::invoke_result_t<Fun, const E&>, unwrap_type>)
    [[nodiscard]] NOELDOC_SINCE("current") constexpr auto UnwrapOrElse(Fun&& fun) const& -> unwrap_type
    {
        if (this->Ok()) {
            return this->Value();
        }

        return std::invoke(VIOLET_FWD(Fun, fun), this->Error());
    }

    /// See [`Result::UnwrapOrElse`]; the value or error is moved.
    template<typename Fun>
        requires(
            !kIsVoid && std::invocable<Fun, E &&> && std::convertible_to<std::invoke_result_t<Fun, E &&>, unwrap_type>)
    [[nodiscard]] NOELDOC_SINCE("current") constexpr auto UnwrapOrElse(Fun&& fun) && -> unwrap_type
    {
        if (this->Ok()) {
            return VIOLET_MOVE(*this).Value();
        }

        return std::invoke(VIOLET_FWD(Fun, fun), VIOLET_MOVE(*this).Error());
    }

    /// Returns the value, or a value-initialized `T` if this holds an error.
    [[nodiscard]] constexpr auto UnwrapOrDefault() const& -> value_type
        requires(
            !kIsVoid && !kIsReference && std::copy_constructible<value_type> && std::default_initializable<value_type>)
    {
        return this->Ok() ? this->Value() : value_type{};
    }

    /// See [`Result::UnwrapOrDefault`]; the value is moved out.
    [[nodiscard]] constexpr auto UnwrapOrDefault() && -> value_type
        requires(!kIsVoid && !kIsReference && std::default_initializable<value_type>)
    {
        return this->Ok() ? VIOLET_MOVE(*this).Value() : value_type{};
    }

    /// Returns the value without checking which side is active.
    ///
    /// The same as [`Result::Value`]; the [`Unsafe`] tag marks the call site as relying on an
    /// invariant the type system can't see.
    ///
    /// ## Safety
    /// This must hold a value. Debug builds assert it; release builds don't check, and calling
    /// this on an `Err` is undefined behavior.
    [[nodiscard]] constexpr auto UnwrapUnchecked(
        Unsafe, SourceLocation loc = std::source_location::current()) & noexcept VIOLET_LIFETIMEBOUND -> decltype(auto)
        requires(!kIsVoid)
    {
        return this->Value(loc);
    }

    /// See [`Result::UnwrapUnchecked`].
    [[nodiscard]] constexpr auto UnwrapUnchecked(Unsafe,
        SourceLocation loc = std::source_location::current()) const& noexcept VIOLET_LIFETIMEBOUND -> decltype(auto)
        requires(!kIsVoid)
    {
        return this->Value(loc);
    }

    /// See [`Result::UnwrapUnchecked`].
    [[nodiscard]] constexpr auto UnwrapUnchecked(
        Unsafe, SourceLocation loc = std::source_location::current()) && noexcept VIOLET_LIFETIMEBOUND -> decltype(auto)
        requires(!kIsVoid)
    {
        return VIOLET_MOVE(*this).Value(loc);
    }

    /// Returns the error without checking which side is active.
    ///
    /// ## Safety
    /// This must hold an error. Debug builds assert it; release builds don't check, and calling
    /// this on an `Ok` is undefined behavior.
    [[nodiscard]] constexpr auto UnwrapErrUnchecked(
        Unsafe, SourceLocation loc = std::source_location::current()) & noexcept VIOLET_LIFETIMEBOUND -> E&
    {
        return this->Error(loc);
    }

    /// See [`Result::UnwrapErrUnchecked`].
    [[nodiscard]] constexpr auto UnwrapErrUnchecked(
        Unsafe, SourceLocation loc = std::source_location::current()) const& noexcept VIOLET_LIFETIMEBOUND -> const E&
    {
        return this->Error(loc);
    }

    /// See [`Result::UnwrapErrUnchecked`].
    [[nodiscard]] constexpr auto UnwrapErrUnchecked(
        Unsafe, SourceLocation loc = std::source_location::current()) && noexcept VIOLET_LIFETIMEBOUND -> E&&
    {
        return VIOLET_MOVE(*this).Error(loc);
    }

#if VIOLET_REQUIRE_STL(202302L) && VIOLET_FEATURE(BACKWARDS_STL_EXPECTED)
    /// Converts into a [`std::expected<U, F>`], copying the value or error, so a `Result` can be
    /// returned from a function returning `std::expected`.
    ///
    /// ## Remarks
    /// Only available on C++23 with the `BACKWARDS_STL_EXPECTED` feature enabled.
    template<typename U, typename F>
        requires(((kIsVoid && std::is_void_v<U>) || (!kIsVoid && !kIsReference && std::convertible_to<const T&, U>))
            && std::convertible_to<const E&, F>)
    NOELDOC_SINCE("26.05.07")
    constexpr VIOLET_IMPLICIT operator std::expected<U, F>() const&
    {
        if (this->Err()) {
            return std::expected<U, F>(std::unexpect, this->Error());
        }

        if constexpr (kIsVoid) {
            return std::expected<U, F>();
        } else {
            return std::expected<U, F>(std::in_place, this->Value());
        }
    }

    /// See [`Result::operator std::expected`]; the value or error is moved.
    template<typename U, typename F>
        requires(((kIsVoid && std::is_void_v<U>) || (!kIsVoid && !kIsReference && std::convertible_to<T &&, U>))
            && std::convertible_to<E &&, F>)
    NOELDOC_SINCE("current")
    constexpr VIOLET_IMPLICIT operator std::expected<U, F>() &&
    {
        if (this->Err()) {
            return std::expected<U, F>(std::unexpect, VIOLET_MOVE(*this).Error());
        }

        if constexpr (kIsVoid) {
            return std::expected<U, F>();
        } else {
            return std::expected<U, F>(std::in_place, VIOLET_MOVE(*this).Value());
        }
    }
#endif

#if VIOLET_FEATURE(BACKWARDS_ABSL_STATUS)
    /// Converts into an [`absl::StatusOr<U>`] so a `Result` can be returned from a function
    /// returning `absl::StatusOr`; the same as [`Result::IntoStatusOr`].
    template<typename U>
        requires(!kIsVoid && !kIsReference && std::convertible_to<const T&, U> && absl_status_convertible<E>)
    NOELDOC_SINCE("current")
    VIOLET_IMPLICIT operator absl::StatusOr<U>() const&
    {
        if (this->Err()) {
            return result_internal::IntoAbslStatus(this->Error());
        }

        return absl::StatusOr<U>(std::in_place, this->Value());
    }

    /// See [`Result::operator absl::StatusOr`]; the value is moved.
    template<typename U>
        requires(!kIsVoid && !kIsReference && std::convertible_to<T &&, U> && absl_status_convertible<E>)
    NOELDOC_SINCE("current")
    VIOLET_IMPLICIT operator absl::StatusOr<U>() &&
    {
        if (this->Err()) {
            return result_internal::IntoAbslStatus(this->Error());
        }

        return absl::StatusOr<U>(std::in_place, VIOLET_MOVE(*this).Value());
    }

    /// Converts a `Result<void, E>` into an [`absl::Status`] so it can be returned from a function
    /// returning `absl::Status`; the same as [`Result::IntoStatus`].
    NOELDOC_SINCE("current")
    VIOLET_IMPLICIT operator absl::Status() const
        requires(kIsVoid && absl_status_convertible<E>)
    {
        return this->IntoStatus();
    }
#endif

    /// Returns **true** if this `Result` holds a value; the same as [`Result::Ok`].
    [[nodiscard]]
    constexpr VIOLET_EXPLICIT operator bool() const noexcept
    {
        return this->Ok();
    }

    /// Returns the held value; the same as [`Result::Value`].
    [[nodiscard]]
    constexpr auto operator*() & noexcept VIOLET_LIFETIMEBOUND->decltype(auto)
        requires(!kIsVoid)
    {
        return this->Value();
    }

    /// See [`Result::operator*`].
    [[nodiscard]]
    constexpr auto operator*() const& noexcept VIOLET_LIFETIMEBOUND->decltype(auto)
        requires(!kIsVoid)
    {
        return this->Value();
    }

    /// See [`Result::operator*`].
    [[nodiscard]]
    constexpr auto operator*() && noexcept VIOLET_LIFETIMEBOUND->decltype(auto)
        requires(!kIsVoid)
    {
        return VIOLET_MOVE(*this).Value();
    }

    /// See [`Result::operator*`].
    [[nodiscard]]
    constexpr auto operator*() const&& noexcept VIOLET_LIFETIMEBOUND->decltype(auto)
        requires(!kIsVoid)
    {
        return VIOLET_MOVE(*this).Value();
    }

    /// Returns a pointer to the held value, for `result->Member` access.
    [[nodiscard]]
    constexpr auto operator->() noexcept
        requires(!kIsVoid)
    {
        return std::addressof(this->Value());
    }

    /// See [`Result::operator->`].
    [[nodiscard]] constexpr auto operator->() const noexcept
        requires(!kIsVoid)
    {
        return std::addressof(this->Value());
    }

    /// Returns **true** if both hold a value and the values compare equal, or both hold an error
    /// and the errors compare equal.
    template<typename U, typename F>
        requires(((kIsVoid && std::is_void_v<U>) || result_internal::values_equality_comparable<value_type, U>)
            && std::equality_comparable_with<const E&, const F&>)
    [[nodiscard]]
    constexpr friend auto operator==(const Result& lhs, const Result<U, F>& rhs) -> bool
    {
        if (lhs.Ok() != rhs.Ok()) {
            return false;
        }

        if (lhs.Err()) {
            return static_cast<bool>(lhs.Error() == rhs.Error());
        }

        if constexpr (kIsVoid) {
            return true;
        } else {
            return static_cast<bool>(lhs.Value() == rhs.Value());
        }
    }

    /// Returns **true** if `lhs` holds a value equal to `rhs`'s.
    ///
    /// ## Example
    /// ```cpp
    /// EXPECT_EQ(ParsePort("8080"), violet::Ok(8080));
    /// ```
    template<typename U>
        requires result_internal::values_equality_comparable<value_type, U>
    [[nodiscard]]
    constexpr friend auto operator==(const Result& lhs, const violet::Ok<U>& rhs) -> bool
    {
        return lhs.Ok() && static_cast<bool>(lhs.Value() == rhs.Value());
    }

    /// Returns **true** if `lhs` holds an error equal to `rhs`'s.
    template<typename F>
        requires std::equality_comparable_with<const E&, const F&>
    [[nodiscard]]
    constexpr friend auto operator==(const Result& lhs, const violet::Err<F>& rhs) -> bool
    {
        return lhs.Err() && static_cast<bool>(lhs.Error() == rhs.Error());
    }

    /// Formats this `Result` as `Ok(<value>)` or `Err(<error>)` (`Ok(())` for `Result<void, E>`).
    [[nodiscard]] auto ToString() const -> String
        requires((kIsVoid || Stringify<value_type>) && Stringify<E>)
    {
        if (this->Err()) {
            return std::format("Err({})", this->Error());
        }

        if constexpr (kIsVoid) {
            return "Ok(())";
        } else {
            return std::format("Ok({})", this->Value());
        }
    }

    /// Writes [`Result::ToString`] to `os`.
    friend auto operator<<(std::ostream& os, const Result& self) -> std::ostream&
        requires((kIsVoid || Stringify<value_type>) && Stringify<E>)
    {
        return os << self.ToString();
    }

private:
    template<typename Source>
    static constexpr auto convertFrom(Source&& other) -> storage_type
    {
        if (other.Err()) {
            return storage_type(std::in_place_index<1>, VIOLET_FWD(Source, other).Error());
        }

        if constexpr (kIsVoid) {
            return storage_type();
        } else {
            return storage_type(std::in_place_index<0>, VIOLET_FWD(Source, other).Value());
        }
    }

    template<typename Self, typename Fun>
    static constexpr auto mapImpl(Self&& self, Fun&& fun)
    {
        using U = result_internal::map_result_t<result_internal::value_invoke_result_t<Fun, Self>>;

        if (self.Err()) {
            return Result<U, E>(std::in_place_index<1>, VIOLET_FWD(Self, self).Error());
        }

        if constexpr (std::is_void_v<U>) {
            result_internal::InvokeWithValue(VIOLET_FWD(Fun, fun), VIOLET_FWD(Self, self));
            return Result<U, E>();
        } else {
            return Result<U, E>(
                std::in_place_index<0>, result_internal::InvokeWithValue(VIOLET_FWD(Fun, fun), VIOLET_FWD(Self, self)));
        }
    }

    template<typename Self, typename Fun>
    static constexpr auto mapErrImpl(Self&& self, Fun&& fun)
    {
        using F = std::remove_cvref_t<result_internal::error_invoke_result_t<Fun, Self>>;

        if (self.Err()) {
            return Result<T, F>(
                std::in_place_index<1>, std::invoke(VIOLET_FWD(Fun, fun), VIOLET_FWD(Self, self).Error()));
        }

        if constexpr (kIsVoid) {
            return Result<T, F>();
        } else {
            return Result<T, F>(std::in_place_index<0>, VIOLET_FWD(Self, self).Value());
        }
    }

    template<typename Self, typename Fun>
    static constexpr auto andThenImpl(Self&& self, Fun&& fun)
        -> std::remove_cvref_t<result_internal::value_invoke_result_t<Fun, Self>>
    {
        using R = std::remove_cvref_t<result_internal::value_invoke_result_t<Fun, Self>>;
        static_assert(instanceof_v<violet::Result, R>, "`AndThen` requires `fun` to return a `violet::Result`");
        static_assert(
            std::same_as<result_error_type_t<R>, E>, "`AndThen` requires `fun` to return the same error type");

        if (self.Err()) {
            return R(std::in_place_index<1>, VIOLET_FWD(Self, self).Error());
        }

        return result_internal::InvokeWithValue(VIOLET_FWD(Fun, fun), VIOLET_FWD(Self, self));
    }

    template<typename Self, typename Fun>
    static constexpr auto orElseImpl(Self&& self, Fun&& fun)
        -> std::remove_cvref_t<result_internal::error_invoke_result_t<Fun, Self>>
    {
        using R = std::remove_cvref_t<result_internal::error_invoke_result_t<Fun, Self>>;
        static_assert(instanceof_v<violet::Result, R>, "`OrElse` requires `fun` to return a `violet::Result`");
        static_assert(std::same_as<result_value_type_t<R>, T>, "`OrElse` requires `fun` to return the same value type");

        if (self.Err()) {
            return std::invoke(VIOLET_FWD(Fun, fun), VIOLET_FWD(Self, self).Error());
        }

        if constexpr (kIsVoid) {
            return R();
        } else {
            return R(std::in_place_index<0>, VIOLET_FWD(Self, self).Value());
        }
    }

    template<typename Self, typename U, typename Fun>
    static constexpr auto mapOrImpl(Self&& self, U&& fallback, Fun&& fun) -> std::remove_cvref_t<U>
    {
        if (self.Ok()) {
            return result_internal::InvokeWithValue(VIOLET_FWD(Fun, fun), VIOLET_FWD(Self, self));
        }

        return VIOLET_FWD(U, fallback);
    }

    template<typename Self, typename Default, typename Fun>
    static constexpr auto mapOrElseImpl(Self&& self, Default&& fallback, Fun&& fun)
        -> std::remove_cvref_t<result_internal::value_invoke_result_t<Fun, Self>>
    {
        if (self.Ok()) {
            return result_internal::InvokeWithValue(VIOLET_FWD(Fun, fun), VIOLET_FWD(Self, self));
        }

        return std::invoke(VIOLET_FWD(Default, fallback), VIOLET_FWD(Self, self).Error());
    }

    template<typename Self>
    static constexpr auto unwrapImpl(Self&& self, Str message, SourceLocation loc) -> unwrap_type
    {
        VIOLET_LIKELY_IF(self.Ok())
        {
            if constexpr (kIsVoid) {
                return;
            } else {
                return VIOLET_FWD(Self, self).Value(loc);
            }
        }

        if constexpr (formattable<E, char>) {
            VIOLET_PANIC_USERLAND_FMT(loc, "{}: {}", message, self.Error());
        } else {
            VIOLET_PANIC_USERLAND(message, loc);
        }
    }

    template<typename Self>
    static constexpr auto unwrapErrImpl(Self&& self, Str message, SourceLocation loc) -> E
    {
        VIOLET_LIKELY_IF(self.Err())
        {
            return VIOLET_FWD(Self, self).Error(loc);
        }

        if constexpr (!kIsVoid && formattable<value_type, char>) {
            VIOLET_PANIC_USERLAND_FMT(loc, "{}: {}", message, self.Value());
        } else {
            VIOLET_PANIC_USERLAND(message, loc);
        }
    }
};

static_assert(std::is_trivially_copyable_v<Result<int, int>>);
static_assert(std::is_trivially_copyable_v<Result<int&, int>>);
static_assert(!std::is_trivially_copyable_v<Result<String, int>>);

namespace NOELDOC_HIDE result_internal {

template<typename R>
    requires instanceof_v<violet::Result, std::remove_cvref_t<R>>
constexpr auto AsResult(R&& result) -> std::conditional_t<std::is_lvalue_reference_v<R>, R, std::remove_cvref_t<R>>
{
    return VIOLET_FWD(R, result);
}

#if VIOLET_REQUIRE_STL(202302L) && VIOLET_FEATURE(BACKWARDS_STL_EXPECTED)
template<typename T, typename E>
constexpr auto AsResult(std::expected<T, E> expected) -> Result<T, E>
{
    return VIOLET_MOVE(expected);
}
#endif

#if VIOLET_FEATURE(BACKWARDS_ABSL_STATUS)
template<typename T>
auto AsResult(absl::StatusOr<T> status) -> Result<T, absl::Status>
{
    return VIOLET_MOVE(status);
}

inline auto AsResult(const absl::Status& status) -> Result<void, absl::Status>
{
    return status;
}
#endif

} // namespace NOELDOC_HIDE result_internal
} // namespace violet

template<typename E>
    requires(violet::formattable<E> && violet::Stringify<E>)
struct std::formatter<violet::Err<E>>: public std::formatter<violet::String> {
    constexpr VIOLET_IMPLICIT formatter() = default;

    template<typename FormatCx>
    auto format(const violet::Err<E>& value, FormatCx& cx) const
    {
        return std::formatter<violet::String>{}.format(value.Error(), cx);
    }
};

template<typename T>
    requires(violet::formattable<T> && violet::Stringify<T>)
struct std::formatter<violet::Ok<T>>: public std::formatter<violet::String> {
    constexpr VIOLET_IMPLICIT formatter() = default;

    template<typename FormatCx>
    auto format(const violet::Ok<T>& value, FormatCx& cx) const
    {
        return std::formatter<violet::String>{}.format(value.Value(), cx);
    }
};

/// Formats a [`violet::Result`] as `Ok(<value>)` or `Err(<error>)`, the same as [`Result::ToString`].
template<typename T, typename E>
    requires requires(const violet::Result<T, E>& result) { result.ToString(); }
struct std::formatter<violet::Result<T, E>>: public std::formatter<violet::String> {
    constexpr VIOLET_IMPLICIT formatter() = default;

    template<typename FormatCx>
    auto format(const violet::Result<T, E>& value, FormatCx& cx) const
    {
        return std::formatter<violet::String>::format(value.ToString(), cx);
    }
};

#define __violet_try_impl__(decl, tmp, ...)                                                                            \
    auto&& tmp = ::violet::result_internal::AsResult(__VA_ARGS__);                                                     \
    static_assert(!::std::is_void_v<::violet::result_value_type_t<::std::remove_cvref_t<decltype(tmp)>>>,              \
        "`VIOLET_TRY` needs a value to declare; use `VIOLET_TRY_VOID` for `Result<void, E>`");                         \
    if ((tmp).Err()) {                                                                                                 \
        return ::violet::Err(VIOLET_FWD(decltype(tmp), tmp).Error());                                                  \
    }                                                                                                                  \
    decl = VIOLET_FWD(decltype(tmp), tmp).Value()

/**
 * @macro VIOLET_TRY
 * @param decl the declaration to initialize, such as `auto file`, `const UInt bytes`, or `auto& ref`
 * @param ... an expression producing a [`violet::Result`] (or `std::expected` / `absl::StatusOr`, when
 *            those features are enabled)
 * @since current
 *
 * Declares `decl` from the value held by a [`Result`], or returns its error from the enclosing
 * function, the counterpart of Rust's `?` operator.
 *
 * The error is returned as [`Err`], so the enclosing function can return any `Result<U, F>` whose
 * `F` can be built from the error type; a narrower error (such as [`io::Error`]) propagates into a
 * broader one (such as [`anyhow::Error`]).
 *
 * If the expression is an lvalue, the value is copied into `decl` (or bound, for `auto&`) and the
 * error is copied on failure; if it is a temporary, both are moved. For `Result<U&, E>`, `decl`
 * binds to or copies the referred-to object, depending on how it is declared.
 *
 * ## Remarks
 * - This expands to several statements, so it can't be the unbraced body of an `if`, `for`, or
 *   `while`, and it can't be used inside a larger expression. Declare a variable first, then use it.
 * - `decl` can't contain a top-level comma: `auto [a, b]` and `std::pair<A, B> p` are split by the
 *   preprocessor. Use `auto pair` and unpack it on the next line.
 * - To propagate an error and discard the value, use [`VIOLET_TRY_VOID`].
 * - It uses `return`, so it can't be used in coroutines.
 *
 * ## Example
 * ```cpp
 * #include <violet/Container/Result.h>
 *
 * auto ReadPort(PathRef path) -> violet::Result<UInt16, violet::anyhow::Error>
 * {
 *     VIOLET_TRY(const auto text, violet::io::ReadToString(path)); // `Result<String, io::Error>`
 *     VIOLET_TRY(const UInt16 port, ParsePort(text));               // `Result<UInt16, String>`
 *
 *     return port;
 * }
 * ```
 */
#define VIOLET_TRY(decl, ...) __violet_try_impl__(decl, VIOLET_UNIQUE_NAME(__violet_try_expr_), __VA_ARGS__)

#define __violet_try_void_impl__(tmp, ...)                                                                             \
    do {                                                                                                               \
        auto&& tmp = ::violet::result_internal::AsResult(__VA_ARGS__);                                                 \
        if ((tmp).Err()) {                                                                                             \
            return ::violet::Err(VIOLET_FWD(decltype(tmp), tmp).Error());                                              \
        }                                                                                                              \
    } while (false)

/**
 * @macro VIOLET_TRY_VOID
 * @param ... an expression producing a [`violet::Result`]
 * @since 26.02
 *
 * Returns the error of a [`Result`] from the enclosing function, and otherwise discards its value,
 * like Rust's `expr?;` as a statement.
 *
 * ## Remarks
 * Unlike [`VIOLET_TRY`], this is a single statement, so it can be the unbraced body of an `if`.
 *
 * ### Since `current`
 * Accepts any `Result`, not only `Result<void, E>`, and discards the value.
 *
 * ## Example
 * ```cpp
 * auto Setup() -> violet::Result<void, violet::io::Error>
 * {
 *     VIOLET_TRY_VOID(violet::filesystem::CreateDirectories("./data/logs"));
 *     VIOLET_TRY_VOID(WriteDefaults("./data/config.toml")); // `Result<UInt64, io::Error>`; bytes discarded
 *
 *     return { };
 * }
 * ```
 */
#define VIOLET_TRY_VOID(...) __violet_try_void_impl__(VIOLET_UNIQUE_NAME(__violet_try_void_expr_), __VA_ARGS__)

#if VIOLET_FEATURE(BACKWARDS_ABSL_STATUS)
#define __violet_try_status_impl__(decl, tmp, ...)                                                                     \
    auto&& tmp = ::violet::result_internal::AsResult(__VA_ARGS__);                                                     \
    static_assert(!::std::is_void_v<::violet::result_value_type_t<::std::remove_cvref_t<decltype(tmp)>>>,              \
        "`VIOLET_TRY_STATUS` needs a value to declare; use `VIOLET_TRY_STATUS_VOID` for `Result<void, E>`");           \
    if ((tmp).Err()) {                                                                                                 \
        return ::violet::result_internal::IntoAbslStatus((tmp).Error());                                               \
    }                                                                                                                  \
    decl = VIOLET_FWD(decltype(tmp), tmp).Value()

/**
 * @macro VIOLET_TRY_STATUS
 * @param decl the declaration to initialize
 * @param ... an expression producing a [`violet::Result`] or `absl::StatusOr`
 * @since current
 *
 * Like [`VIOLET_TRY`], but for functions returning `absl::Status` or `absl::StatusOr<T>`: the error
 * is converted with `ToAbslStatus` before being returned.
 *
 * ## Remarks
 * Only available when the `BACKWARDS_STL_ABSL_STATUS` feature is enabled. The same restrictions as
 * [`VIOLET_TRY`] apply.
 *
 * ## Example
 * ```cpp
 * auto LoadConfig(PathRef path) -> absl::StatusOr<Config>
 * {
 *     VIOLET_TRY_STATUS(const auto text, ReadToString(path)); // `io::experimental::Result<String>`
 *     return ParseConfig(text);
 * }
 * ```
 */
#define VIOLET_TRY_STATUS(decl, ...)                                                                                   \
    __violet_try_status_impl__(decl, VIOLET_UNIQUE_NAME(__violet_try_status_expr_), __VA_ARGS__)

#define __violet_try_status_void_impl__(tmp, ...)                                                                      \
    do {                                                                                                               \
        auto&& tmp = ::violet::result_internal::AsResult(__VA_ARGS__);                                                 \
        if ((tmp).Err()) {                                                                                             \
            return ::violet::result_internal::IntoAbslStatus((tmp).Error());                                           \
        }                                                                                                              \
    } while (false)

/**
 * @macro VIOLET_TRY_STATUS_VOID
 * @param ... an expression producing a [`violet::Result`], `absl::StatusOr`, or `absl::Status`
 * @since current
 *
 * Like [`VIOLET_TRY_VOID`], but for functions returning `absl::Status` or `absl::StatusOr<T>`.
 *
 * ## Remarks
 * Only available when the `BACKWARDS_STL_ABSL_STATUS` feature is enabled.
 */
#define VIOLET_TRY_STATUS_VOID(...)                                                                                    \
    __violet_try_status_void_impl__(VIOLET_UNIQUE_NAME(__violet_try_status_void_expr_), __VA_ARGS__)

#endif
