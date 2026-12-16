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

#include <gtest/gtest.h>
#include <violet/Experimental/Filesystem.h>
#include <violet/Experimental/Filesystem/Extensions/XAttr.h>

namespace violet::fs::experimental {
namespace xattr = violet::fs::experimental::ext;

TEST(XAttr, SetGetListRemove)
{
    auto file = CreateAnonTempFile();
    ASSERT_TRUE(file) << file.Error();

    const Vec<UInt8> value{'v', '1'};
    auto set = xattr::SetXAttr(file->Borrow(), "user.violet.test", value);
    if (!set && set.Error().Kind() == io::experimental::ErrorKind::Unsupported) {
        GTEST_SKIP() << "filesystem doesn't support user xattrs";
    }

    ASSERT_TRUE(set) << set.Error();

    auto got = xattr::GetXAttr(file->Borrow(), "user.violet.test");
    ASSERT_TRUE(got) << got.Error();
    ASSERT_TRUE(*got);
    EXPECT_EQ(**got, value);

    auto iter = xattr::XAttrs(file->Borrow());
    ASSERT_TRUE(iter) << iter.Error();

    bool found = false;
    while (auto item = iter->Next()) {
        ASSERT_TRUE(*item) << item->Error();
        if ((*item)->First == "user.violet.test") {
            found = true;
            EXPECT_EQ((*item)->Second, value);
        }
    }

    EXPECT_TRUE(found);

    auto removed = xattr::RemoveXAttr(file->Borrow(), "user.violet.test");
    ASSERT_TRUE(removed) << removed.Error();

    auto gone = xattr::GetXAttr(file->Borrow(), "user.violet.test");
    ASSERT_TRUE(gone) << gone.Error();
    EXPECT_FALSE(*gone);
}
} // namespace violet::fs::experimental
