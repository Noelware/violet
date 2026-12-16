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
//! # 🌺💜 `violet/Experimental/Filesystem/FileAttribute.h`
//! Attributes to set on a file or directory when it is created, such as its permissions.
//!
//! Attributes are passed alongside [`OpenOptions`] rather than inside them: `OpenOptions` only
//! says *how* to open a file, while attributes describe the file that gets created. They work
//! like the `FileAttribute<?>... attrs` parameter of Java's `Files.createFile`.
//!
//! The set of attributes is open: each one is a class derived from [`FileAttribute`], and a
//! provider can define its own. Providers recognize attributes by casting them, and fail with
//! `Unsupported` on any they don't know, so an attribute is never silently ignored.
//!
//! ## Example
//! ```cpp
//! #include <violet/Experimental/Filesystem/FileAttribute.h>
//!
//! namespace fs = violet::fs::experimental;
//!
//! // a provider-defined attribute
//! struct CompressionAttribute final: public fs::FileAttribute {
//!     VIOLET_IMPLEMENTS_TYPE(CompressionAttribute);
//!
//!     [[nodiscard]] auto Name() const noexcept -> violet::Str override
//!     {
//!         return "zip:compression";
//!     }
//!
//!     violet::Int32 Level = 6;
//! };
//!
//! CompressionAttribute compression;
//! fs::FileAttributes attrs = { &compression }; // fine here: `attrs` is only used in this statement's scope... see
//! FileAttributes
//! ```

#pragma once

#include <violet/Experimental/Language/Cast.h>
#include <violet/IO/Experimental/Error.h>

#include <initializer_list>
#include <ranges>

namespace violet::fs::experimental {

/// An attribute to set on a file or directory when it is created.
///
/// Derive from `FileAttribute`, implement [`FileAttribute::Name`], and add
/// [`VIOLET_IMPLEMENTS_TYPE`] so providers can recognize it with [`FileAttributes::Find`] and
/// [`FileAttributes::RequireOnly`].
///
/// ## Remarks
/// The class must be `final`: attributes are matched by their exact type.
///
/// ## Example
/// ```cpp
/// struct OwnerAttribute final: public violet::fs::experimental::FileAttribute {
///     VIOLET_IMPLEMENTS_TYPE(OwnerAttribute);
///
///     [[nodiscard]] auto Name() const noexcept -> violet::Str override
///     {
///         return "posix:owner";
///     }
///
///     violet::UInt32 Uid = 0;
/// };
/// ```
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") FileAttribute: public violet::experimental::Typed {
    virtual ~FileAttribute() = default;

    /// Returns the attribute's name, such as `posix:permissions`.
    ///
    /// This is only used to describe the attribute, such as in error messages. Providers match
    /// attributes by type, never by name.
    ///
    /// @return the attribute's name.
    [[nodiscard]]
    virtual auto Name() const noexcept -> Str = 0;

protected:
    VIOLET_IMPLICIT_COPY_AND_MOVE(FileAttribute);
    VIOLET_IMPLICIT FileAttribute() = default;
};

