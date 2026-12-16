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

#include <violet/IO/Experimental/OutputStream.h>
#include <violet/IO/Experimental/ZeroCopyOutputStream.h>

namespace violet::io::experimental {
namespace NOELDOC_HIDE internals {

// This is reserved for future types (`String`, `Vec`, `Str`, etc.) that we want to implement
// that also have backward compat. with the STL variants
//
// Violet always guarantees that `Size()` and `Data()` are `noexcept`, but the STL, we can't
// really verify easily.

template<typename Container>
concept violet_container = requires(std::remove_cvref_t<Container>& cnt) {
    typename Container::value_type;
    typename Container::size_type;
    typename Container::span;

    { cnt.Resize(std::declval<typename Container::size_type>()) } -> std::same_as<void>;
    { cnt.AsSpan() } noexcept -> std::same_as<typename Container::span>;
    { cnt.Size() } noexcept -> std::same_as<typename Container::size_type>;
    { cnt.Data() } noexcept -> std::same_as<std::add_pointer_t<typename Container::value_type>>;
};

template<typename Container>
concept stl_container = requires(std::remove_cvref_t<Container>& cnt, const Container::value_type* ptr) {
    typename Container::value_type;
    typename Container::size_type;
    typename Container::pointer;

    cnt.resize(std::declval<typename Container::size_type>());
    cnt.insert(cnt.end(), ptr, ptr);

    { cnt.size() } -> std::same_as<typename Container::size_type>;
    { cnt.data() } -> std::same_as<typename Container::pointer>;
};

template<typename Container>
concept container_type = stl_container<Container> || violet_container<Container>;

template<typename Container>
void Resize(Container& cnt, typename Container::size_type count)
{
    if constexpr (violet_container<Container>) {
        cnt.Resize(count);
    } else {
        cnt.resize(count);
    }
}

template<typename Container>
auto AsSpan(const Container& cnt) noexcept -> Span<const UInt8>
{
    if constexpr (violet_container<Container>) {
        return cnt.AsSpan();
    } else {
        return {reinterpret_cast<const UInt8*>(cnt.data()), cnt.size()};
    }
}

template<typename Container>
auto Data(Container& cnt) noexcept(violet_container<Container>)
{
    if constexpr (violet_container<Container>) {
        return cnt.Data();
    } else {
        return cnt.data();
    }
}

template<typename Container>
auto Size(const Container& cnt) noexcept(violet_container<Container>) -> Container::size_type
{
    if constexpr (violet_container<Container>) {
        return cnt.Size();
    } else {
        return cnt.size();
    }
}

template<typename Container>
void Append(Container& cnt, Span<const UInt8> buf)
{
    const auto* bytes = reinterpret_cast<const Container::value_type*>(buf.data());
    if constexpr (violet_container<Container>) {
        const auto old = cnt.Size();
        cnt.Resize(old + buf.size());
        ::memcpy(cnt.Data() + old, bytes, buf.size());
    } else {
        cnt.insert(cnt.end(), bytes, bytes + buf.size());
    }
}

static_assert(internals::container_type<violet::String>);
static_assert(internals::container_type<violet::Vec<violet::UInt8>>);

} // namespace NOELDOC_HIDE internals

template<internals::container_type Container>
struct NOELDOC_EXPERIMENTAL_SINCE("current") ContainerOutputStream final: public OutputStream,
                                                                          public ZeroCopyOutputStream {
    static_assert(sizeof(typename Container::value_type) == 1,
        "`Container` needs `value_type` to be size 1 (usual for byte or chars)");

    VIOLET_IMPLICIT ContainerOutputStream() = default;
    VIOLET_IMPLICIT ContainerOutputStream(Container cnt)
        : n_data(VIOLET_MOVE(cnt))
        , n_size(internals::Size(this->n_data))
    {
    }

    NOELDOC_SEE("violet::io::experimental::OutputStream::Write(violet::Span<const violet::UInt8>)")
    [[nodiscard]] auto Write(Span<const UInt8> buf) -> Result<UInt> override
    {
        this->n_lastNext = 0;

        // A buffer from `Next()' that was partly backed up leaves unused space past `n_size`. Drop
        // it so the append lands right after the written bytes. Only needed in that case, not on
        // every write.
        if (internals::Size(this->n_data) > this->n_size) {
            internals::Resize(this->n_data, this->n_size);
        }

        internals::Append(this->n_data, buf);
        this->n_size += buf.size();

        return buf.size();
    }

    NOELDOC_SEE("violet::io::experimental::ZeroCopyOutputStream::Next()")
    [[nodiscard]] auto Next() -> Result<Span<UInt8>> override
    {
        if (internals::Size(this->n_data) == this->n_size) {
            internals::Resize(this->n_data, std::max<UInt>(this->n_size * 2, this->n_size + 64));
        }

        auto* base = reinterpret_cast<UInt8*>(internals::Data(this->n_data));
        const Span<UInt8> space(base + this->n_size, internals::Size(this->n_data) - this->n_size);

        this->n_size = internals::Size(this->n_data);
        this->n_lastNext = space.size();

        return space;
    }

    NOELDOC_SEE("violet::io::experimental::ZeroCopyOutputStream::Backup(violet::UInt)")
    void Backup(UInt count) override
    {
        VIOLET_ASSERT(count <= this->n_lastNext, "Backup() past the last Next()");

        this->n_size -= count;
        this->n_lastNext = 0;
    }

    NOELDOC_SEE("violet::io::experimental::ZeroCopyOutputStream::ByteCount()")
    [[nodiscard]] auto ByteCount() const noexcept -> UInt64 override
    {
        return this->n_size;
    }

    [[nodiscard]]
    auto Get() const noexcept -> Span<const UInt8>
    {
        return internals::AsSpan(this->n_data).first(this->n_size);
    }

    [[nodiscard]]
    auto Take() && -> Container
    {
        internals::Resize(this->n_data, this->n_size);
        return VIOLET_MOVE(this->n_data);
    }

private:
    Container n_data{};
    UInt n_size = 0; ///< bytes written; `n_data` may be longer while a `Next()` buffer is out
    UInt n_lastNext = 0;
};

using StringOutputStream = ContainerOutputStream<violet::String>;
using VecOutputStream = ContainerOutputStream<violet::Vec<violet::UInt8>>;

} // namespace violet::io::experimental
