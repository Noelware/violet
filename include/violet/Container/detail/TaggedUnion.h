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

#include <violet/Violet.h>

#include <memory>
#include <type_traits>
#include <utility>

namespace NOELDOC_HIDE violet {
namespace container_internal {

struct EmptyAlternative final { };

template<typename A, typename B>
concept trivially_destructible_pair = std::is_trivially_destructible_v<A> && std::is_trivially_destructible_v<B>;

template<typename A, typename B>
concept trivially_copy_constructible_pair
    = std::is_trivially_copy_constructible_v<A> && std::is_trivially_copy_constructible_v<B>;

template<typename A, typename B>
concept trivially_move_constructible_pair
    = std::is_trivially_move_constructible_v<A> && std::is_trivially_move_constructible_v<B>;

template<typename A, typename B>
concept trivially_copy_assignable_pair = trivially_copy_constructible_pair<A, B> && trivially_destructible_pair<A, B>
    && std::is_trivially_copy_assignable_v<A> && std::is_trivially_copy_assignable_v<B>;

template<typename A, typename B>
concept trivially_move_assignable_pair = trivially_move_constructible_pair<A, B> && trivially_destructible_pair<A, B>
    && std::is_trivially_move_assignable_v<A> && std::is_trivially_move_assignable_v<B>;

/// A `bool` and a union holding either an `A` or a `B`, with special members that are
/// trivial whenever both alternatives' are.
template<typename A, typename B>
struct TaggedUnion {
    template<UInt I>
    using alternative_t = std::conditional_t<I == 0, A, B>;

    template<typename... Args>
        requires std::is_constructible_v<A, Args...>
    constexpr VIOLET_EXPLICIT TaggedUnion(std::in_place_index_t<0>, Args&&... args) noexcept(
        std::is_nothrow_constructible_v<A, Args...>)
        : n_holds_first(true)
        , First(VIOLET_FWD(Args, args)...)
    {
    }

    template<typename... Args>
        requires std::is_constructible_v<B, Args...>
    constexpr VIOLET_EXPLICIT TaggedUnion(std::in_place_index_t<1>, Args&&... args) noexcept(
        std::is_nothrow_constructible_v<B, Args...>)
        : n_holds_first(false)
        , Second(VIOLET_FWD(Args, args)...)
    {
    }

    constexpr ~TaggedUnion()
        requires trivially_destructible_pair<A, B>
    = default;

    constexpr ~TaggedUnion()
    {
        this->destroy();
    }

    constexpr TaggedUnion(const TaggedUnion&)
        requires trivially_copy_constructible_pair<A, B>
    = default;

    constexpr TaggedUnion(const TaggedUnion& other) noexcept(
        std::is_nothrow_copy_constructible_v<A> && std::is_nothrow_copy_constructible_v<B>)
        requires(std::is_copy_constructible_v<A> && std::is_copy_constructible_v<B>
            && !trivially_copy_constructible_pair<A, B>)
        : n_holds_first(other.n_holds_first)
    {
        if (n_holds_first) {
            std::construct_at(std::addressof(this->First), other.First);
        } else {
            std::construct_at(std::addressof(this->Second), other.Second);
        }
    }

    constexpr TaggedUnion(TaggedUnion&&)
        requires trivially_move_constructible_pair<A, B>
    = default;

    constexpr TaggedUnion(TaggedUnion&& other) noexcept(
        std::is_nothrow_move_constructible_v<A> && std::is_nothrow_move_constructible_v<B>)
        requires(std::is_move_constructible_v<A> && std::is_move_constructible_v<B>
            && !trivially_move_constructible_pair<A, B>)
        : n_holds_first(other.n_holds_first)
    {
        if (n_holds_first) {
            std::construct_at(std::addressof(this->First), VIOLET_MOVE(other.First));
        } else {
            std::construct_at(std::addressof(this->Second), VIOLET_MOVE(other.Second));
        }
    }

    constexpr auto operator=(const TaggedUnion&) -> TaggedUnion&
        requires trivially_copy_assignable_pair<A, B>
    = default;

    constexpr auto operator=(const TaggedUnion& other) -> TaggedUnion&
        requires(
            std::is_copy_constructible_v<A> && std::is_copy_constructible_v<B> && !trivially_copy_assignable_pair<A, B>)
    {
        if (this != &other) {
            if (other.n_holds_first) {
                assign<0>(other.First);
            } else {
                assign<1>(other.Second);
            }
        }

        return *this;
    }

    constexpr auto operator=(TaggedUnion&&) -> TaggedUnion&
        requires trivially_move_assignable_pair<A, B>
    = default;

