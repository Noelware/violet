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

#include <violet/Language/Macros.h>

#if VIOLET_PLATFORM(UNIX)

#include <violet/Experimental/Filesystem/Metadata.h>
#include <violet/Experimental/Filesystem/OS/File.h>
#include <violet/Experimental/Filesystem/Unix/internals.h>

#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

using namespace violet::io::experimental;
using namespace violet::experimental::chrono;

namespace violet::fs::experimental {
namespace {

using io::experimental::Result;
using violet::experimental::ptr::Unique;

constexpr Int64 kNanosPerSecond = 1'000'000'000;

auto flockRetry(RawFd fd, Int32 operation) noexcept -> Result<void>
{
    if (VIOLET_PERFORM(::flock(fd, operation)) == -1) {
        return Err(io::experimental::Error::OSError());
    }

    return {};
}

auto toTimespec(const Optional<TimePoint>& time) noexcept -> struct timespec {
    if (!time.HasValue()) {
        return {.tv_sec = 0, .tv_nsec = UTIME_OMIT};
    }

    const auto nanos = time->ToUnixNanos();
    Int64 secs = nanos / kNanosPerSecond;
    Int64 rest = nanos % kNanosPerSecond;

    if (rest < 0) {
        secs -= 1;
        rest += kNanosPerSecond;
    }

    return {
        .tv_sec = static_cast<time_t>(secs),
        .tv_nsec = static_cast<Int32>(rest),
    };
}

} // namespace

OSFileScopeLock::~OSFileScopeLock()
{
    if (this->n_fd) {
        static_cast<void>(::flock(this->n_fd.Get(), LOCK_UN));
    }
}

OSFile::~OSFile() = default;

auto OSFile::FromRaw(RawFd fd) noexcept -> OSFile
{
    return OSFile(io::experimental::Descriptor::FromRaw(fd));
}

auto OSFile::Metadata() -> Result<struct Metadata>
{
    return violet::fs::experimental::Metadata::For(this->n_fd.Get());
}

auto OSFile::SetLength(UInt64 size) -> Result<void>
{
    if (VIOLET_PERFORM(::ftruncate(this->n_fd.Get(), static_cast<off_t>(size))) == -1) {
        return Err(io::experimental::Error::OSError());
    }

    return {};
}

auto OSFile::Close() -> Result<void>
{
    return this->n_fd.Close();
}

auto OSFile::Read(Span<UInt8> buf) -> Result<UInt>
{
    return this->n_fd.Read(buf);
}

auto OSFile::Write(Span<const UInt8> buf) -> Result<UInt>
{
    return this->n_fd.Write(buf);
}

auto OSFile::Seek(SeekFrom pos) -> Result<UInt64>
{
    using Whence = SeekFrom::Whence;

    Int32 whence = SEEK_SET;
    switch (pos.From) {
    case Whence::Start:
        whence = SEEK_SET;
        break;

    case Whence::Current:
        whence = SEEK_CUR;
        break;

    case Whence::End:
        whence = SEEK_END;
        break;
    }

    const auto offset = ::lseek(this->n_fd.Get(), static_cast<off_t>(pos.Offset), whence);
    if (offset == -1) {
        return Err(io::experimental::Error::OSError());
    }

    return static_cast<UInt64>(offset);
}

auto OSFile::ReadAt(Span<UInt8> buf, UInt64 offset) -> Result<UInt>
{
    const auto read = VIOLET_PERFORM(::pread(this->n_fd.Get(), buf.data(), buf.size(), static_cast<off_t>(offset)));
    if (read == -1) {
        return Err(io::experimental::Error::OSError());
    }

    return static_cast<UInt>(read);
}

auto OSFile::WriteAt(Span<const UInt8> buf, UInt64 offset) -> Result<UInt>
{
    const auto written = VIOLET_PERFORM(::pwrite(this->n_fd.Get(), buf.data(), buf.size(), static_cast<off_t>(offset)));
    if (written == -1) {
        return Err(io::experimental::Error::OSError());
    }

    return static_cast<UInt>(written);
}

auto OSFile::SetPermissions(Permissions permissions) -> Result<void>
{
    if (VIOLET_PERFORM(::fchmod(this->n_fd.Get(), static_cast<mode_t>(permissions.Get().Bits()))) == -1) {
        return Err(io::experimental::Error::OSError());
    }

    return {};
}

auto OSFile::SetTimes(Optional<TimePoint> accessed, Optional<TimePoint> modified) -> Result<void>
{
    const struct timespec times[2] = {
        toTimespec(accessed),
        toTimespec(modified),
    };

    if (::futimens(this->n_fd.Get(), times) == -1) {
        return Err(io::experimental::Error::OSError());
    }

    return {};
}

auto OSFile::TryClone() const -> Result<Unique<File>>
{
    const Int32 fd = ::fcntl(this->n_fd.Get(), F_DUPFD_CLOEXEC, 0);
    if (fd == -1) {
        return Err(io::experimental::Error::OSError());
    }

    return Unique<File>::New<OSFile>(OSFile::FromRaw(fd));
}

auto OSFile::Lock() const noexcept -> Result<void>
{
    return flockRetry(this->n_fd.Get(), LOCK_EX);
}

auto OSFile::SharedLock() const noexcept -> Result<void>
{
    return flockRetry(this->n_fd.Get(), LOCK_SH);
}

auto OSFile::Unlock() const noexcept -> Result<void>
{
    return flockRetry(this->n_fd.Get(), LOCK_UN);
}

auto OSFile::NewScopedLock() const noexcept -> Result<OSFileScopeLock>
{
    VIOLET_TRY_VOID(this->Lock());
    return OSFileScopeLock(this->Borrow());
}

auto OSFile::NewSharedScopeLock() const noexcept -> Result<OSFileScopeLock>
{
    VIOLET_TRY_VOID(this->SharedLock());
    return OSFileScopeLock(this->Borrow());
}

} // namespace violet::fs::experimental

#endif
