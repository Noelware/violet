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
//! # 🌺💜 `violet/Experimental/Language/Cast.h`
//! Checked downcasts that work without RTTI.
//!
//! An interface such as `fs::experimental::File` declares a `Type()` method that returns the
//! [`TypeId`] of its concrete class. Each concrete class implements it with
//! [`VIOLET_IMPLEMENTS_TYPE`]. With that in place, [`Is`], [`DynamicCast`] and [`Cast`] can cast from
//! the interface to the concrete class, whether or not the build has RTTI enabled.
//!
//! ## Remarks
//! A cast only matches the *exact* concrete class, so every class you cast to must be `final`.
//! Casting to a class in the middle of a hierarchy isn't supported. If you need that, give the
//! interface a virtual method that returns the capability you're after.
//!
//! ## Example
//! ```cpp
//! #include <violet/Experimental/Language/Cast.h>
//!
//! using namespace violet::experimental;
//!
//! struct Shape {
//!     virtual ~Shape() = default;
//!     [[nodiscard]] virtual auto Type() const noexcept -> TypeId = 0;
//! };
//!
//! struct Circle final: public Shape {
//!     VIOLET_IMPLEMENTS_TYPE(Circle);
//!     double Radius = 1.0;
//! };
//!
//! struct Square final: public Shape {
//!     VIOLET_IMPLEMENTS_TYPE(Square);
//! };
//!
//! Circle circle;
//! Shape& shape = circle;
//!
//! VIOLET_ASSERT(Is<Circle>(shape), "expected a circle");
//! VIOLET_ASSERT(DynamicCast<Square>(shape) == nullptr, "a circle isn't a square");
//! VIOLET_ASSERT(Cast<Circle>(shape).Radius == 1.0, "expected the default radius");
//! ```

#pragma once

#include <violet/Experimental/Language/TypeId.h>
#include <violet/Experimental/Memory/NonNull.h>
#include <violet/Experimental/Unique.h>
#include <violet/Language/Assert.h>

#include <concepts>
#include <memory>
#include <type_traits>

namespace violet::experimental {

/// A type with a `Type()` method that reports the [`TypeId`] of its concrete class.
///
/// Interfaces declare `Type()` as pure virtual, and each concrete class implements it with
/// [`VIOLET_IMPLEMENTS_TYPE`].
template<typename T>
concept HasTypeIdMethod = requires(const std::remove_cvref_t<T>& value) {
    { value.Type() } noexcept -> std::same_as<TypeId>;
};

/// Whether `Base` can be cast to `T` with [`Is`], [`DynamicCast`] and [`Cast`].
///
/// `Base` must satisfy [`HasTypeIdMethod`], and `T` must be derived from `Base` and marked `final`.
template<typename T, typename Base>
concept Castable = HasTypeIdMethod<Base> && std::derived_from<T, Base> && std::is_final_v<T>;

/// A base class for interfaces that support [`Is`], [`DynamicCast`] and [`Cast`].
///
/// Deriving from `Typed` declares the pure virtual `Type()` method for you. Each concrete
/// class then implements it with [`VIOLET_IMPLEMENTS_TYPE`].
///
/// ## Remarks
/// `Typed` isn't meant for owning objects through: its destructor is protected and non-virtual,
/// so `delete typed_ptr` doesn't compile. Give your interface its own virtual destructor if it
/// is deleted through a base pointer.
///
/// ## Example
/// ```cpp
/// struct Shape: public violet::experimental::Typed {
///     virtual ~Shape() = default;
/// };
///
/// struct Circle final: public Shape {
///     VIOLET_IMPLEMENTS_TYPE(Circle);
/// };
///
/// Circle circle;
/// VIOLET_ASSERT(violet::experimental::Is<Circle>(static_cast<Shape&>(circle)), "expected a circle");
/// ```
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") Typed {
    /// Returns the [`TypeId`] of this object's concrete class.
    [[nodiscard]] virtual auto Type() const noexcept -> TypeId = 0;

protected:
    VIOLET_IMPLICIT_COPY_AND_MOVE(Typed);
    VIOLET_IMPLICIT Typed() noexcept = default;
    ~Typed() = default;
};

static_assert(HasTypeIdMethod<Typed>);

