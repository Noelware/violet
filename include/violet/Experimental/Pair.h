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
//
//! # 🌺💜 `violet/Experimental/Pair.h`

#pragma once

#include <violet/Violet.h>

/**
 * @macro VIOLET_FEATURE_BACKWARDS_STL_PAIR
 * @feature-flag
 * @since current
 * @flags:bazel --@violet//violet/buildsystem/bazel/flags:backwards_stl=pair
 * @flags:cmake -DVIOLET_BACKWARDS_STL_PAIR=ON
 * @flags:meson -Dviolet_backwards_stl_pair=true
 *
 * Enables interoperability between [`violet::experimental::Pair`] and [`std::pair`].
 *
 * When set to `1`, `<violet/Experimental/Pair.h>` includes `<utility>` and adds:
 * - constructors that convert a `std::pair<X, Y>` into a `Pair<T, U>`, by copying or moving each member;
 * - a deduction guide, so `Pair pair = std::pair{ 1, 2.0 };` deduces `Pair<int, double>`;
 * - [`std::tuple_size`] and [`std::tuple_element`] specializations, so generic code that inspects
 *   tuple-like types sees a `Pair` as a two-element tuple.
 *
 * It defaults to `0`, which keeps `<utility>` out of the header.
 *
 * ## Remarks
 * - This doesn't make `Pair` a drop-in replacement for `std::pair`: its members are still named
 *   `First` and `Second`, not `first` and `second`.
 * - Every translation unit that includes this header must see the same value. The feature changes
 *   `Pair`'s set of constructors, so mixing the two is an ODR violation. For supported buildsystems,
 *   this doesn't matter as much.
 * - Outside the supported build systems, pass `-DVIOLET_FEATURE_BACKWARDS_STL_PAIR=1` to the
 *   compiler. When defining it in source instead, define it before the first include of this header
 *   and give it a value: a bare `#define VIOLET_FEATURE_BACKWARDS_STL_PAIR` breaks the `#if`.
 *
 * ## Example
 * ```cpp
 * #include <violet/Experimental/Pair.h>
 *
 * std::pair<std::string, int> raw{"noel", 22};
 * violet::experimental::Pair pair(raw);
 *
 * static_assert(std::tuple_size_v<decltype(pair)> == 2);
 * static_assert(std::same_as<std::tuple_element_t<0, decltype(pair)>, std::string>);
 * ```
 */
#ifndef VIOLET_FEATURE_BACKWARDS_STL_PAIR
#define VIOLET_FEATURE_BACKWARDS_STL_PAIR 0
#endif

#if VIOLET_FEATURE(BACKWARDS_STL_PAIR)
#include <utility>
#endif

#include <functional>

namespace violet::experimental {

/// A pair of two values, `First` and `Second`, stored side by side.
///
/// `Pair` is Violet's counterpart to [`std::pair`]: the two members are public,
/// so they can be read and written directly or unpacked with structured bindings.
/// On top of that, it provides [`Pair::MapFirst`] and [`Pair::MapSecond`] to change
/// one side and keep the other.
///
/// ## Remarks
/// - Both members are declared with `VIOLET_NO_UNIQUE_ADDRESS`, so an empty type (a tag,
///   a stateless allocator or comparator) takes up no space: `sizeof(Pair<Empty, int>)`
///   is `sizeof(int)` on compilers that honour the attribute.
/// - `T` and `U` must be complete, destructible object types. References, `void`,
///   function types, abstract classes, and raw arrays are rejected with a `static_assert`;
///   store a pointer, a function pointer, [`violet::experimental::Own`], `std::array`, or
///   [`violet::experimental::Slice`] instead.
/// - Each constructor is `explicit` exactly when the matching member conversion is, the
///   same rule [`std::pair`] uses. `Pair<String, int> p = { "a", 1 };` works, but a
///   `Pair<std::vector<int>, int>` can't be copy-initialized from `{ 3, 1 }`.
/// - To provide compatibility with [`std::pair`], enable the [Backwards STL feature]
///
/// [Backwards STL feature]: #
///
/// ## Example
/// ```cpp
/// #include <violet/Experimental/Pair.h>
///
/// using violet::experimental::Pair;
///
/// Pair<String, int> entry("answer", 42);
///
/// auto& [key, value] = entry;
/// value += 1;
///
/// auto doubled = entry.MapSecond([](int v) { return v * 2; });
/// VIOLET_ASSERT0(doubled.First == "answer" && doubled.Second == 86);
/// ```
///
/// @tparam T the type of [`Pair::First`]
/// @tparam U the type of [`Pair::Second`]
template<typename T, typename U>
struct NOELDOC_EXPERIMENTAL_SINCE("26.11") Pair final {
    static_assert(!std::is_void_v<T> && !std::is_void_v<U>, "`Pair`: cannot hold `void`");
    static_assert(!std::is_reference_v<T> && !std::is_reference_v<U>, "`Pair`: cannot hold reference members");
    static_assert(!std::is_function_v<T> && !std::is_function_v<U>,
        "`Pair`: cannot hold function types; store a function pointer instead");

