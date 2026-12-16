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

#include <violet/Experimental/Filesystem/Unix/Mode.h>

namespace violet::fs::experimental::posix {

auto Mode::ToString() const -> String
{
    const auto special = [](bool exec, bool flag, char set) -> char {
        if (flag) {
            return exec ? set : static_cast<char>(set - ('a' - 'A'));
        }

        return exec ? 'x' : '-';
    };

    String out(9, '-');
    out[0] = this->OwnerCanRead() ? 'r' : '-';
    out[1] = this->OwnerCanWrite() ? 'w' : '-';
    out[2] = special(this->OwnerCanExecute(), this->HasSetUID(), 's');
    out[3] = this->GroupCanRead() ? 'r' : '-';
    out[4] = this->GroupCanWrite() ? 'w' : '-';
    out[5] = special(this->GroupCanExecute(), this->HasSetGID(), 's');
    out[6] = this->OtherCanRead() ? 'r' : '-';
    out[7] = this->OtherCanWrite() ? 'w' : '-';
    out[8] = special(this->OtherCanExecute(), this->Sticky(), 't');

    return out;
}

} // namespace violet::fs::experimental::posix

#endif