/// Returns `true` if `ptr` is non-null and points to a `T`.
///
/// ## Example
/// ```cpp
/// Shape* shape = new Circle();
/// VIOLET_ASSERT(Is<Circle>(shape), "expected a circle");
/// VIOLET_ASSERT(!Is<Circle>(static_cast<Shape*>(nullptr)), "null is never a circle");
/// delete shape;
/// ```
///
/// @tparam T the concrete class to check for.
/// @param ptr the object to check. It may be null.
/// @return `true` if `ptr` points to a `T`, or `false` if it is null or something else.
template<typename T, typename Base>
    requires Castable<T, Base>
[[nodiscard]]
auto Is(const Base* ptr) noexcept -> bool
{
    return ptr != nullptr && ptr->Type() == TypeId::Of<T>();
}

/// Returns `true` if `base` is a `T`.
///
/// @tparam T the concrete class to check for.
/// @param base the object to check.
/// @return `true` if `base` is a `T`.
template<typename T, typename Base>
    requires Castable<T, Base>
[[nodiscard]]
auto Is(const Base& base) noexcept -> bool
{
    return Is<T>(std::addressof(base));
}

/// Returns `ptr` as a `T*` if it points to a `T`, otherwise `nullptr`.
///
/// ## Example
/// ```cpp
/// Circle circle;
/// Shape* shape = &circle;
///
/// if (auto* c = DynamicCast<Circle>(shape)) {
///     VIOLET_ASSERT(c == &circle, "should point to the same object");
/// }
/// ```
///
/// @tparam T the concrete class to cast to.
/// @param ptr the object to cast. It may be null.
/// @return `ptr` as a `T*`, or `nullptr` if it is null or isn't a `T`.
template<typename T, typename Base>
    requires Castable<T, Base>
[[nodiscard]]
auto DynamicCast(Base* ptr) noexcept -> T*
{
    return Is<T>(ptr) ? static_cast<T*>(ptr) : nullptr;
}

/// Returns `ptr` as a `const T*` if it points to a `T`, otherwise `nullptr`.
///
/// @tparam T the concrete class to cast to.
/// @param ptr the object to cast. It may be null.
/// @return `ptr` as a `const T*`, or `nullptr` if it is null or isn't a `T`.
template<typename T, typename Base>
    requires Castable<T, Base>
[[nodiscard]]
auto DynamicCast(const Base* ptr) noexcept -> const T*
{
    return Is<T>(ptr) ? static_cast<const T*>(ptr) : nullptr;
}

/// Returns a pointer to `base` as a `T` if it is a `T`, otherwise `nullptr`.
///
/// @tparam T the concrete class to cast to.
/// @param base the object to cast.
/// @return a `T*` pointing to `base`, or `nullptr` if it isn't a `T`.
template<typename T, typename Base>
    requires Castable<T, Base>
[[nodiscard]]
auto DynamicCast(Base& base) noexcept -> T*
{
    return DynamicCast<T>(std::addressof(base));
}

/// Returns a pointer to `base` as a `const T` if it is a `T`, otherwise `nullptr`.
///
/// @tparam T the concrete class to cast to.
/// @param base the object to cast.
/// @return a `const T*` pointing to `base`, or `nullptr` if it isn't a `T`.
template<typename T, typename Base>
    requires Castable<T, Base>
[[nodiscard]]
auto DynamicCast(const Base& base) noexcept -> const T*
{
    return DynamicCast<T>(std::addressof(base));
}

/// Moves ownership into a `ptr::Unique<T>` if `owned` holds a `T`.
///
/// On success, `owned` is left empty. If `owned` doesn't hold a `T` (or is empty), it is left
/// untouched and an empty `ptr::Unique<T>` is returned.
///
/// ## Remarks
/// Only `ptr::Unique` with the default deleter is supported. `Base` must have a virtual
/// destructor, because the returned `ptr::Unique<T>` deletes the object through `T*`.
///
/// ## Example
/// ```cpp
/// auto shape = ptr::Unique<Shape>::New<Circle>();
///
/// auto circle = DynamicCastInto<Circle>(shape);
/// VIOLET_ASSERT(circle, "expected a circle");
/// VIOLET_ASSERT(!shape, "ownership should have moved");
///
/// auto square = DynamicCastInto<Square>(circle_as_shape);
/// ```
///
/// @tparam T the concrete class to cast to.
/// @param owned the handle to take ownership from if the cast succeeds.
/// @return a `ptr::Unique<T>` owning the object, or an empty one if it isn't a `T`.
template<typename T, typename Base>
    requires Castable<T, Base> && std::has_virtual_destructor_v<Base>