    static_assert(!std::is_abstract_v<T> && !std::is_abstract_v<U>,
        "`Pair`: cannot hold an abstract class; store a pointer or `violet::experimental::Own<T>`");

    static_assert(!std::is_array_v<T> && !std::is_array_v<U>,
        "`Pair`: doesn't support raw array members; use `std::array<T, N>` or `violet::experimental::Slice<T, N>`");

    static_assert(std::is_destructible_v<T> && std::is_destructible_v<U>, "`Pair`: members must be destructible");

    /// The type of [`Pair::First`]; an alias of `T`, named like [`std::pair::first_type`].
    using first_type = T;

    /// The type of [`Pair::Second`]; an alias of `U`, named like [`std::pair::second_type`].
    using second_type = U;

    /// The first value.
    VIOLET_NO_UNIQUE_ADDRESS T First{};

    /// The second value.
    VIOLET_NO_UNIQUE_ADDRESS U Second{};

    /// Constructs a `Pair` with both members value-initialized.
    ///
    /// Only available when both `T` and `U` are default-initializable.
    ///
    /// ## Example
    /// ```cpp
    /// violet::experimental::Pair<int, String> pair;
    /// VIOLET_ASSERT0(pair.First == 0 && pair.Second.empty());
    /// ```
    constexpr VIOLET_IMPLICIT Pair() noexcept(
        std::is_nothrow_default_constructible_v<T> && std::is_nothrow_default_constructible_v<U>)
        requires(std::default_initializable<T> && std::default_initializable<U>)
    = default;

    /// Constructs a `Pair` by copying `first` and `second`.
    ///
    /// This is the overload used when the arguments already have exactly the types
    /// `T` and `U`, and it lets brace initialization like `Pair<String, int> p = { s, 1 };`
    /// work.
    ///
    /// @param first the value to copy into [`Pair::First`]
    /// @param second the value to copy into [`Pair::Second`]
    constexpr VIOLET_EXPLICIT(!std::convertible_to<const T&, T> || !std::convertible_to<const U&, U>)
        Pair(const T& first, const U& second) noexcept(
            std::is_nothrow_copy_constructible_v<T> && std::is_nothrow_copy_constructible_v<U>)
        requires(std::copy_constructible<T> && std::copy_constructible<U>)
        : First(first)
        , Second(second)
    {
    }

    /// Constructs a `Pair` by forwarding `first` to `T`'s constructor and `second` to `U`'s.
    ///
    /// Rvalues are moved in, and arguments of other types are converted, so
    /// `Pair<String, Int64>("key", 1)` builds the `String` straight from the string
    /// literal without a temporary `String`.
    ///
    /// ## Example
    /// ```cpp
    /// String name = "violet";
    /// violet::experimental::Pair<String, std::vector<int>> pair(VIOLET_MOVE(name), std::vector<int>{ 1, 2, 3 });
    /// ```
    ///
    /// @param first the argument used to construct [`Pair::First`]
    /// @param second the argument used to construct [`Pair::Second`]
    template<typename X = T, typename Y = U>
        requires(std::constructible_from<T, X> && std::constructible_from<U, Y>)
    constexpr VIOLET_EXPLICIT(!std::convertible_to<X, T> || !std::convertible_to<Y, U>) Pair(
        X&& first, Y&& second) noexcept(std::is_nothrow_constructible_v<T, X> && std::is_nothrow_constructible_v<U, Y>)
        : First(VIOLET_FWD(X, first))
        , Second(VIOLET_FWD(Y, second))
    {
    }

