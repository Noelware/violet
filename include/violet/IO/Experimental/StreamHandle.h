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

#include <violet/Experimental/Unique.h>

namespace violet::io::experimental {

/// A stream that a decorator either borrows or owns:
///
/// - from an lvalue `T&` (derived from `Base`): borrows; the stream must outlive the handle;
/// - from an rvalue `T&&`: moves it onto the heap and owns it;
/// - from a `experimental::ptr::Unique<T>`: owns it.
///
/// ## Layout
/// One pointer wide. `Base` is polymorphic, so a `Base*` is always at least 8-byte aligned and bit 0 is
/// free to record ownership. The value is kept as a `std::uintptr_t` rather than a plain integer, which
/// keeps the tag valid on capability architectures such as CHERI, where `uintptr_t` carries the pointer's
/// capability.
///
/// A moved-from handle is empty; only destroying or assigning to it is valid.
template<typename Base>
struct NOELDOC_EXPERIMENTAL_SINCE("current") StreamHandle final {
    static_assert(std::is_polymorphic_v<Base>, "`StreamHandle` is for stream interfaces");
    static_assert(alignof(Base) >= 2, "bit 0 of the pointer stores ownership");

    VIOLET_DISALLOW_CONSTRUCTOR(StreamHandle);
    VIOLET_DISALLOW_COPY(StreamHandle);

    VIOLET_IMPLICIT StreamHandle(Base& stream) noexcept
        : n_bits(reinterpret_cast<std::uintptr_t>(std::addressof(stream)))
    {
    }

    template<std::derived_from<Base> T>
    VIOLET_IMPLICIT StreamHandle(violet::experimental::ptr::Unique<T> stream) noexcept
        : n_bits(owning(stream.Leak().Get()))
    {
    }

    template<typename T>
        requires(!std::is_lvalue_reference_v<T> && std::derived_from<std::remove_cvref_t<T>, Base>)
    VIOLET_IMPLICIT StreamHandle(T&& stream)
        : n_bits(owning(new std::remove_cvref_t<T>(VIOLET_FWD(T, stream))))
    {
    }

    VIOLET_IMPLICIT StreamHandle(StreamHandle&& other) noexcept
        : n_bits(std::exchange(other.n_bits, 0))
    {
    }

    auto operator=(StreamHandle&& other) noexcept -> StreamHandle&
    {
        if (this != &other) {
            this->reset();
            this->n_bits = std::exchange(other.n_bits, 0);
        }

        return *this;
    }

    ~StreamHandle()
    {
        this->reset();
    }

    /// Returns **true** if this handle owns its stream.
    [[nodiscard]]
    auto Owned() const noexcept -> bool
    {
        return (this->n_bits & kOwned) != 0;
    }

    [[nodiscard]]
    auto Get() const noexcept -> Base&
    {
        VIOLET_DEBUG_ASSERT(this->n_bits != 0, "use of a moved-from StreamHandle");
        return *this->data();
    }

    auto operator->() const noexcept -> Base*
    {
        VIOLET_DEBUG_ASSERT(this->n_bits != 0, "use of a moved-from StreamHandle");
        return this->data();
    }

    auto operator*() const noexcept -> Base&
    {
        return this->Get();
    }

private:
    static constexpr std::uintptr_t kOwned = 1;

    static auto owning(Base* stream) noexcept -> std::uintptr_t
    {
        return reinterpret_cast<std::uintptr_t>(stream) | kOwned;
    }

    [[nodiscard]]
    auto data() const noexcept -> Base*
    {
        return reinterpret_cast<Base*>(this->n_bits & ~kOwned);
    }

    void reset() noexcept
    {
        if (this->Owned()) {
            delete this->data();
        }

        this->n_bits = 0;
    }

    std::uintptr_t n_bits;
};

} // namespace violet::io::experimental