/// A borrowed list of [`FileAttribute`]s, passed to operations that create a file or directory.
///
/// `FileAttributes` doesn't own anything. It's meant to be passed straight to a call, usually
/// as a braced list.
///
/// ## Remarks
/// The attributes, and the list holding them, must outlive the `FileAttributes`. A braced list
/// is destroyed at the end of the statement it appears in, so don't store a `FileAttributes`
/// built from one in a variable and use it later: it would be left dangling. To keep a list
/// around, put the pointers in an array and build the `FileAttributes` from that.
///
/// If the same kind of attribute appears more than once, the last one wins, as with Java's
/// `Files.createFile`.
///
/// ## Example
/// ```cpp
/// PermissionsAttribute mode(/* 0600 */);
///
/// // as a braced list, straight into the call:
/// auto file = dir.OpenFile("secret.key", OpenOptions().Write().CreateNew(), { &mode });
/// VIOLET_ASSERT(file, "failed to create secret.key");
///
/// // or from an array that outlives it:
/// const violet::fs::experimental::FileAttribute* list[] = { &mode };
/// VIOLET_ASSERT(dir.CreateDir("private", list), "failed to create private/");
/// ```
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") FileAttributes final {
    /// Creates an empty list.
    constexpr VIOLET_IMPLICIT FileAttributes() noexcept = default;

    /// Borrows the attributes in a braced list, such as `{ &mode, &owner }`.
    ///
    /// Only use this to pass attributes straight to a call. See the remarks on
    /// [`FileAttributes`].
    ///
    /// @param il the attributes. None of them may be null.
    constexpr VIOLET_IMPLICIT FileAttributes(
        std::initializer_list<const FileAttribute* const> il VIOLET_LIFETIMEBOUND) noexcept
        : n_attrs(il.begin(), il.end())
    {
    }

    /// Borrows the attributes in `attrs`.
    ///
    /// @param attrs the attributes. None of them may be null, and they must outlive this list.
    constexpr VIOLET_IMPLICIT FileAttributes(Span<const FileAttribute* const> attrs VIOLET_LIFETIMEBOUND) noexcept
        : n_attrs(attrs)
    {
    }

    /// Returns `true` if there are no attributes.
    [[nodiscard]]
    constexpr auto Empty() const noexcept -> bool
    {
        return this->n_attrs.empty();
    }

    /// Returns how many attributes there are, counting repeats.
    [[nodiscard]]
    constexpr auto Size() const noexcept -> UInt
    {
        return this->n_attrs.size();
    }

    /// Returns the last attribute of type `T`, or `nullptr` if there isn't one.
    ///
    /// ## Example
    /// ```cpp
    /// if (const auto* perms = attrs.Find<PermissionsAttribute>()) {
    ///     // use perms->Value
    /// }
    /// ```
    ///
    /// @tparam T the attribute type to look for.
    /// @return the last `T` in the list, or `nullptr` if there is none.
    template<typename T>
        requires violet::experimental::Castable<T, FileAttribute>
    [[nodiscard]]
    auto Find() const noexcept -> const T*
    {
        for (const auto* n_attr: std::views::reverse(this->n_attrs)) {
            if (const auto* attr = violet::experimental::DynamicCast<T>(n_attr)) {
                return attr;
            }
        }

        return nullptr;
    }

    /// Checks that every attribute is one of `Ts`, and fails with `Unsupported` otherwise.
    ///
    /// Providers call this first with the attribute types they support, then read each one with
    /// [`FileAttributes::Find`]. With no types, it only succeeds on an empty list, which suits
    /// providers that support no attributes at all.
    ///
    /// ## Example
    /// ```cpp
    /// auto checked = attrs.RequireOnly<PermissionsAttribute>();
    /// VIOLET_ASSERT(checked, "unsupported attribute");
    /// ```
    ///
    /// ## Panics
    /// Panics if any attribute in the list is null.
    ///
    /// @tparam Ts the attribute types the caller supports.
    /// @return nothing if every attribute is supported, or an `Unsupported` error.
    template<typename... Ts>
        requires(violet::experimental::Castable<Ts, FileAttribute> && ...)
    [[nodiscard]]
    auto RequireOnly() const -> io::experimental::Result<void>
    {
        for (const auto* attr: this->n_attrs) {
            VIOLET_ASSERT(attr != nullptr, "`FileAttributes`: attribute must not be null");

            if (!(violet::experimental::Is<Ts>(attr) || ...)) {
                return Err(VIOLET_IO_ERROR(Unsupported, "file attribute is not supported by this filesystem"));
            }
        }

        return {};
    }

    /// Returns an iterator to the first attribute.
    [[nodiscard]]
    constexpr auto begin() const noexcept
    {
        return this->n_attrs.begin();
    }

    /// Returns an iterator past the last attribute.
    [[nodiscard]]
    constexpr auto end() const noexcept
    {
        return this->n_attrs.end();
    }

private:
    Span<const FileAttribute* const> n_attrs;
};

} // namespace violet::fs::experimental