    /// Converts a `Pair<X, Y>` into a `Pair<T, U>` by copying each member.
    ///
    /// ## Example
    /// ```cpp
    /// violet::experimental::Pair<const char*, int> raw("id", 7);
    /// violet::experimental::Pair<String, Int64> owned = raw;
    /// ```
    ///
    /// @param other the pair to convert from
    template<typename X, typename Y>
        requires(std::constructible_from<T, const X&> && std::constructible_from<U, const Y&>)
    constexpr VIOLET_EXPLICIT(!std::convertible_to<const X&, T> || !std::convertible_to<const Y&, U>)
        Pair(const Pair<X, Y>& other) noexcept(
            std::is_nothrow_constructible_v<T, const X&> && std::is_nothrow_constructible_v<U, const Y&>)
        : First(other.First)
        , Second(other.Second)
    {
    }

    /// Converts a `Pair<X, Y>` into a `Pair<T, U>` by moving each member.
    /// @param other the pair to convert from; its members are left in a moved-from state
    template<typename X, typename Y>
        requires(std::constructible_from<T, X> && std::constructible_from<U, Y>)
    constexpr VIOLET_EXPLICIT(!std::convertible_to<X, T> || !std::convertible_to<Y, U>) Pair(
        Pair<X, Y>&& other) noexcept(std::is_nothrow_constructible_v<T, X> && std::is_nothrow_constructible_v<U, Y>)
        : First(VIOLET_MOVE(other.First))
        , Second(VIOLET_MOVE(other.Second))
    {
    }

#if VIOLET_FEATURE(BACKWARDS_STL_PAIR)
    /// Converts a [`std::pair<X, Y>`] into a `Pair<T, U>` by copying each member.
    ///
    /// `other.first` becomes [`Pair::First`] and `other.second` becomes [`Pair::Second`].
    ///
    /// ## Remarks
    /// Only available when the `BACKWARDS_STL_PAIR` feature is enabled.
    ///
    /// ## Example
    /// ```cpp
    /// #include <violet/Experimental/Pair.h>
    /// #include <map>
    ///
    /// std::map<String, int> scores{ { "noel", 42 } };
    ///
    /// violet::experimental::Pair<String, Int64> best = *scores.begin();
    /// VIOLET_ASSERT0(best.First == "noel" && best.Second == 42);
    /// ```
    ///
    /// @param other the `std::pair` to convert from
    template<typename X, typename Y>
        requires(std::constructible_from<T, const X&> && std::constructible_from<U, const Y&>)
    constexpr VIOLET_EXPLICIT(!std::convertible_to<const X&, T> || !std::convertible_to<const Y&, U>)
        Pair(const std::pair<X, Y>& other) noexcept(
            std::is_nothrow_constructible_v<T, const X&> && std::is_nothrow_constructible_v<U, const Y&>)
        : First(other.first)
        , Second(other.second)
    {
    }

    /// Converts a [`std::pair<X, Y>`] into a `Pair<T, U>` by moving each member.
    ///
    /// ## Remarks
    /// Only available when the `BACKWARDS_STL_PAIR` feature is enabled.
    ///
    /// ## Example
    /// ```cpp
    /// #include <violet/Experimental/Pair.h>
    ///
    /// std::pair<String, std::vector<int>> raw{ "primes", { 2, 3, 5 } };
    ///
    /// violet::experimental::Pair<String, std::vector<int>> pair = VIOLET_MOVE(raw);
    /// VIOLET_ASSERT0(pair.Second.size() == 3);
    /// ```
    ///
    /// @param other the `std::pair` to convert from; its members are left in a moved-from state
    template<typename X, typename Y>
        requires(std::constructible_from<T, X> && std::constructible_from<U, Y>)
    constexpr VIOLET_EXPLICIT(!std::convertible_to<X, T> || !std::convertible_to<Y, U>)
        Pair(std::pair<X, Y>&& other) noexcept(
            std::is_nothrow_constructible_v<T, X> && std::is_nothrow_constructible_v<U, Y>)
        : First(VIOLET_MOVE(other.first))
        , Second(VIOLET_MOVE(other.second))
    {
    }
#endif

