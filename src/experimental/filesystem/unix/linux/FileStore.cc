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

#if VIOLET_PLATFORM(LINUX)

#include <violet/Experimental/Filesystem/Unix/internals.h>
#include <violet/Experimental/Numeric.h>

#include <cstdlib>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>

using namespace violet::io::experimental;
using namespace violet::experimental;
using namespace violet::filesystem;

namespace violet::fs::experimental::internal {
namespace {

using io::experimental::Result;

struct LinuxMount final {
    MountEntry Entry;
    UInt64 Major = 0;
    UInt64 Minor = 0;
};

auto readProcFile(const char* path) -> Result<String>
{
    const auto fd = Descriptor::FromRaw(VIOLET_PERFORM(::open(path, O_RDONLY | O_CLOEXEC)));
    if (!fd.Valid()) {
        return Err(io::experimental::Error::OSError());
    }

    String text;
    Array<UInt8, 4096> buf{};
    while (true) {
        VIOLET_TRY(const UInt read, fd.Read(buf));
        if (read == 0) {
            return text;
        }

        text.append(reinterpret_cast<const char*>(buf.data()), read);
    }
}

// `/proc/self/mountinfo` escapes spaces, tabs, newlines and backslashes as `\ooo`.
auto unescape(Str value) -> String
{
    const auto isOctal = [](char ch) -> bool { return ch >= '0' && ch <= '7'; };

    String out;
    out.reserve(value.size());
    for (UInt i = 0; i < value.size(); i++) {
        if (value[i] == '\\' && i + 3 < value.size() && isOctal(value[i + 1]) && isOctal(value[i + 2])
            && isOctal(value[i + 3])) {
            out.push_back(
                static_cast<char>(((value[i + 1] - '0') << 6) | ((value[i + 2] - '0') << 3) | (value[i + 3] - '0')));
            i += 3;
        } else {
            out.push_back(value[i]);
        }
    }

    return out;
}

auto readMountInfo() -> Result<Vec<LinuxMount>>
{
    VIOLET_TRY(const String text, readProcFile("/proc/self/mountinfo"));

    Vec<LinuxMount> mounts;
    for (Str rest = text; !rest.empty();) {
        const auto newline = rest.find('\n');
        const Str line = rest.substr(0, newline);
        rest = newline == Str::npos ? Str{} : rest.substr(newline + 1);

        // id parent major:minor root mount-point mount-options [optional...] - fstype source super-options
        Vec<Str> fields;
        for (Str remaining = line; !remaining.empty();) {
            const auto space = remaining.find(' ');
            fields.push_back(remaining.substr(0, space));
            remaining = space == Str::npos ? Str{} : remaining.substr(space + 1);
        }

        UInt separator = 6;
        while (separator < fields.size() && fields[separator] != "-") {
            separator++;
        }

        if (fields.size() < 6 || separator + 3 >= fields.size()) {
            continue;
        }

        const Str device = fields[2];
        const auto colon = device.find(':');
        if (colon == Str::npos) {
            continue;
        }

        auto major = numeric::Parse<UInt64>(device.substr(0, colon));
        auto minor = numeric::Parse<UInt64>(device.substr(colon + 1));
        if (!major || !minor) {
            continue;
        }

        LinuxMount mount;
        mount.Major = major.Value();
        mount.Minor = minor.Value();
        mount.Entry.MountPoint = unescape(fields[4]);
        ParseMountOptions(fields[5], mount.Entry.Options);
        mount.Entry.Kind = String(fields[separator + 1]);
        mount.Entry.Source = unescape(fields[separator + 2]);
        ParseMountOptions(fields[separator + 3], mount.Entry.Options);

        mounts.push_back(VIOLET_MOVE(mount));
    }

    return mounts;
}

} // namespace

auto ReadMounts() -> Result<Vec<MountEntry>>
{
    VIOLET_TRY(auto mounts, readMountInfo());

    Vec<MountEntry> entries;
    entries.reserve(mounts.size());
    for (auto& mount: mounts) {
        entries.push_back(VIOLET_MOVE(mount.Entry));
    }

    return entries;
}

auto MountFor(PathRef path) -> Result<MountEntry>
{
    struct stat st{};
    if (path.WithCStr([&](const char* cpath) -> Int32 { return ::stat(cpath, &st); }) == -1) {
        return Err(io::experimental::Error::OSError());
    }

    char* resolved = path.WithCStr([](const char* cpath) -> char* { return ::realpath(cpath, nullptr); });
    if (resolved == nullptr) {
        return Err(io::experimental::Error::OSError());
    }

    const String canonical(resolved);
    ::free(resolved);

    VIOLET_TRY(auto mounts, readMountInfo());

    LinuxMount* byDevice = nullptr;
    LinuxMount* byPrefix = nullptr;
    for (auto& mount: mounts) {
        const auto& point = mount.Entry.MountPoint;
        if (!PathRef(canonical).StartsWith(filesystem::PathRef(point))) {
            continue;
        }

        if (byPrefix == nullptr || point.size() >= byPrefix->Entry.MountPoint.size()) {
            byPrefix = &mount;
        }

        if (mount.Major == major(st.st_dev) && mount.Minor == minor(st.st_dev)
            && (byDevice == nullptr || point.size() >= byDevice->Entry.MountPoint.size())) {
            byDevice = &mount;
        }
    }

    auto* best = byDevice != nullptr ? byDevice : byPrefix;
    if (best == nullptr) {
        return Err(VIOLET_IO_ERROR(NotFound, "no mount holds this path"));
    }

    return VIOLET_MOVE(best->Entry);
}

} // namespace violet::fs::experimental::internal

#endif