[[nodiscard("discarding the result destroys the object")]]
auto DynamicCastInto(ptr::Unique<Base>& owned) noexcept -> ptr::Unique<T>
{
    if (!Is<T>(owned.Get())) {
        return nullptr;
    }

    return ptr::Unique<T>(static_cast<T*>(owned.Leak().Get()));
}

/// Returns `ptr` as a non-null `T` pointer, asserting that it points to a `T`.
///
/// Use this when it would be a bug for `ptr` to be anything else. If it might not be a `T`, use
/// [`DynamicCast`] instead.
///
/// ## Example
/// ```cpp
/// Circle circle;
/// Shape* shape = &circle;
///
/// auto c = Cast<Circle>(shape);
/// VIOLET_ASSERT(c->Radius == 1.0, "expected the default radius");
/// ```
///
/// ## Panics
/// Panics if `ptr` is null or doesn't point to a `T`.
///
/// @tparam T the concrete class to cast to.
/// @param ptr the object to cast. It must be a non-null `T`.
/// @return `ptr` as a `ptr::NonNull<T>`.
template<typename T, typename Base>
    requires Castable<T, Base>
[[nodiscard]]
auto Cast(Base* ptr) noexcept -> ptr::NonNull<T>
{
    VIOLET_ASSERT(Is<T>(ptr), "`Cast<T>`: object is not of the requested type");
    return ptr::NonNull<T>::NewUnchecked(Unsafe{"`Is<T>()` returns `false` on `nullptr`"}, static_cast<T*>(ptr));
}

/// Returns `ptr` as a non-null `const T` pointer, asserting that it points to a `T`.
///
/// ## Panics
/// Panics if `ptr` is null or doesn't point to a `T`.
///
/// @tparam T the concrete class to cast to.
/// @param ptr the object to cast. It must be a non-null `T`.
/// @return `ptr` as a `ptr::NonNull<const T>`.
template<typename T, typename Base>
    requires Castable<T, Base>
[[nodiscard]]
auto Cast(const Base* ptr) noexcept -> ptr::NonNull<const T>
{
    VIOLET_ASSERT(Is<T>(ptr), "`Cast<T>`: object is not of the requested type");
    return ptr::NonNull<const T>::NewUnchecked(
        Unsafe{"`Is<T>()` returns `false` on `nullptr`"}, static_cast<const T*>(ptr));
}

/// Returns `base` as a `T&`, asserting that it is a `T`.
///
/// ## Panics
/// Panics if `base` isn't a `T`.
///
/// @tparam T the concrete class to cast to.
/// @param base the object to cast. It must be a `T`.
/// @return `base` as a `T&`.
template<typename T, typename Base>
    requires Castable<T, Base>
[[nodiscard]]
auto Cast(Base& base) noexcept -> T&
{
    return *Cast<T>(std::addressof(base));
}

/// Returns `base` as a `const T&`, asserting that it is a `T`.
///
/// ## Panics
/// Panics if `base` isn't a `T`.
///
/// @tparam T the concrete class to cast to.
/// @param base the object to cast. It must be a `T`.
/// @return `base` as a `const T&`.
template<typename T, typename Base>
    requires Castable<T, Base>
[[nodiscard]]
auto Cast(const Base& base) noexcept -> const T&
{
    return *Cast<T>(std::addressof(base));
}

} // namespace violet::experimental

/**
 * @macro VIOLET_IMPLEMENTS_TYPE
 * @since current
 * @param Self the class being defined. It must be marked `final`.
 *
 * Implements the `Type()` method for a concrete class, so that `Is`, `DynamicCast` and `Cast`
 * can find it. Put it inside the class body, next to the other members.
 *
 * The generated `Type()` is marked `override`, so the base class has to declare
 * `virtual auto Type() const noexcept -> violet::experimental::TypeId`.
 *
 * ```cpp
 * struct OSFile final: public File {
 *     VIOLET_IMPLEMENTS_TYPE(OSFile);
 *     // ...
 * };
 * ```
 */
#define VIOLET_IMPLEMENTS_TYPE(Self)                                                                                   \
    NOELDOC_SEE("violet::experimental::Typed::Type()")                                                                 \
    [[nodiscard]] auto Type() const noexcept -> ::violet::experimental::TypeId override                                \
    {                                                                                                                  \
        static_assert(::std::is_final_v<Self>, "`" #Self "` must be marked `final` to be castable");                   \
        return ::violet::experimental::TypeId::Of<Self>();                                                             \
    }