    /// Creates a `Pair` from `first` and `second`.
    ///
    /// ## Remarks
    /// The result type passes `T` and `U` through `std::unwrap_ref_decay_t`, mirroring
    /// [`std::make_pair`].
    ///
    /// @param first the value to move into [`Pair::First`]
    /// @param second the value to move into [`Pair::Second`]
    /// @returns the new pair.
    constexpr static auto New(T first, U second) -> Pair<std::unwrap_ref_decay_t<T>, std::unwrap_ref_decay_t<U>>
    {
        return Pair(VIOLET_MOVE(first), VIOLET_MOVE(second));
    }

    /// Swaps the contents of this pair with `other`, member by member.
    /// @param other the pair to swap with
    constexpr void swap(Pair& other) noexcept(std::is_nothrow_swappable_v<T> && std::is_nothrow_swappable_v<U>)
        requires(std::swappable<T> && std::swappable<U>)
    {
        std::ranges::swap(this->First, other.First);
        std::ranges::swap(this->Second, other.Second);
    }

    /// Swaps the contents of `lhs` and `rhs`; found by argument-dependent lookup.
    /// @param lhs the first pair
    /// @param rhs the second pair
    constexpr friend void swap(Pair& lhs, Pair& rhs) noexcept(noexcept(lhs.swap(rhs)))
        requires(std::swappable<T> && std::swappable<U>)
    {
        lhs.swap(rhs);
    }

    /// Returns a new `Pair` whose first member is `fun(First)` and whose second member
    /// is a copy of `Second`.
    ///
    /// The ref-qualified overloads decide how the members are handed over:
    /// - On an lvalue (`&` / `const&`), `fun` receives `First` by reference, `Second` is
    ///   copied, and this pair is left unchanged.
    /// - On an rvalue (`&&` / `const&&`), `First` is moved into `fun` and `Second` is moved
    ///   into the result.
    ///
    /// ## Remarks
    /// The result's first type is exactly what `fun` returns, so `fun` must return an
    /// object type. Returning a reference or `void` trips `Pair`'s `static_assert`s.
    ///
    /// ## Example
    /// ```cpp
    /// violet::experimental::Pair<String, int> pair("violet", 3);
    ///
    /// auto lengths = pair.MapFirst([](const String& s) { return s.size(); });
    /// VIOLET_ASSERT0(lengths.First == 6 && lengths.Second == 3);
    ///
    /// // Consumes `pair`, moving the string into the lambda.
    /// auto upper = VIOLET_MOVE(pair).MapFirst([](String s) {
    ///     std::ranges::transform(s, s.begin(), [](char c) { return static_cast<char>(std::toupper(c)); });
    ///     return s;
    /// });
    /// ```
    ///
    /// @param fun the function to apply to [`Pair::First`]
    /// @returns a `Pair` of `fun`'s result and [`Pair::Second`].
    template<typename Fun>
        requires callable<Fun, T&>
    [[nodiscard]]
    constexpr auto MapFirst(Fun&& fun)
        & VIOLET_NOEXCEPT_FUN(fun, T&) -> decltype(auto)
    {
        using return_type = std::invoke_result_t<Fun, T&>;
        return Pair<return_type, second_type>(std::invoke(VIOLET_FWD(Fun, fun), this->First), this->Second);
    }

    /// @see Pair::MapFirst(Fun&&) &
    template<typename Fun>
        requires callable<Fun, const T&>
    [[nodiscard]]
    NOELDOC_SEE("violet::experimental::Pair<T, U>::MapFirst<Fun>(Fun&&) &") constexpr auto MapFirst(
        Fun&& fun) const& VIOLET_NOEXCEPT_FUN(fun, const T&) -> decltype(auto)
    {
        using return_type = std::invoke_result_t<Fun, const T&>;
        return Pair<return_type, second_type>(std::invoke(VIOLET_FWD(Fun, fun), this->First), this->Second);
    }