    constexpr auto operator=(TaggedUnion&& other) noexcept(std::is_nothrow_move_constructible_v<A>
        && std::is_nothrow_move_assignable_v<A> && std::is_nothrow_move_constructible_v<B>
        && std::is_nothrow_move_assignable_v<B>) -> TaggedUnion&
        requires(
            std::is_move_constructible_v<A> && std::is_move_constructible_v<B> && !trivially_move_assignable_pair<A, B>)
    {
        if (this != &other) {
            if (other.n_holds_first) {
                assign<0>(VIOLET_MOVE(other.First));
            } else {
                assign<1>(VIOLET_MOVE(other.Second));
            }
        }

        return *this;
    }

    template<UInt I>
    [[nodiscard]]
    constexpr auto Holds() const noexcept -> bool
    {
        return n_holds_first == (I == 0);
    }

    template<UInt I>
    [[nodiscard]]
    constexpr auto Get() & noexcept -> alternative_t<I>&
    {
        if constexpr (I == 0) {
            return this->First;
        } else {
            return this->Second;
        }
    }

    template<UInt I>
    [[nodiscard]]
    constexpr auto Get() const& noexcept -> const alternative_t<I>&
    {
        if constexpr (I == 0) {
            return this->First;
        } else {
            return this->Second;
        }
    }

    template<UInt I>
    [[nodiscard]]
    constexpr auto Get() && noexcept -> alternative_t<I>&&
    {
        return VIOLET_MOVE(this->Get<I>());
    }

    template<UInt I>
    [[nodiscard]]
    constexpr auto Get() const&& noexcept -> const alternative_t<I>&&
    {
        return VIOLET_MOVE(this->Get<I>());
    }

    /// Destroys the active alternative and constructs alternative `I` from `args`.
    template<UInt I, typename... Args>
    constexpr void Emplace(Args&&... args) noexcept(std::is_nothrow_constructible_v<alternative_t<I>, Args...>)
    {
        using New = alternative_t<I>;

        if constexpr (std::is_nothrow_constructible_v<New, Args...>) {
            this->destroy();
            this->construct<I>(VIOLET_FWD(Args, args)...);
        } else if constexpr (std::is_nothrow_move_constructible_v<New>) {
            New tmp(VIOLET_FWD(Args, args)...);
            this->destroy();
            this->construct<I>(VIOLET_MOVE(tmp));
        } else if constexpr (I == 0 && std::is_same_v<B, EmptyAlternative>) {
            this->destroy();

            RestoreGuard guard{this};
            this->construct<0>(VIOLET_FWD(Args, args)...);
            guard.Armed = false;
        } else {
            using Other = alternative_t<1 - I>;
            static_assert(std::is_nothrow_move_constructible_v<Other>,
                "replacing an alternative requires a nothrow constructor/move on one side");

            VIOLET_DEBUG_ASSERT(Holds<1 - I>(),
                "re-constructing the same alternative requires `alternative_t<I>` to be nothrow-movable or assignable");

            Other saved(VIOLET_MOVE(Get<1 - I>()));
            this->destroy();

            struct guard_t final { // NOLINT(cppcoreguidelines-special-member-functions)
                TaggedUnion* Self;
                Other* Saved;
                bool Armed = true;

                constexpr ~guard_t()
                {
                    if (Armed) {
                        Self->template construct<1 - I>(VIOLET_MOVE(*Saved));
                    }
                }
            } guard{this, &saved};

            construct<I>(VIOLET_FWD(Args, args)...);
            guard.Armed = false;
        }
    }

private:
    bool n_holds_first;
    union {
        A First;
        B Second;
    };

    struct RestoreGuard final { // NOLINT(cppcoreguidelines-special-member-functions)
        TaggedUnion* Self;
        bool Armed = true;

        constexpr ~RestoreGuard()
        {
            if (this->Armed) {
                this->Self->template construct<1L>();
            }
        }
    };

    template<UInt I, typename... Args>
    constexpr void construct(Args&&... args) noexcept(std::is_nothrow_constructible_v<alternative_t<I>, Args...>)
    {
        if constexpr (I == 0) {
            std::construct_at(std::addressof(this->First), VIOLET_FWD(Args, args)...);
        } else {
            std::construct_at(std::addressof(this->Second), VIOLET_FWD(Args, args)...);
        }

        this->n_holds_first = I == 0L;
    }

    constexpr void destroy() noexcept
    {
        if (this->n_holds_first) {
            std::destroy_at(std::addressof(this->First));
        } else {
            std::destroy_at(std::addressof(this->Second));
        }
    }

    template<UInt I, typename U>
    constexpr void assign(U&& value)
    {
        if constexpr (std::is_assignable_v<alternative_t<I>&, U&&>) {
            if (this->Holds<I>()) {
                this->Get<I>() = VIOLET_FWD(U, value);
                return;
            }
        }

        this->Emplace<I>(VIOLET_FWD(U, value));
    }
};

} // namespace container_internal
} // namespace NOELDOC_HIDE violet
