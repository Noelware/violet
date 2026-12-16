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

TEST(ResultErr, ConstructFromConvertibleArgument)
{
    Err<String> error("failed");
    EXPECT_EQ(error.Error(), "failed");
}

TEST(ResultErr, DeducesFromValue)
{
    Err error(String("failed"));

    static_assert(std::same_as<decltype(error), Err<String>>);
    EXPECT_EQ(error.Error(), "failed");
}

TEST(ResultErr, ConstructInPlace)
{
    Err<String> error(5, 'x');

    EXPECT_EQ(error.Error(), "xxxxx");
}

TEST(ResultErr, ConvertingCopy)
{
    const Err<Int32> inner(42);
    Err<Int64> outer = inner;

    EXPECT_EQ(outer.Error(), 42L);
    EXPECT_EQ(inner.Error(), 42);
}

TEST(ResultErr, ConvertingMove)
{
    Err<std::unique_ptr<Int32>> inner(std::make_unique<Int32>(5));
    Err<std::shared_ptr<Int32>> outer = VIOLET_MOVE(inner);

    ASSERT_NE(outer.Error(), nullptr);
    EXPECT_EQ(*outer.Error(), 5);
}

TEST(ResultErr, ErrorRefQualifiers)
{
    Err<String> error("hello");

    static_assert(std::same_as<decltype(error.Error()), String&>);
    static_assert(std::same_as<decltype(std::as_const(error).Error()), const String&>);
    static_assert(std::same_as<decltype(VIOLET_MOVE(error).Error()), String&&>);

    String moved = VIOLET_MOVE(error).Error();
    EXPECT_EQ(moved, "hello");
}

TEST(ResultErr, IntoResult)
{
    Result<String, Int64> res = Err<Int32>(42);

    ASSERT_FALSE(res);
    EXPECT_EQ(res.Error(), 42L);
}

TEST(ResultErr, Format)
{
    EXPECT_EQ(std::format("{}", Err(String("boom"))), "boom");
}

#if VIOLET_REQUIRE_STL(202302L) && VIOLET_FEATURE(BACKWARDS_STL_EXPECTED)
TEST(ResultErr, FromUnexpected)
{
    Err<String> error = std::unexpected(String("unexpected"));
    EXPECT_EQ(error.Error(), "unexpected");

    Err deduced(std::unexpected(String("deduced")));
    static_assert(std::same_as<decltype(deduced), Err<String>>);
    EXPECT_EQ(deduced.Error(), "deduced");
}

TEST(ResultErr, IntoExpectedAndUnexpected)
{
    std::unexpected<String> unexpected = Err(String("fail"));
    EXPECT_EQ(unexpected.error(), "fail");

    auto open = []() -> std::expected<Int32, String> { return Err(String("no such file")); };
    auto result = open();

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), "no such file");
}
#endif

// Implicit only when the element conversion is.
static_assert(std::is_convertible_v<Err<Int32>, Err<Int64>>);
static_assert(std::is_constructible_v<Err<Vec<Int32>>, Err<UInt>>);
static_assert(!std::is_convertible_v<Err<UInt>, Err<Vec<Int32>>>);

// `Err` never converts to `E`, and isn't default-constructible.
static_assert(!std::is_convertible_v<Err<Int32>, Int32>);
static_assert(!std::is_default_constructible_v<Err<Int32>>);

// Deducing from an existing `Err` copies it instead of nesting.
static_assert(std::same_as<decltype(Err(std::declval<Err<Int32>&>())), Err<Int32>>);

namespace {

consteval auto ConstructAndAccess() -> bool
{
    constexpr Err error(42);
    return error.Error() == 42;
}

static_assert(ConstructAndAccess());

consteval auto ConvertInConstexpr() -> bool
{
    Err<Int64> wide = Err<Int32>(7);
    return wide.Error() == 7;
}

static_assert(ConvertInConstexpr());

} // namespace
} // namespace violet