    /// @see Pair::MapFirst(Fun&&) &
    template<typename Fun>
        requires callable<Fun, T>
    [[nodiscard]]
    NOELDOC_SEE("violet::experimental::Pair<T, U>::MapFirst<Fun>(Fun&&) &") constexpr auto MapFirst(Fun&& fun)
        && VIOLET_NOEXCEPT_FUN(fun, T) -> decltype(auto)
    {
        using return_type = std::invoke_result_t<Fun, T>;
        return Pair<return_type, second_type>(
            std::invoke(VIOLET_FWD(Fun, fun), VIOLET_MOVE(this->First)), VIOLET_MOVE(this->Second));
    }

    /// @see Pair::MapFirst(Fun&&) &
    template<typename Fun>
        requires callable<Fun, const T>
    [[nodiscard]]
    NOELDOC_SEE("violet::experimental::Pair<T, U>::MapFirst<Fun>(Fun&&) &") constexpr auto MapFirst(
        Fun&& fun) const&& VIOLET_NOEXCEPT_FUN(fun, const T) -> decltype(auto)
    {
        using return_type = std::invoke_result_t<Fun, const T>;
        return Pair<return_type, second_type>(
            std::invoke(VIOLET_FWD(Fun, fun), VIOLET_MOVE(this->First)), VIOLET_MOVE(this->Second));
    }

    /// Returns a new `Pair` whose first member is a copy of `First` and whose second
    /// member is `fun(Second)`.
    ///
    /// This is the mirror image of [`Pair::MapFirst`]: on an lvalue `fun` receives `Second`
    /// by reference and `First` is copied; on an rvalue both are moved.
    ///
    /// ## Remarks
    /// The result's second type is exactly what `fun` returns, so `fun` must return an
    /// object type. Returning a reference or `void` trips `Pair`'s `static_assert`s.
    ///
    /// ## Example
    /// ```cpp
    /// violet::experimental::Pair<String, int> entry("retries", 3);
    ///
    /// auto bumped = entry.MapSecond([](int n) { return n + 1; });
    /// VIOLET_ASSERT0(bumped.First == "retries" && bumped.Second == 4);
    /// ```
    ///
    /// @param fun the function to apply to [`Pair::Second`]
    /// @returns a `Pair` of [`Pair::First`] and `fun`'s result.
    template<typename Fun>
        requires callable<Fun, U&>
    [[nodiscard]]
    constexpr auto MapSecond(Fun&& fun)
        & VIOLET_NOEXCEPT_FUN(fun, U&) -> decltype(auto)
    {
        using return_type = std::invoke_result_t<Fun, U&>;
        return Pair<first_type, return_type>(this->First, std::invoke(VIOLET_FWD(Fun, fun), this->Second));
    }

    /// @see Pair::MapSecond(Fun&&) &
    template<typename Fun>
        requires callable<Fun, const U&>
    [[nodiscard]]
    NOELDOC_SEE("violet::experimental::Pair<T, U>::MapSecond<Fun>(Fun&&) &") constexpr auto MapSecond(
        Fun&& fun) const& VIOLET_NOEXCEPT_FUN(fun, const U&) -> decltype(auto)
    {
        using return_type = std::invoke_result_t<Fun, const U&>;
        return Pair<first_type, return_type>(this->First, std::invoke(VIOLET_FWD(Fun, fun), this->Second));
    }

    /// @see Pair::MapSecond(Fun&&) &
    template<typename Fun>
        requires callable<Fun, U>
    [[nodiscard]]
    NOELDOC_SEE("violet::experimental::Pair<T, U>::MapSecond<Fun>(Fun&&) &") constexpr auto MapSecond(Fun&& fun)
        && VIOLET_NOEXCEPT_FUN(fun, U) -> decltype(auto)
    {
        using return_type = std::invoke_result_t<Fun, U>;
        return Pair<first_type, return_type>(
            VIOLET_MOVE(this->First), std::invoke(VIOLET_FWD(Fun, fun), VIOLET_MOVE(this->Second)));
    }

