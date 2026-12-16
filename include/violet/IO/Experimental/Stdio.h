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

#include <violet/Experimental/Memory/NonNull.h>
#include <violet/Experimental/Mutex.h>
#include <violet/IO/Experimental/BufferedInputStream.h>
#include <violet/IO/Experimental/BufferedOutputStream.h>
#include <violet/IO/Experimental/InputStream.h>
#include <violet/IO/Experimental/OutputStream.h>
#include <violet/IO/Experimental/ZeroCopyInputStream.h>
#include <violet/IO/Experimental/ZeroCopyOutputStream.h>

namespace violet::io::experimental {

struct Stdin;
struct Stdout;

struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") StdinLock final: public InputStream,
                                                                         public ZeroCopyInputStream {
    VIOLET_DISALLOW_CONSTRUCTOR(StdinLock);
    VIOLET_DISALLOW_COPY(StdinLock);

    VIOLET_IMPLICIT StdinLock(StdinLock&& other) noexcept
        : InputStream(VIOLET_MOVE(other))
        , ZeroCopyInputStream(VIOLET_MOVE(other))
        , n_lock(VIOLET_MOVE(other.n_lock))
        , n_buf(std::exchange(other.n_buf, violet::experimental::ptr::NonNull<BufferedInputStream>::Dangling()))
    {
    }

    auto operator=(StdinLock&& other) noexcept -> StdinLock& = delete;

    ~StdinLock() override = default;

    NOELDOC_SEE("violet::io::experimental::InputStream::Read(violet::Span<violet::UInt8>)")
    [[nodiscard]] auto Read(Span<UInt8> buf) -> Result<UInt> override
    {
        return this->n_buf->Read(buf);
    }

    NOELDOC_SEE("violet::io::experimental::InputStream::Skip(violet::UInt64)")
    [[nodiscard]] auto Skip(UInt64 count) -> Result<UInt64> override
    {
        return this->n_buf->Skip(count);
    }

    NOELDOC_SEE("violet::io::experimental::ZeroCopyInputStream::Next()")
    [[nodiscard]] auto Next() -> Result<Span<const UInt8>> override
    {
        return this->n_buf->Next();
    }

    NOELDOC_SEE("violet::io::experimental::ZeroCopyInputStream::Backup(violet::UInt)")
    void Backup(UInt count) override
    {
        this->n_buf->Backup(count);
    }

    NOELDOC_SEE("violet::io::experimental::ZeroCopyInputStream::NextOwned(violet::UInt)")
    [[nodiscard]] auto NextOwned(UInt max = static_cast<UInt>(-1)) -> Result<violet::experimental::Buf> override
    {
        return this->n_buf->NextOwned(max);
    }

    NOELDOC_SEE("violet::io::experimental::ZeroCopyInputStream::ByteCount()")
    [[nodiscard]] auto ByteCount() const noexcept -> UInt64 override
    {
        return this->n_buf->ByteCount();
    }

private:
    friend struct Stdin;

    VIOLET_IMPLICIT StdinLock(
        violet::experimental::UniqueLock<violet::experimental::RecursiveMutex> lock, BufferedInputStream& buf) noexcept
        : n_lock(VIOLET_MOVE(lock))
        , n_buf(buf)
    {
    }

    violet::experimental::UniqueLock<violet::experimental::RecursiveMutex> n_lock;
    violet::experimental::ptr::NonNull<BufferedInputStream> n_buf;
};

struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") Stdin final: public InputStream {
    VIOLET_IMPLICIT_COPY_AND_MOVE(Stdin);

    VIOLET_IMPLICIT Stdin() noexcept = default;
    ~Stdin() override = default;

    NOELDOC_SEE("violet::io::experimental::InputStream::Read(violet::Span<violet::UInt8>)")
    [[nodiscard]] auto Read(Span<UInt8> buf) -> Result<UInt> override
    {
        return this->Lock().Read(buf);
    }

    [[nodiscard]]
    auto Lock() -> StdinLock;
};

struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") StdoutLock final: public OutputStream,
                                                                          public ZeroCopyOutputStream {
    VIOLET_DISALLOW_CONSTRUCTOR(StdoutLock);
    VIOLET_DISALLOW_COPY(StdoutLock);

    VIOLET_IMPLICIT StdoutLock(StdoutLock&& other) noexcept
        : OutputStream(VIOLET_MOVE(other))
        , ZeroCopyOutputStream(VIOLET_MOVE(other))
        , n_lock(VIOLET_MOVE(other.n_lock))
        , n_buf(std::exchange(other.n_buf, violet::experimental::ptr::NonNull<BufferedOutputStream>::Dangling()))
    {
    }

    auto operator=(StdoutLock&& other) noexcept -> StdinLock& = delete;

    ~StdoutLock() override = default;

    NOELDOC_SEE("violet::io::experimental::OutputStream::Write(violet::Span<const violet::UInt8>)")
    [[nodiscard]] auto Write(Span<const UInt8> buf) -> Result<UInt> override
    {
        return this->n_buf->Write(buf);
    }

    NOELDOC_SEE("violet::io::experimental::OutputStream::Flush()")
    [[nodiscard]] auto Flush() -> Result<void> override
    {
        return this->n_buf->Flush();
    }

    NOELDOC_SEE("violet::io::experimental::ZeroCopyOutputStream::Next()")
    [[nodiscard]] auto Next() -> Result<Span<UInt8>> override
    {
        return this->n_buf->Next();
    }

    NOELDOC_SEE("violet::io::experimental::ZeroCopyOutputStream::Backup(violet::UInt)")
    void Backup(UInt count) override
    {
        this->n_buf->Backup(count);
    }

    NOELDOC_SEE("violet::io::experimental::ZeroCopyOutputStream::ByteCount()")
    [[nodiscard]] auto ByteCount() const noexcept -> UInt64 override
    {
        return this->n_buf->ByteCount();
    }

private:
    friend struct Stdout;

    VIOLET_IMPLICIT StdoutLock(
        violet::experimental::UniqueLock<violet::experimental::RecursiveMutex> lock, BufferedOutputStream& buf) noexcept
        : n_lock(VIOLET_MOVE(lock))
        , n_buf(buf)
    {
    }

    violet::experimental::UniqueLock<violet::experimental::RecursiveMutex> n_lock;
    violet::experimental::ptr::NonNull<BufferedOutputStream> n_buf;
};

struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") Stdout final: public OutputStream {
    VIOLET_IMPLICIT Stdout() noexcept = default;
    VIOLET_IMPLICIT_COPY_AND_MOVE(Stdout);
    ~Stdout() override = default;

    NOELDOC_SEE("violet::io::experimental::OutputStream::Write(violet::Span<const violet::UInt8>)")
    [[nodiscard]] auto Write(Span<const UInt8> buf) -> Result<UInt> override
    {
        return this->Lock().Write(buf);
    }

    NOELDOC_SEE("violet::io::experimental::OutputStream::Flush()")
    [[nodiscard]] auto Flush() -> Result<void> override
    {
        return this->Lock().Flush();
    }

    [[nodiscard]]
    auto Lock() -> StdoutLock;
};

struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") Stderr final: public OutputStream {
    VIOLET_IMPLICIT Stderr() noexcept = default;
    VIOLET_IMPLICIT_COPY_AND_MOVE(Stderr);
    ~Stderr() override = default;

    NOELDOC_SEE("violet::io::experimental::OutputStream::Write(violet::Span<const violet::UInt8>)")
    [[nodiscard]] auto Write(Span<const UInt8> buf) -> Result<UInt> override;
};

} // namespace violet::io::experimental
