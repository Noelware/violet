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

namespace violet::fs::experimental {

TEST(FileSystems, DefaultIsLocal)
{
    auto& fs = FileSystems::Default();
    EXPECT_EQ(fs.Provider().Scheme(), "file");
    EXPECT_TRUE(fs.Opened());
    EXPECT_FALSE(fs.RootDirectories().empty());
}

TEST(FileSystems, LocalProviderIsRegistered)
{
    auto provider = FileSystems::Provider("file");
    ASSERT_TRUE(provider);
    EXPECT_EQ(provider->Scheme(), "file");

    EXPECT_FALSE(FileSystems::Provider("definitely-not-a-scheme"));
}

TEST(FileSystems, ProvidersSpanContainsLocal)
{
    auto providers = FileSystems::Providers();
    ASSERT_FALSE(providers.empty());

    bool found = false;
    for (const auto* provider: providers) {
        found = found || provider->Scheme() == "file";
    }

    EXPECT_TRUE(found);
}

} // namespace violet::fs::experimental