    /// @see Pair::MapSecond(Fun&&) &
    template<typename Fun>
        requires callable<Fun, const U>
    [[nodiscard]]
    NOELDOC_SEE("violet::experimental::Pair<T, U>::MapSecond<Fun>(Fun&&) &") constexpr auto MapSecond(
        Fun&& fun) const&& VIOLET_NOEXCEPT_FUN(fun, const U) -> decltype(auto)
    {
        using return_type = std::invoke_result_t<Fun, const U>;
        return Pair<first_type, return_type>(
            VIOLET_MOVE(this->First), std::invoke(VIOLET_FWD(Fun, fun), VIOLET_MOVE(this->Second)));
    }

#if VIOLET_FEATURE(BACKWARDS_STL_PAIR)
    /// Converts this `Pair` into a [`std::pair<X, Y>`] by copying each member.
    ///
    /// ## Remarks
    /// Only available when the [Backwards STL feature] is enabled.
    ///
    /// [Backwards STL feature]: #
    ///
    /// ## Example
    /// ```cpp
    /// #include <violet/Experimental/Pair.h>
    /// #include <map>
    ///
    /// violet::experimental::Pair<std::string, int> entry("Noel Towa", 69);
    /// std::map<std::string, int> scores;
    /// scores.insert(entry);
    ///
    /// std::pair<std::string, int64_t> widened(entry);
    /// VIOLET_ASSERT0(widened.first == "Noel Towa" && widened.second == 22);
    /// ```
    ///
    /// @returns a `std::pair` holding copies of [`Pair::First`] and [`Pair::Second`].
    template<typename X, typename Y>
        requires(std::constructible_from<X, const T&> && std::constructible_from<Y, const U&>)
    NOELDOC_SINCE("current")
    constexpr VIOLET_EXPLICIT(!std::convertible_to<const T&, X> || !std::convertible_to<const U&, Y>)
    operator std::pair<X, Y>() const& noexcept(
        std::is_nothrow_constructible_v<X, const T&> && std::is_nothrow_constructible_v<Y, const U&>)
    {
        return std::pair<X, Y>(this->First, this->Second);
    }

