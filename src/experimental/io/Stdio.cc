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

#include <violet/IO/Experimental/Descriptor.h>
#include <violet/IO/Experimental/Stdio.h>

#include <cstdlib>

#if VIOLET_PLATFORM(UNIX)
#include <unistd.h>

#define VIOLET_STDIN_FD STDIN_FILENO
#define VIOLET_STDOUT_FD STDOUT_FILENO
#define VIOLET_STDERR_FD STDERR_FILENO
#else
#error platform not supported; add a condition above this error statement
#endif

using namespace violet::experimental;

namespace violet::io::experimental {
namespace {

struct RawFdStream final: public InputStream, public OutputStream {
    VIOLET_IMPLICIT RawFdStream() = delete;
    VIOLET_EXPLICIT RawFdStream(RawFd fd)
        : n_fd(fd)
    {
    }

    [[nodiscard]]
    auto Read(Span<UInt8> buf) -> Result<UInt> override
    {
        return fd_internal::read(this->n_fd, buf);
    }

    [[nodiscard]]
    auto Write(Span<const UInt8> buf) -> Result<UInt> override
    {
        return fd_internal::write(this->n_fd, buf);
    }

private:
    RawFd n_fd;
};

struct In final {
    RecursiveMutex Mutex;
    BufferedInputStream Buffer{RawFdStream{VIOLET_STDIN_FD}};
};

struct Out final {
    RecursiveMutex Mutex;
    BufferedOutputStream Buffer{RawFdStream{VIOLET_STDOUT_FD}};
};

auto in() -> In&
{
    static auto* state = new In();
    return *state;
}

auto out() -> Out&
{
    static auto* state = [] -> Out* {
        auto* created = new Out();
        std::atexit([] -> void {
            std::scoped_lock lock(out().Mutex);
            static_cast<void>(out().Buffer.Flush());
        });

        return created;
    }();

    return *state;
}

} // namespace

auto Stdin::Lock() -> StdinLock
{
    auto& state = in();
    return {violet::experimental::UniqueLock{state.Mutex}, state.Buffer};
}

auto Stdout::Lock() -> StdoutLock
{
    auto& state = out();
    return {violet::experimental::UniqueLock{state.Mutex}, state.Buffer};
}

auto Stderr::Write(Span<const UInt8> buf) -> Result<UInt>
{
    return fd_internal::write(VIOLET_STDERR_FD, buf);
}

} // namespace violet::io::experimental
