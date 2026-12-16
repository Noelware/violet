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

#include <violet/Experimental/Filesystem/File.h>

using namespace violet::experimental;
using namespace violet::io::experimental;

namespace violet::fs::experimental {

using io::experimental::Result;

File::~File() = default;

auto File::ReadAt(Span<UInt8> buf, UInt64 offset) -> Result<UInt>
{
    VIOLET_TRY(const auto previous, this->Position());
    VIOLET_TRY_VOID(this->Seek(SeekFrom::Start(offset)));

    auto read = this->Read(buf);
    VIOLET_TRY_VOID(this->Seek(SeekFrom::Start(previous)));

    return read;
}

auto File::WriteAt(Span<const UInt8> buf, UInt64 offset) -> Result<UInt>
{
    VIOLET_TRY(const auto previous, this->Position());
    VIOLET_TRY_VOID(this->Seek(SeekFrom::Start(offset)));

    auto written = this->Write(buf);
    VIOLET_TRY_VOID(this->Seek(SeekFrom::Start(previous)));

    return written;
}

auto File::ReadExactAt(Span<UInt8> buf, UInt64 offset) -> Result<void>
{
    while (!buf.empty()) {
        VIOLET_TRY(const UInt read, this->ReadAt(buf, offset));
        if (read == 0) {
            return Err(VIOLET_IO_ERROR(UnexpectedEof, "`File::ReadExactAt`: file ended before the buffer was filled"));
        }

        buf = buf.subspan(read);
        offset += read;
    }

    return {};
}

auto File::WriteAllAt(Span<const UInt8> buf, UInt64 offset) -> io::experimental::Result<void>
{
    while (!buf.empty()) {
        VIOLET_TRY(const UInt written, this->WriteAt(buf, offset));
        if (written == 0) {
            return Err(VIOLET_IO_ERROR(WriteZero, "`File::WriteAllAt`: failed to write the whole buffer"));
        }

        buf = buf.subspan(written);
        offset += written;
    }

    return {};
}

} // namespace violet::fs::experimental