    /// Converts this `Pair` into a [`std::pair<X, Y>`] by moving each member.
    ///
    /// ## Remarks
    /// Only available when the [Backwards STL feature] is enabled.
    ///
    /// [Backwards STL feature]: #
    ///
    /// ## Example
    /// ```cpp
    /// #include <violet/Experimental/Pair.h>
    ///
    /// violet::experimental::Pair<std::string, std::vector<int>> pair("primes", std::vector<int>{2, 3, 5});
    /// std::pair<String, std::vector<int>> raw = VIOLET_MOVE(pair);
    ///
    /// VIOLET_ASSERT0(raw.second.size() == 3);
    /// ```
    ///
    /// @returns a `std::pair` holding [`Pair::First`] and [`Pair::Second`]; this pair's
    ///          members are left in a moved-from state.
    template<typename X, typename Y>
        requires(std::constructible_from<X, T &&> && std::constructible_from<Y, U &&>)
    NOELDOC_SINCE("current")
    constexpr VIOLET_EXPLICIT(!std::convertible_to<T&&, X> || !std::convertible_to<U&&, Y>)
    operator std::pair<X, Y>() && noexcept(
        std::is_nothrow_constructible_v<X, T&&> && std::is_nothrow_constructible_v<Y, U&&>)
    {
        return std::pair<X, Y>(VIOLET_MOVE(this->First), VIOLET_MOVE(this->Second));
    }
#endif
};

template<typename First, typename Second>
Pair(First, Second) -> Pair<First, Second>;

#if VIOLET_FEATURE(BACKWARDS_STL_PAIR)
/// Deduces `Pair<X, Y>` from a [`std::pair<X, Y>`], so `Pair p = std::pair{ 1, 2.0 };` works.
///
/// ## Remarks
/// Only available when the `BACKWARDS_STL_PAIR` feature is enabled.
template<typename X, typename Y>
Pair(std::pair<X, Y>) -> Pair<X, Y>;
#endif

template<typename T1, typename T2, typename U1, typename U2>
    requires(std::equality_comparable_with<T1, U1> && std::equality_comparable_with<T2, U2>)
constexpr auto operator==(const Pair<T1, T2>& lhs, const Pair<U1, U2>& rhs) -> bool
{
    return lhs.First == rhs.First && lhs.Second == rhs.Second;
}

template<typename T1, typename T2, typename U1, typename U2>
    requires(std::three_way_comparable_with<T1, U1> && std::three_way_comparable_with<T2, U2>)
constexpr auto operator<=>(const Pair<T1, T2>& lhs, const Pair<U1, U2>& rhs)
    -> std::common_comparison_category_t<std::compare_three_way_result_t<T1, U1>,
        std::compare_three_way_result_t<T2, U2>>
{
    if (auto cmp = lhs.First <=> rhs.First; cmp != 0) {
        return cmp;
    }

    return lhs.Second <=> rhs.Second;
}

template<UInt I, typename T, typename U>
    requires(I < 2)
constexpr auto get(Pair<T, U>& pair) noexcept -> std::conditional_t<I == 0, T, U>&
{
    if constexpr (I == 0) {
        return pair.First;
    } else {
        return pair.Second;
    }
}

template<UInt I, typename T, typename U>
    requires(I < 2)
constexpr auto get(const Pair<T, U>& pair) noexcept -> const std::conditional_t<I == 0, T, U>&
{
    if constexpr (I == 0) {
        return pair.First;
    } else {
        return pair.Second;
    }
}

template<UInt I, typename T, typename U>
    requires(I < 2)
constexpr auto get(Pair<T, U>&& pair) noexcept -> std::conditional_t<I == 0, T, U>&&
{
    if constexpr (I == 0) {
        return VIOLET_MOVE(pair.First);
    } else {
        return VIOLET_MOVE(pair.Second);
    }
}

template<UInt I, typename T, typename U>
    requires(I < 2)
constexpr auto get(const Pair<T, U>&& pair) noexcept -> const std::conditional_t<I == 0, T, U>&&
{
    if constexpr (I == 0) {
        return VIOLET_MOVE(pair.First);
    } else {
        return VIOLET_MOVE(pair.Second);
    }
}

template<typename X, typename T, typename U>
    requires(std::same_as<X, T> != std::same_as<X, U>)
constexpr auto get(Pair<T, U>& pair) noexcept -> X&
{
    return get<std::same_as<X, T> ? 0 : 1>(pair);
}

template<typename X, typename T, typename U>
    requires(std::same_as<X, T> != std::same_as<X, U>)
constexpr auto get(const Pair<T, U>& pair) noexcept -> const X&
{
    return get<std::same_as<X, T> ? 0 : 1>(pair);
}

template<typename X, typename T, typename U>
    requires(std::same_as<X, T> != std::same_as<X, U>)
constexpr auto get(Pair<T, U>&& pair) noexcept -> X&&
{
    return get<std::same_as<X, T> ? 0 : 1>(VIOLET_MOVE(pair));
}

template<typename X, typename T, typename U>
    requires(std::same_as<X, T> != std::same_as<X, U>)
constexpr auto get(const Pair<T, U>&& pair) noexcept -> const X&&
{
    return get<std::same_as<X, T> ? 0 : 1>(VIOLET_MOVE(pair));
}

} // namespace violet::experimental

template<typename First, typename Second>
    requires(violet::formattable<First, char> && violet::formattable<Second, char>)
struct std::formatter<violet::experimental::Pair<First, Second>, char> final: public std::formatter<violet::String> {
    constexpr formatter() noexcept = default;

    template<typename FormatCx>
    auto format(const violet::experimental::Pair<First, Second>& pair, FormatCx& cx) const
    {
        // formats as '{<first>, <second>}'
        return std::formatter<violet::String>::format(std::format("{{{}, {}}}", pair.First, pair.Second), cx);
    }
};

#if VIOLET_FEATURE(BACKWARDS_STL_PAIR)
template<typename First, typename Second>
struct std::tuple_size<violet::experimental::Pair<First, Second>>: public std::integral_constant<violet::UInt, 2> { };

template<violet::UInt I, typename First, typename Second>
struct std::tuple_element<I, violet::experimental::Pair<First, Second>> {
    static_assert(I < 2, "`Pair` only consists of two types");
};

template<typename First, typename Second>
struct std::tuple_element<0L, violet::experimental::Pair<First, Second>> {
    using type = First;
};

template<typename First, typename Second>
struct std::tuple_element<1L, violet::experimental::Pair<First, Second>> {
    using type = Second;
};
#endif
