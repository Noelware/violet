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

#if VIOLET_PLATFORM(APPLE_MACOS)
#include <violet/Experimental/Filesystem/OS/File.h>
#include <violet/Experimental/Filesystem/Unix/internals.h>

#include <fcntl.h>
#include <unistd.h>

namespace violet::fs::experimental {

using io::experimental::Result;

auto OSFile::Sync() -> Result<void>
{
    // `fsync` on macOS doesn't flush the drive's own cache; `F_FULLFSYNC` does. Some filesystems
    // (network shares, FAT) don't support it, so fall back.
    if (::fcntl(this->n_fd.Get(), F_FULLFSYNC) == 0) {
        return {};
    }

    if (VIOLET_PERFORM(::fsync(this->n_fd.Get())) == -1) {
        return Err(io::experimental::Error::OSError());
    }

    return {};
}

auto OSFile::SyncData() -> Result<void>
{
    return this->Sync();
}

auto OSFile::Locked() const noexcept -> Result<bool>
{
    return Err(VIOLET_IO_ERROR(Unsupported, "macOS can't report `flock` state"));
}

} // namespace violet::fs::experimental

#endif
