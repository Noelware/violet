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
#include <sstream>

namespace violet {
namespace {

struct Widget final {
    String Name;
    Int32 Size = 0;
};

struct Base {
    Int32 Tag = 0;
};

struct Derived final: Base { };

struct CopyCounter final {
    static inline Int32 Copies = 0;
    Int32 Value = 0;

    CopyCounter() = default;
    VIOLET_EXPLICIT CopyCounter(Int32 value)
        : Value(value)
    {
    }

    CopyCounter(const CopyCounter& other)
        : Value(other.Value)
    {
        ++Copies;
    }

    CopyCounter(CopyCounter&&) noexcept = default;

    auto operator=(const CopyCounter& other) -> CopyCounter&
    {
        ++Copies;
        this->Value = other.Value;
        return *this;
    }

    auto operator=(CopyCounter&&) noexcept -> CopyCounter& = default;
    ~CopyCounter() = default;
};

} // namespace

VIOLET_DIAGNOSTIC_PUSH

#if VIOLET_COMPILER(CLANG) || VIOLET_COMPILER(GCC)
VIOLET_DIAGNOSTIC_IGNORE("-Wself-move")
VIOLET_DIAGNOSTIC_IGNORE("-Wself-assign-overloaded")
#endif

TEST(Result, ConstructFromValue)
{
    Result<Int32, String> res = 42;

    ASSERT_TRUE(res) << res.Error();
    EXPECT_EQ(*res, 42);
}

TEST(Result, ConstructFromOk)
{
    Result<Int32, String> res = Ok(42);

    ASSERT_TRUE(res) << res.Error();
    EXPECT_EQ(*res, 42);
}

TEST(Result, ConstructFromConvertibleOk)
{
    Result<Int64, String> res = Ok<Int32>(42);

    ASSERT_TRUE(res) << res.Error();
    EXPECT_EQ(*res, 42L);
}

TEST(Result, ConstructFromErr)
{
    Result<Int32, String> res = Err(String("bad"));

    ASSERT_FALSE(res);
    EXPECT_EQ(res.Error(), "bad");
}

TEST(Result, ConstructFromConvertibleErrLvalue)
{
    Err<Int32> inner(42);
    Result<String, Int64> res(inner);

    ASSERT_FALSE(res);
    EXPECT_EQ(res.Error(), 42L);
}

TEST(Result, ConstructFromConvertibleErrRvalue)
{
    Result<String, Int64> res(Err<Int32>(42));

    ASSERT_FALSE(res);
    EXPECT_EQ(res.Error(), 42L);
}

TEST(Result, ConstructInPlace)
{
    Result<String, Int32> ok(std::in_place_index<0>, 5, 'x');
    ASSERT_TRUE(ok) << ok.Error();
    EXPECT_EQ(*ok, "xxxxx");

    Result<Int32, String> err(std::in_place_index<1>, 3, 'e');
    ASSERT_FALSE(err);
    EXPECT_EQ(err.Error(), "eee");
}

TEST(Result, ConstructLargeValue)
{
    struct Big final {
        Int32 Data[256] = {};
    };

    Big big;
    big.Data[0] = 42;
    big.Data[255] = 99;

    Result<Big, String> res = big;

    ASSERT_TRUE(res) << res.Error();
    EXPECT_EQ(res->Data[0], 42);
    EXPECT_EQ(res->Data[255], 99);
}

TEST(Result, ConstructMoveOnly)
{
    Result<std::unique_ptr<Int32>, String> res = std::make_unique<Int32>(42);

    ASSERT_TRUE(res) << res.Error();
    ASSERT_NE(*res, nullptr);
    EXPECT_EQ(**res, 42);

    auto owned = VIOLET_MOVE(res).Unwrap();
    EXPECT_EQ(*owned, 42);
}

// The value constructor is `explicit` exactly when `U` only explicitly converts to `T`.
static_assert(std::is_convertible_v<Int32, Result<Int64, String>>);
static_assert(std::is_constructible_v<Result<Vec<Int32>, String>, UInt>);
static_assert(!std::is_convertible_v<UInt, Result<Vec<Int32>, String>>);

// Errors never sneak in through the value constructor.
static_assert(!std::is_convertible_v<Int32, Result<String, Int32>>);

TEST(ResultConversion, CopiesValueAndError)
{
    const Result<Int32, Int32> ok = 42;
    Result<Int64, Int64> wideOk = ok;
    ASSERT_TRUE(wideOk) << wideOk.Error();
    EXPECT_EQ(*wideOk, 42L);

    const Result<Int32, Int32> err = Err(7);
    Result<Int64, Int64> wideErr = err;
    ASSERT_FALSE(wideErr);
    EXPECT_EQ(wideErr.Error(), 7L);
}

TEST(ResultConversion, MovesFromRvalue)
{
    Result<std::unique_ptr<Int32>, String> source = std::make_unique<Int32>(5);
    Result<std::shared_ptr<Int32>, String> shared = VIOLET_MOVE(source);

    ASSERT_TRUE(shared) << shared.Error();
    ASSERT_NE(*shared, nullptr);
    EXPECT_EQ(**shared, 5);
}

TEST(ResultConversion, Void)
{
    Result<void, Int32> err = Err(3);
    Result<void, Int64> wide = err;

    ASSERT_FALSE(wide);
    EXPECT_EQ(wide.Error(), 3L);

    Result<void, Int64> ok = Result<void, Int32>();
    EXPECT_TRUE(ok) << ok.Error();
}

TEST(ResultConversion, ReferenceToBase)
{
    Derived derived;
    derived.Tag = 9;

    Result<Derived&, String> source = derived;
    Result<Base&, String> base = source;

    ASSERT_TRUE(base) << base.Error();
    EXPECT_EQ(&*base, static_cast<Base*>(&derived));
    EXPECT_EQ(base->Tag, 9);
}

TEST(ResultConversion, ReturnWithBroaderErrorType)
{
    auto narrow = []() -> Result<String, Int32> { return Err(404); };
    auto broad = [&]() -> Result<String, Int64> { return narrow(); };

    auto res = broad();
    ASSERT_FALSE(res);
    EXPECT_EQ(res.Error(), 404L);
}

TEST(ResultConversion, NestedResultWrapsInsteadOfConverting)
{
    using Inner = Result<Int32, String>;

    Result<Inner, String> nested = Inner(Err(String("inner")));

    // The source becomes the outer value; it isn't unwrapped into the outer error.
    ASSERT_TRUE(nested) << nested.Error();
    ASSERT_FALSE(*nested);
    EXPECT_EQ(nested->Error(), "inner");
}

// Implicit only when both conversions are.
static_assert(std::is_convertible_v<Result<Int32, Int32>, Result<Int64, Int64>>);
static_assert(std::is_constructible_v<Result<Vec<Int32>, Int32>, Result<UInt, Int32>>);
static_assert(!std::is_convertible_v<Result<UInt, Int32>, Result<Vec<Int32>, Int32>>);

// `void` only converts from `void`, and a reference never binds into the source's storage.
static_assert(!std::is_constructible_v<Result<void, Int32>, Result<Int32, Int32>>);
static_assert(!std::is_constructible_v<Result<Int32, Int32>, Result<void, Int32>>);
static_assert(!std::is_constructible_v<Result<Int32&, Int32>, Result<Int32, Int32>&>);
static_assert(!std::is_constructible_v<Result<Derived&, Int32>, Result<Base&, Int32>>);

// Unrelated types don't convert.
static_assert(!std::is_constructible_v<Result<String, Int32>, Result<Int32, Int32>>);
static_assert(!std::is_constructible_v<Result<Int32, String>, Result<Int32, Int32>>);

TEST(Result, CopyConstruct)
{
    Result<Int32, String> ok = 42;
    Result<Int32, String> okCopy(ok);
    ASSERT_TRUE(okCopy) << okCopy.Error();
    EXPECT_EQ(*okCopy, 42);

    Result<Int32, String> err = Err(String("fail"));
    Result<Int32, String> errCopy(err);
    ASSERT_FALSE(errCopy);
    EXPECT_EQ(errCopy.Error(), "fail");
}

TEST(Result, CopyAssignAcrossVariants)
{
    Result<String, String> ok = String("value");
    Result<String, String> err = Err(String("error"));

    Result<String, String> target = ok;
    target = err;
    ASSERT_FALSE(target);
    EXPECT_EQ(target.Error(), "error");

    target = ok;
    ASSERT_TRUE(target) << target.Error();
    EXPECT_EQ(*target, "value");
}

TEST(Result, MoveConstruct)
{
    Result<String, Int32> source = String("hello");
    Result<String, Int32> target(VIOLET_MOVE(source));

    ASSERT_TRUE(target) << target.Error();
    EXPECT_EQ(*target, "hello");
}

TEST(Result, MoveAssignAcrossVariants)
{
    Result<String, Int32> source = String("hello");
    Result<String, Int32> target = Err(1);

    target = VIOLET_MOVE(source);

    ASSERT_TRUE(target) << target.Error();
    EXPECT_EQ(*target, "hello");
}

TEST(Result, SelfAssign)
{
    Result<String, Int32> res = String("hello");

    res = res;
    ASSERT_TRUE(res) << res.Error();
    EXPECT_EQ(*res, "hello");

    res = VIOLET_MOVE(res);
    EXPECT_TRUE(res);
}

TEST(Result, Swap)
{
    Result<String, Int32> ok = String("value");
    Result<String, Int32> err = Err(7);

    swap(ok, err);

    ASSERT_FALSE(ok);
    EXPECT_EQ(ok.Error(), 7);
    ASSERT_TRUE(err) << err.Error();
    EXPECT_EQ(*err, "value");
}

// Trivial whenever both sides are.
static_assert(std::is_trivially_copyable_v<Result<Int32, Int32>>);
static_assert(!std::is_trivially_copyable_v<Result<String, Int32>>);
static_assert(!std::is_copy_constructible_v<Result<std::unique_ptr<Int32>, Int32>>);
static_assert(std::is_nothrow_move_constructible_v<Result<std::unique_ptr<Int32>, Int32>>);

TEST(Result, OkErrAndBool)
{
    Result<Int32, String> ok = 42;
    Result<Int32, String> err = Err(String("bad"));

    EXPECT_TRUE(ok.Ok());
    EXPECT_FALSE(ok.Err());
    EXPECT_TRUE(static_cast<bool>(ok));

    EXPECT_FALSE(err.Ok());
    EXPECT_TRUE(err.Err());
    EXPECT_FALSE(static_cast<bool>(err));
}

TEST(Result, ValueAndErrorRefQualifiers)
{
    Result<String, String> ok = String("hello");
    static_assert(std::same_as<decltype(ok.Value()), String&>);
    static_assert(std::same_as<decltype(std::as_const(ok).Value()), const String&>);
    static_assert(std::same_as<decltype(VIOLET_MOVE(ok).Value()), String&&>);

    String moved = VIOLET_MOVE(ok).Value();
    EXPECT_EQ(moved, "hello");

    Result<String, String> err = Err(String("fail"));
    static_assert(std::same_as<decltype(err.Error()), String&>);
    static_assert(std::same_as<decltype(VIOLET_MOVE(err).Error()), String&&>);
    EXPECT_EQ(std::as_const(err).Error(), "fail");
}

TEST(Result, DerefAndArrow)
{
    Result<Widget, String> res = Widget{.Name = "gear", .Size = 3};

    ASSERT_TRUE(res) << res.Error();
    EXPECT_EQ((*res).Size, 3);
    EXPECT_EQ(res->Name, "gear");

    res->Size = 4;
    EXPECT_EQ(res->Size, 4);
}

TEST(Result, OkAndErrAnd)
{
    Result<Int32, String> ok = 8;
    Result<Int32, String> err = Err(String("bad"));

    EXPECT_TRUE(ok.OkAnd([](Int32 value) { return value % 2 == 0; }));
    EXPECT_FALSE(ok.OkAnd([](Int32 value) { return value > 10; }));
    EXPECT_FALSE(err.OkAnd([](Int32) { return true; }));

    EXPECT_TRUE(err.ErrAnd([](const String& error) { return error == "bad"; }));
    EXPECT_FALSE(ok.ErrAnd([](const String&) { return true; }));
}

TEST(Result, MapOnOk)
{
    Result<String, Int32> res = String("violet");
    auto length = res.Map([](const String& str) { return str.size(); });

    static_assert(std::same_as<decltype(length), Result<std::size_t, Int32>>);
    ASSERT_TRUE(length) << length.Error();
    EXPECT_EQ(*length, 6U);
}

TEST(Result, MapOnErrSkipsFunction)
{
    Result<Int32, String> res = Err(String("fail"));

    bool called = false;
    auto mapped = res.Map([&](Int32 value) {
        called = true;
        return value;
    });

    EXPECT_FALSE(called);
    ASSERT_FALSE(mapped);
    EXPECT_EQ(mapped.Error(), "fail");
}

TEST(Result, MapChained)
{
    auto result = Result<Int32, String>(10).Map([](Int32 value) { return value * 2; }).Map([](Int32 value) {
        return value + 2;
    });

    ASSERT_TRUE(result) << result.Error();
    EXPECT_EQ(*result, 22);
}

TEST(Result, MapToVoid)
{
    Result<Int32, String> res = 42;

    Int32 seen = 0;
    auto mapped = res.Map([&](Int32 value) { seen = value; });

    static_assert(std::same_as<decltype(mapped), Result<void, String>>);
    EXPECT_TRUE(mapped) << mapped.Error();
    EXPECT_EQ(seen, 42);
}

TEST(Result, MapMovesFromRvalue)
{
    Result<std::unique_ptr<Int32>, String> res = std::make_unique<Int32>(5);
    auto doubled = VIOLET_MOVE(res).Map([](std::unique_ptr<Int32> ptr) { return *ptr * 2; });

    ASSERT_TRUE(doubled) << doubled.Error();
    EXPECT_EQ(*doubled, 10);
}

TEST(Result, MapErr)
{
    Result<Int32, Int32> err = Err(404);
    auto mapped = err.MapErr([](Int32 code) { return std::format("HTTP {}", code); });

    static_assert(std::same_as<decltype(mapped), Result<Int32, String>>);
    ASSERT_FALSE(mapped);
    EXPECT_EQ(mapped.Error(), "HTTP 404");

    Result<Int32, Int32> ok = 1;
    auto untouched = ok.MapErr([](Int32 code) { return std::format("HTTP {}", code); });
    ASSERT_TRUE(untouched) << untouched.Error();
    EXPECT_EQ(*untouched, 1);
}

TEST(Result, AndThenReturnsInnerResult)
{
    auto parse = [](Int32 value) -> Result<String, String> {
        if (value < 0) {
            return Err(String("negative"));
        }

        return std::to_string(value);
    };

    Result<Int32, String> positive = 42;
    auto chained = positive.AndThen(parse);

    // `AndThen` returns `fun`'s `Result` directly, not a `Result<Result<...>>`.
    static_assert(std::same_as<decltype(chained), Result<String, String>>);
    ASSERT_TRUE(chained) << chained.Error();
    EXPECT_EQ(*chained, "42");

    Result<Int32, String> negative = -1;
    auto failed = negative.AndThen(parse);
    ASSERT_FALSE(failed);
    EXPECT_EQ(failed.Error(), "negative");

    Result<Int32, String> err = Err(String("upstream"));
    auto skipped = err.AndThen(parse);
    ASSERT_FALSE(skipped);
    EXPECT_EQ(skipped.Error(), "upstream");
}

TEST(Result, OrElseRecovers)
{
    Result<Int32, String> err = Err(String("primary failed"));
    auto recovered = err.OrElse([](const String&) -> Result<Int32, Int32> { return 7; });

    static_assert(std::same_as<decltype(recovered), Result<Int32, Int32>>);
    ASSERT_TRUE(recovered) << recovered.Error();
    EXPECT_EQ(*recovered, 7);

    Result<Int32, String> ok = 1;
    bool called = false;
    auto kept = ok.OrElse([&](const String&) -> Result<Int32, Int32> {
        called = true;
        return 0;
    });

    EXPECT_FALSE(called);
    ASSERT_TRUE(kept) << kept.Error();
    EXPECT_EQ(*kept, 1);
}

TEST(Result, MapOr)
{
    Result<String, Int32> ok = String("violet");
    Result<String, Int32> err = Err(404);

    EXPECT_EQ(ok.MapOr(std::size_t{0}, [](const String& str) { return str.size(); }), 6U);
    EXPECT_EQ(err.MapOr(std::size_t{0}, [](const String& str) { return str.size(); }), 0U);

    std::size_t fallback = 99;
    auto value = err.MapOr(fallback, [](const String& str) { return str.size(); });
    static_assert(std::same_as<decltype(value), std::size_t>);
    EXPECT_EQ(value, 99U);
}

TEST(Result, MapOrElse)
{
    auto describe = [](const Result<Int32, Int32>& res) {
        return res.MapOrElse([](Int32 code) { return std::format("error {}", code); },
            [](Int32 value) { return std::format("ok {}", value); });
    };

    EXPECT_EQ(describe(Result<Int32, Int32>(21)), "ok 21");
    EXPECT_EQ(describe(Result<Int32, Int32>(Err(7))), "error 7");
}

TEST(Result, MapOrDefault)
{
    Result<Int32, String> ok = 21;
    Result<Int32, String> err = Err(String("fail"));

    EXPECT_EQ(ok.MapOrDefault([](Int32 value) { return value * 2; }), 42);
    EXPECT_EQ(err.MapOrDefault([](Int32 value) { return value * 2; }), 0);
}

TEST(Result, Flatten)
{
    using Inner = Result<Int32, String>;

    Result<Inner, String> okOk = Inner(42);
    auto flat = VIOLET_MOVE(okOk).Flatten();
    static_assert(std::same_as<decltype(flat), Inner>);
    ASSERT_TRUE(flat) << flat.Error();
    EXPECT_EQ(*flat, 42);

    const Result<Inner, String> okErr = Inner(Err(String("inner")));
    auto innerErr = okErr.Flatten();
    ASSERT_FALSE(innerErr);
    EXPECT_EQ(innerErr.Error(), "inner");

    Result<Inner, String> outerErr = Err(String("outer"));
    auto outer = VIOLET_MOVE(outerErr).Flatten();
    ASSERT_FALSE(outer);
    EXPECT_EQ(outer.Error(), "outer");
}

TEST(Result, InspectAndInspectErr)
{
    Result<Int32, String> ok = 42;
    Result<Int32, String> err = Err(String("fail"));

    Int32 seenValue = 0;
    String seenError;

    ok.Inspect([&](Int32 value) { seenValue = value; }).InspectErr([&](const String& error) { seenError = error; });
    EXPECT_EQ(seenValue, 42);
    EXPECT_TRUE(seenError.empty());

    seenValue = 0;
    err.Inspect([&](Int32 value) { seenValue = value; }).InspectErr([&](const String& error) { seenError = error; });
    EXPECT_EQ(seenValue, 0);
    EXPECT_EQ(seenError, "fail");
}

TEST(Result, InspectOnRvalueKeepsValue)
{
    Int32 seen = 0;
    auto res = Result<String, Int32>(String("kept")).Inspect([&](const String& str) {
        seen = static_cast<Int32>(str.size());
    });

    static_assert(std::same_as<decltype(res), Result<String, Int32>>);
    EXPECT_EQ(seen, 4);
    ASSERT_TRUE(res) << res.Error();
    EXPECT_EQ(*res, "kept");
}

TEST(Result, UnwrapAndExpectOnOk)
{
    Result<Int32, String> res = 42;

    EXPECT_EQ(res.Unwrap(), 42);
    EXPECT_EQ(res.Expect("checked above"), 42);
}

TEST(Result, UnwrapErrAndExpectErrOnErr)
{
    Result<Int32, String> res = Err(String("fail"));

    EXPECT_EQ(res.UnwrapErr(), "fail");
    EXPECT_EQ(res.ExpectErr("checked above"), "fail");
}

TEST(ResultDeathTest, UnwrapOnErrPanicsWithError)
{
    Result<Int32, String> res = Err(String("disk full"));
    EXPECT_DEATH(
        {
            panic::InstallDefaultPanicHook();
            static_cast<void>(res.Unwrap());
        },
        "Unwrap.*on an `Err` value: disk full");
}

TEST(ResultDeathTest, ExpectOnErrPanicsWithMessage)
{
    Result<Int32, String> res = Err(String("disk full"));
    EXPECT_DEATH(
        {
            panic::InstallDefaultPanicHook();
            static_cast<void>(res.Expect("config must load"));
        },
        "config must load: disk full");
}

TEST(ResultDeathTest, UnwrapErrOnOkPanicsWithValue)
{
    Result<Int32, String> res = 42;
    EXPECT_DEATH(
        {
            panic::InstallDefaultPanicHook();
            static_cast<void>(res.UnwrapErr());
        },
        "UnwrapErr.*on an `Ok` value: 42");
}

TEST(Result, UnwrapOr)
{
    Result<Int32, String> ok = 42;
    Result<Int32, String> err = Err(String("fail"));

    EXPECT_EQ(ok.UnwrapOr(0), 42);
    EXPECT_EQ(err.UnwrapOr(99), 99);

    Int32 fallback = 7;
    EXPECT_EQ(err.UnwrapOr(fallback), 7);
}

TEST(Result, UnwrapOrElse)
{
    Result<String, Int32> err = Err(404);
    auto value = err.UnwrapOrElse([](Int32 code) { return std::format("<missing: {}>", code); });

    EXPECT_EQ(value, "<missing: 404>");
}

TEST(Result, UnwrapOrDefault)
{
    Result<Int32, String> ok = 42;
    Result<Int32, String> err = Err(String("fail"));

    EXPECT_EQ(ok.UnwrapOrDefault(), 42);
    EXPECT_EQ(err.UnwrapOrDefault(), 0);
}

TEST(Result, UnwrapUnchecked)
{
    Result<Int32, String> ok = 42;
    Result<Int32, String> err = Err(String("fail"));

    EXPECT_EQ(ok.UnwrapUnchecked(Unsafe("checked by the test")), 42);
    EXPECT_EQ(err.UnwrapErrUnchecked(Unsafe("checked by the test")), "fail");
}

TEST(Result, EqualityBetweenResults)
{
    Result<Int32, String> a = 42;
    Result<Int64, String> b = 42L;
    Result<Int32, String> c = Err(String("x"));
    Result<Int32, String> d = Err(String("x"));

    EXPECT_EQ(a, b);
    EXPECT_EQ(c, d);
    EXPECT_NE(a, c);
}

TEST(Result, EqualityWithOkAndErr)
{
    Result<Int32, String> ok = 42;
    Result<Int32, String> err = Err(String("fail"));

    EXPECT_TRUE(ok == Ok(42));
    EXPECT_FALSE(ok == Ok(41));
    EXPECT_FALSE(ok == Err(String("fail")));

    EXPECT_TRUE(err == Err(String("fail")));
    EXPECT_FALSE(err == Ok(42));
}

TEST(Result, ToStringAndStream)
{
    Result<Int32, String> ok = 42;
    Result<Int32, String> err = Err(String("fail"));

    EXPECT_EQ(ok.ToString(), "Ok(42)");
    EXPECT_EQ(err.ToString(), "Err(fail)");

    std::ostringstream os;
    os << ok << ' ' << err;
    EXPECT_EQ(os.str(), "Ok(42) Err(fail)");

    EXPECT_EQ(std::format("{}", ok), "Ok(42)");
}

TEST(ResultVoid, DefaultIsOk)
{
    Result<void, String> res;

    EXPECT_TRUE(res.Ok());
    EXPECT_FALSE(res.Err());
}

TEST(ResultVoid, ConstructErr)
{
    Result<void, String> res = Err(String("fail"));

    ASSERT_FALSE(res);
    EXPECT_EQ(res.Error(), "fail");
}

TEST(ResultVoid, CopyAndMove)
{
    Result<void, String> err = Err(String("fail"));

    Result<void, String> copy = err;
    ASSERT_FALSE(copy);
    EXPECT_EQ(copy.Error(), "fail");
    ASSERT_FALSE(err);
    EXPECT_EQ(err.Error(), "fail");

    Result<void, String> moved = VIOLET_MOVE(copy);
    ASSERT_FALSE(moved);
    EXPECT_EQ(moved.Error(), "fail");
}

TEST(ResultVoid, AssignAcrossVariants)
{
    Result<void, String> ok;
    Result<void, String> err = Err(String("fail"));

    Result<void, String> target = ok;
    target = err;
    ASSERT_FALSE(target);
    EXPECT_EQ(target.Error(), "fail");

    target = ok;
    EXPECT_TRUE(target) << target.Error();

    target = VIOLET_MOVE(err);
    ASSERT_FALSE(target);
    EXPECT_EQ(target.Error(), "fail");
}

TEST(ResultVoid, CombinatorsTakeNoArguments)
{
    Result<void, String> ok;

    auto mapped = ok.Map([] { return 5; });
    static_assert(std::same_as<decltype(mapped), Result<Int32, String>>);
    ASSERT_TRUE(mapped) << mapped.Error();
    EXPECT_EQ(*mapped, 5);

    auto chained = ok.AndThen([]() -> Result<void, String> { return Err(String("next step failed")); });
    ASSERT_FALSE(chained);
    EXPECT_EQ(chained.Error(), "next step failed");

    EXPECT_TRUE(ok.OkAnd([] { return true; }));
}

TEST(ResultVoid, OrElseAndUnwrap)
{
    Result<void, String> err = Err(String("fail"));
    auto recovered = err.OrElse([](const String&) -> Result<void, Int32> { return {}; });

    EXPECT_TRUE(recovered) << recovered.Error();

    Result<void, String> ok;
    ok.Unwrap();
    ok.Expect("must succeed");
}

TEST(ResultVoid, EqualityAndToString)
{
    Result<void, String> a;
    Result<void, String> b;
    Result<void, String> err = Err(String("fail"));

    EXPECT_EQ(a, b);
    EXPECT_NE(a, err);
    EXPECT_EQ(a.ToString(), "Ok(())");
    EXPECT_EQ(err.ToString(), "Err(fail)");
}

static_assert(sizeof(Result<void, String>) == sizeof(void*));

TEST(ResultRef, RefersToObject)
{
    Int32 value = 42;
    Result<Int32&, String> res = value;

    ASSERT_TRUE(res) << res.Error();
    EXPECT_EQ(&*res, &value);

    *res = 7;
    EXPECT_EQ(value, 7);
}

TEST(ResultRef, ConstRef)
{
    const String str = "immutable";
    Result<const String&, Int32> res = str;

    ASSERT_TRUE(res) << res.Error();
    EXPECT_EQ(&*res, &str);
    static_assert(std::same_as<decltype(*res), const String&>);
}

TEST(ResultRef, ErrState)
{
    Result<Int32&, String> res = Err(String("failed"));

    ASSERT_FALSE(res);
    EXPECT_EQ(res.Error(), "failed");
}

TEST(ResultRef, AssignmentRebinds)
{
    Int32 first = 1;
    Int32 second = 2;

    Result<Int32&, String> res = first;
    Result<Int32&, String> other = second;

    res = other;

    EXPECT_EQ(&*res, &second);
    EXPECT_EQ(first, 1);
}

TEST(ResultRef, ShallowConstAndRvalueAccess)
{
    Int32 value = 5;
    const Result<Int32&, String> res = value;

    static_assert(std::same_as<decltype(res.Value()), Int32&>);
    static_assert(std::same_as<decltype(Result<Int32&, String>(value).Value()), Int32&>);

    res.Value() = 6;
    EXPECT_EQ(value, 6);
}

TEST(ResultRef, MapProjectsMemberReference)
{
    Widget widget{.Name = "gear", .Size = 3};
    Result<Widget&, String> res = widget;

    auto name = res.Map([](Widget& w) -> String& { return w.Name; });

    static_assert(std::same_as<decltype(name), Result<String&, String>>);
    ASSERT_TRUE(name) << name.Error();
    EXPECT_EQ(&*name, &widget.Name);
}

TEST(ResultRef, MapByValue)
{
    Int32 value = 8;
    Result<Int32&, String> res = value;

    auto tripled = res.Map([](Int32 ref) { return ref * 3; });

    static_assert(std::same_as<decltype(tripled), Result<Int32, String>>);
    ASSERT_TRUE(tripled) << tripled.Error();
    EXPECT_EQ(*tripled, 24);
    EXPECT_EQ(value, 8);
}

TEST(ResultRef, AndThen)
{
    Int32 value = 4;
    Result<Int32&, String> res = value;

    auto chained = res.AndThen([](Int32& ref) -> Result<Int32, String> {
        if (ref > 0) {
            return ref * 10;
        }

        return Err(String("non-positive"));
    });

    ASSERT_TRUE(chained) << chained.Error();
    EXPECT_EQ(*chained, 40);
}

TEST(ResultRef, UnwrapOrReturnsReference)
{
    Int32 fallback = 99;
    Result<Int32&, String> err = Err(String("fail"));

    Int32& ref = err.UnwrapOr(fallback);
    EXPECT_EQ(&ref, &fallback);
}

TEST(ResultRef, MovingDoesNotMoveReferent)
{
    String str = "still here";
    Result<String&, Int32> res = str;

    auto moved = VIOLET_MOVE(res);
    String& ref = VIOLET_MOVE(moved).Value();

    EXPECT_EQ(&ref, &str);
    EXPECT_EQ(str, "still here");
}

// Binding to a temporary is rejected, since it would dangle.
static_assert(!std::is_constructible_v<Result<const Int32&, String>, Int32>);
static_assert(!std::is_constructible_v<Result<const Int32&, String>, Int32&&>);
static_assert(std::is_constructible_v<Result<const Int32&, String>, Int32&>);

// Derived-to-base references bind.
static_assert(std::is_constructible_v<Result<Base&, String>, Derived&>);

static_assert(std::is_trivially_copyable_v<Result<Int32&, Int32>>);

#if VIOLET_REQUIRE_STL(202302L) && VIOLET_FEATURE(BACKWARDS_STL_EXPECTED)
TEST(ResultExpected, ConstructFromExpected)
{
    std::expected<Int32, String> value = 42;
    Result<Int32, String> ok(value);
    ASSERT_TRUE(ok) << ok.Error();
    EXPECT_EQ(*ok, 42);

    std::expected<Int32, String> error = std::unexpected(String("fail"));
    Result<Int32, String> err(error);
    ASSERT_FALSE(err);
    EXPECT_EQ(err.Error(), "fail");
}

TEST(ResultExpected, ConstructFromExpectedRvalue)
{
    std::expected<std::unique_ptr<Int32>, Int32> exp = std::make_unique<Int32>(77);
    Result<std::unique_ptr<Int32>, Int32> res(VIOLET_MOVE(exp));

    ASSERT_TRUE(res) << res.Error();
    ASSERT_NE(*res, nullptr);
    EXPECT_EQ(**res, 77);
}

TEST(ResultExpected, AssignFromExpected)
{
    Result<Int32, String> res = 1;

    res = std::expected<Int32, String>(std::unexpect, "oops");
    ASSERT_FALSE(res);
    EXPECT_EQ(res.Error(), "oops");

    res = std::expected<Int32, String>(99);
    ASSERT_TRUE(res) << res.Error();
    EXPECT_EQ(*res, 99);
}

TEST(ResultExpected, VoidRoundTrip)
{
    std::expected<void, String> ok;
    Result<void, String> res(ok);
    EXPECT_TRUE(res) << res.Error();

    std::expected<void, String> err = std::unexpected(String("fail"));
    Result<void, String> failed(err);
    ASSERT_FALSE(failed);

    std::expected<void, String> back = failed;
    ASSERT_FALSE(back.has_value());
    EXPECT_EQ(back.error(), "fail");
}

TEST(ResultExpected, ConvertToExpected)
{
    Result<Int32, String> ok = 42;
    std::expected<Int64, String> value = ok;
    ASSERT_TRUE(value.has_value());
    EXPECT_EQ(*value, 42L);

    Result<Int32, String> err = Err(String("fail"));
    std::expected<Int32, String> error = VIOLET_MOVE(err);
    ASSERT_FALSE(error.has_value());
    EXPECT_EQ(error.error(), "fail");
}

TEST(ResultExpected, ConstructionCopiesSource)
{
    std::expected<String, Int32> exp = "original";
    Result<String, Int32> res(exp);

    res = Ok(String("changed"));
    EXPECT_EQ(*exp, "original");
    EXPECT_EQ(*res, "changed");
}
#endif

#if VIOLET_FEATURE(BACKWARDS_ABSL_STATUS)
TEST(ResultAbseil, ConstructFromStatusOr)
{
    absl::StatusOr<Int32> value = 42;
    Result<Int32, absl::Status> ok = value;
    ASSERT_TRUE(ok) << ok.Error();
    EXPECT_EQ(*ok, 42);

    absl::StatusOr<Int32> error = absl::NotFoundError("missing");
    Result<Int32, absl::Status> err = error;
    ASSERT_FALSE(err);
    EXPECT_EQ(err.Error().code(), absl::StatusCode::kNotFound);
}

TEST(ResultAbseil, VoidFromStatus)
{
    Result<void, absl::Status> ok = absl::OkStatus();
    EXPECT_TRUE(ok) << ok.Error();

    Result<void, absl::Status> err = absl::InternalError("boom");
    ASSERT_FALSE(err);
    EXPECT_EQ(err.Error().message(), "boom");
}

TEST(ResultAbseil, IntoStatusOrAndStatus)
{
    Result<Int32, absl::Status> ok = 42;
    auto okStatus = ok.IntoStatusOr();
    ASSERT_TRUE(okStatus.ok()) << okStatus.status();
    EXPECT_EQ(*okStatus, 42);
    EXPECT_TRUE(ok.IntoStatus().ok());

    Result<Int32, absl::Status> err = Err(absl::NotFoundError("missing"));
    EXPECT_EQ(err.IntoStatusOr().status().code(), absl::StatusCode::kNotFound);
    EXPECT_EQ(err.IntoStatus().code(), absl::StatusCode::kNotFound);
}

TEST(ResultAbseil, ImplicitConversionOnReturn)
{
    auto lookup = []() -> absl::StatusOr<Int64> { return Result<Int32, absl::Status>(42); };
    auto flush = []() -> absl::Status { return Result<void, absl::Status>(Err(absl::DataLossError("torn"))); };

    auto value = lookup();
    ASSERT_TRUE(value.ok()) << value.status();
    EXPECT_EQ(*value, 42L);
    EXPECT_EQ(flush().code(), absl::StatusCode::kDataLoss);
}
#endif

VIOLET_DIAGNOSTIC_POP

namespace {

auto ReturnsOk() -> Result<Int32, String>
{
    return 42;
}

auto ReturnsErr() -> Result<Int32, String>
{
    return Err(String("fail"));
}

auto ReturnsVoidOk() -> Result<void, String>
{
    return {};
}

auto ReturnsVoidErr() -> Result<void, String>
{
    return Err(String("void fail"));
}

auto ReturnsInt32Err() -> Result<Int32, Int32>
{
    return Err(42);
}

auto TryOkChain() -> Result<Int32, String>
{
    VIOLET_TRY(auto value, ReturnsOk());
    return value + 1;
}

auto TryErrChain() -> Result<Int32, String>
{
    VIOLET_TRY(auto value, ReturnsErr());
    return value + 1;
}

auto TryVoidOkChain() -> Result<void, String>
{
    VIOLET_TRY_VOID(ReturnsVoidOk());
    return {};
}

auto TryVoidErrChain() -> Result<void, String>
{
    VIOLET_TRY_VOID(ReturnsVoidErr());
    return {};
}

auto TryVoidDiscardsValue() -> Result<void, String>
{
    VIOLET_TRY_VOID(ReturnsOk());
    VIOLET_TRY_VOID(ReturnsErr());
    return {};
}

auto TryWithConversion() -> Result<Int32, Int64>
{
    VIOLET_TRY(auto value, ReturnsInt32Err());
    return value;
}

auto TryAssignsExisting() -> Result<Int32, String>
{
    Int32 total = 0;
    VIOLET_TRY(total, ReturnsOk());
    return total;
}

auto TryCommaInExpression() -> Result<std::pair<Int32, Int32>, String>
{
    VIOLET_TRY(auto pair, Result<std::pair<Int32, Int32>, String>(std::pair<Int32, Int32>{1, 2}));
    return pair;
}

auto TryLvalueDoesNotCopy(const Result<CopyCounter, String>& source) -> Result<Int32, String>
{
    VIOLET_TRY(const auto& value, source);
    return value.Value;
}

auto TryReference(Result<Int32&, String> source) -> Result<Int32*, String>
{
    VIOLET_TRY(auto& ref, source);
    return &ref;
}

} // namespace

TEST(VioletTry, PropagatesOk)
{
    auto res = TryOkChain();

    ASSERT_TRUE(res) << res.Error();
    EXPECT_EQ(*res, 43);
}

TEST(VioletTry, PropagatesErr)
{
    auto res = TryErrChain();

    ASSERT_FALSE(res);
    EXPECT_EQ(res.Error(), "fail");
}

TEST(VioletTry, ConvertsErrorType)
{
    auto res = TryWithConversion();

    ASSERT_FALSE(res);
    EXPECT_EQ(res.Error(), 42L);
}

TEST(VioletTry, AssignsExistingVariable)
{
    auto res = TryAssignsExisting();

    ASSERT_TRUE(res) << res.Error();
    EXPECT_EQ(*res, 42);
}

TEST(VioletTry, ExpressionWithCommas)
{
    auto res = TryCommaInExpression();

    ASSERT_TRUE(res) << res.Error();
    EXPECT_EQ(res->first, 1);
    EXPECT_EQ(res->second, 2);
}

TEST(VioletTry, LvalueIsNotCopied)
{
    const Result<CopyCounter, String> source = CopyCounter(7);
    CopyCounter::Copies = 0;

    auto res = TryLvalueDoesNotCopy(source);

    ASSERT_TRUE(res) << res.Error();
    EXPECT_EQ(*res, 7);
    EXPECT_EQ(CopyCounter::Copies, 0);
}

TEST(VioletTry, BindsThroughReferenceResult)
{
    Int32 value = 5;
    auto res = TryReference(value);

    ASSERT_TRUE(res) << res.Error();
    EXPECT_EQ(*res, &value);
}

TEST(VioletTryVoid, PropagatesOk)
{
    auto res = TryVoidOkChain();
    EXPECT_TRUE(res) << res.Error();
}

TEST(VioletTryVoid, PropagatesErr)
{
    auto res = TryVoidErrChain();

    ASSERT_FALSE(res);
    EXPECT_EQ(res.Error(), "void fail");
}

TEST(VioletTryVoid, DiscardsNonVoidValue)
{
    auto res = TryVoidDiscardsValue();

    ASSERT_FALSE(res);
    EXPECT_EQ(res.Error(), "fail");
}

#if VIOLET_FEATURE(BACKWARDS_ABSL_STATUS)
namespace {

auto TryStatusOrInResult() -> Result<Int32, absl::Status>
{
    VIOLET_TRY(auto value, absl::StatusOr<Int32>(absl::UnavailableError("later")));
    return value;
}

auto TryResultInStatusOr() -> absl::StatusOr<Int32>
{
    VIOLET_TRY_STATUS(auto value, Result<Int32, absl::Status>(Err(absl::NotFoundError("missing"))));
    return value;
}

} // namespace

TEST(VioletTryStatus, PropagatesBothWays)
{
    auto res = TryStatusOrInResult();
    ASSERT_FALSE(res);
    EXPECT_EQ(res.Error().code(), absl::StatusCode::kUnavailable);

    auto status = TryResultInStatusOr();
    EXPECT_EQ(status.status().code(), absl::StatusCode::kNotFound);
}
#endif

static_assert(is_result_v<Result<Int32, String>>);
static_assert(is_result_v<Result<void, Int32>>);
static_assert(is_result_v<Result<Int32&, Int32>>);
static_assert(!is_result_v<Int32>);
static_assert(!is_result_v<String>);

static_assert(std::same_as<result_value_type_t<Result<Int32, String>>, Int32>);
static_assert(std::same_as<result_value_type_t<Result<void, Int32>>, void>);
static_assert(std::same_as<result_value_type_t<Result<Int32&, Int32>>, Int32&>);
static_assert(std::same_as<result_error_type_t<Result<Int32, String>>, String>);

static_assert(std::same_as<Result<Int32&, String>::value_type, Int32>);
static_assert(std::same_as<Result<const Int32&, String>::value_type, const Int32>);
static_assert(std::same_as<Result<Int32&, String>::unwrap_type, Int32&>);

static_assert(nested_result<Result<Result<Int32, String>, String>, String>);
static_assert(!nested_result<Int32, String>);
static_assert(!nested_result<Result<Int32, String>, Int32>);

namespace {

consteval auto ConstructOk() -> Result<Int32, Int32>
{
    return 42;
}

consteval auto ConstructErr() -> Result<Int32, Int32>
{
    return Err(7);
}

static_assert(ConstructOk().Ok() && !ConstructOk().Err());
static_assert(ConstructOk().Value() == 42);
static_assert(*ConstructOk() == 42);
static_assert(ConstructErr().Err() && ConstructErr().Error() == 7);
static_assert(static_cast<bool>(ConstructOk()) && !static_cast<bool>(ConstructErr()));

static_assert(Result<Int32, Int32>(std::in_place_index<0>, 42).Value() == 42);
static_assert(Result<Int32, Int32>(std::in_place_index<1>, 42).Error() == 42);
static_assert(Result<Int32, Int32>(Ok(42)).Value() == 42);
static_assert(Result<Int64, Int64>(ConstructOk()).Value() == 42);
static_assert(Result<Int64, Int64>(ConstructErr()).Error() == 7);

static_assert(ConstructOk().UnwrapOr(0) == 42);
static_assert(ConstructErr().UnwrapOr(0) == 0);
static_assert(ConstructOk().UnwrapOrDefault() == 42);
static_assert(ConstructErr().UnwrapOrDefault() == 0);
static_assert(ConstructErr().UnwrapOrElse([](Int32 code) { return code * 2; }) == 14);

static_assert(ConstructOk().OkAnd([](Int32 value) { return value > 0; }));
static_assert(!ConstructErr().OkAnd([](Int32) { return true; }));
static_assert(ConstructErr().ErrAnd([](Int32 code) { return code == 7; }));

static_assert(ConstructOk().Map([](Int32 value) { return value * 2; }).UnwrapOr(0) == 84);
static_assert(ConstructErr().Map([](Int32 value) { return value * 2; }).UnwrapOr(0) == 0);
static_assert(ConstructErr().MapErr([](Int32 code) { return code + 1; }).Error() == 8);
static_assert(ConstructOk().MapOr(0, [](Int32 value) { return value + 1; }) == 43);
static_assert(ConstructOk().AndThen([](Int32 value) -> Result<Int32, Int32> { return value - 2; }).Value() == 40);
static_assert(ConstructErr().OrElse([](Int32) -> Result<Int32, Int32> { return 1; }).Value() == 1);

static_assert(ConstructOk() == Ok(42));
static_assert(ConstructErr() == Err(7));
static_assert(ConstructOk() != ConstructErr());

consteval auto CopyAndAssign() -> bool
{
    Result<Int32, Int32> a = 42;
    Result<Int32, Int32> b = Err(1);

    b = a;
    if (!b.Ok() || b.Value() != 42) {
        return false;
    }

    a = Err(2);
    return a.Err() && a.Error() == 2;
}

static_assert(CopyAndAssign());

consteval auto ReferenceInConstexpr() -> bool
{
    Int32 value = 1;
    Result<Int32&, Int32> res = value;
    res.Value() = 9;

    return value == 9;
}

static_assert(ReferenceInConstexpr());

consteval auto VoidInConstexpr() -> bool
{
    Result<void, Int32> res;
    return res.Ok() && res.Map([] { return 3; }).Value() == 3;
}

static_assert(VoidInConstexpr());

} // namespace
} // namespace violet
