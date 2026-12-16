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

#include <gtest/gtest.h>
#include <violet/Container/Result.h>

#include <format>
#include <memory>

namespace violet {

TEST(ResultOk, ConstructFromConvertibleArgument)
{
    Ok<String> ok("hi");
    EXPECT_EQ(ok.Value(), "hi");
}

TEST(ResultOk, DeducesDecayedType)
{
    Ok number(42);
    Ok text("text");

    static_assert(std::same_as<decltype(number), Ok<Int32>>);
    static_assert(std::same_as<decltype(text), Ok<const char*>>);
    EXPECT_EQ(number.Value(), 42);
}

TEST(ResultOk, ConstructInPlace)
{
    Ok<std::pair<String, Int32>> ok(String("answer"), 42);

    EXPECT_EQ(ok.Value().first, "answer");
    EXPECT_EQ(ok.Value().second, 42);
}

TEST(ResultOk, ConvertingCopy)
{
    const Ok<Int32> small(42);
    Ok<Int64> wide = small;

    EXPECT_EQ(wide.Value(), 42L);
    EXPECT_EQ(small.Value(), 42);
}

TEST(ResultOk, ConvertingMove)
{
    Ok<std::unique_ptr<Int32>> owner(std::make_unique<Int32>(5));
    Ok<std::shared_ptr<Int32>> shared = VIOLET_MOVE(owner);

    ASSERT_NE(shared.Value(), nullptr);
    EXPECT_EQ(*shared.Value(), 5);
}

TEST(ResultOk, ValueRefQualifiers)
{
    Ok<String> ok("hello");

    static_assert(std::same_as<decltype(ok.Value()), String&>);
    static_assert(std::same_as<decltype(std::as_const(ok).Value()), const String&>);
    static_assert(std::same_as<decltype(VIOLET_MOVE(ok).Value()), String&&>);

    String moved = VIOLET_MOVE(ok).Value();
    EXPECT_EQ(moved, "hello");
}

TEST(ResultOk, IntoResult)
{
    Result<Int64, String> res = Ok<Int32>(42);

    ASSERT_TRUE(res) << res.Error();
    EXPECT_EQ(*res, 42L);
}

TEST(ResultOk, Format)
{
    EXPECT_EQ(std::format("{}", Ok(String("fine"))), "fine");
}

#if VIOLET_REQUIRE_STL(202302L) && VIOLET_FEATURE(BACKWARDS_STL_EXPECTED)
TEST(ResultOk, IntoExpected)
{
    auto half = [](Int32 value) -> std::expected<Int32, String> { return Ok(value / 2); };
    auto result = half(84);

    ASSERT_TRUE(result.has_value()) << result.error();
    EXPECT_EQ(*result, 42);

    std::expected<String, Int32> moved = Ok(String("moved"));
    ASSERT_TRUE(moved.has_value());
    EXPECT_EQ(*moved, "moved");
}
#endif

// Implicit only when the element conversion is.
static_assert(std::is_convertible_v<Ok<Int32>, Ok<Int64>>);
static_assert(std::is_constructible_v<Ok<Vec<Int32>>, Ok<UInt>>);
static_assert(!std::is_convertible_v<Ok<UInt>, Ok<Vec<Int32>>>);

// `Ok` never converts to `T`, and isn't default-constructible.
static_assert(!std::is_convertible_v<Ok<Int32>, Int32>);
static_assert(!std::is_default_constructible_v<Ok<Int32>>);

// Deducing from an existing `Ok` copies it instead of nesting.
static_assert(std::same_as<decltype(Ok(std::declval<Ok<Int32>&>())), Ok<Int32>>);

namespace {

consteval auto ConstructAndAccess() -> bool
{
    constexpr Ok ok(42);
    return ok.Value() == 42;
}

static_assert(ConstructAndAccess());

consteval auto ConvertInConstexpr() -> bool
{
    Ok<Int64> wide = Ok<Int32>(7);
    return wide.Value() == 7;
}

static_assert(ConvertInConstexpr());

} // namespace
} // namespace violet
