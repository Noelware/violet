# 🌺💜 Violet: Extended C++ standard library
# Copyright (c) 2025-2027 Noelware, LLC. <team@noelware.org>, et al.
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:
#
# The above copyright notice and this permission notice shall be included in all
# copies or substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
# SOFTWARE.

load("@rules_cc//cc:defs.bzl", "cc_library", "cc_test")
load("//buildsystem/bazel:cc/defs.bzl", "sanitizer", other_copts = "copts", other_defines = "defines")
load(":version.bzl", "DEVBUILD", "encode_as_int")

def violet_cc_library(
        name,
        deps = [],
        copts = [],
        linkopts = [],
        defines = [],
        local_defines = [],
        **kwargs):
    if "includes" in kwargs:
        fail("`violet_cc_library`(%s) defined `includes` but it is not allowed" % name)

    return cc_library(
        name = name,
        deps = deps + ["//:include_hack", "//buildsystem/bazel/flags:backwards_stl_defines"],
        copts = copts + other_copts + sanitizer["copts"],
        linkopts = linkopts + sanitizer["linkopts"],
        includes = ["include"],
        local_defines = ["VIOLET_BUILDING"] + local_defines,
        defines = defines + other_defines + [
            "VIOLET_BUILDSYSTEM_BAZEL",
            ("VIOLET_VERSION=%d" % encode_as_int()),
            ("VIOLET_DEVBUILD=%d" % (1 if DEVBUILD else 0)),
        ] + select({
            "//buildsystem/bazel/flags:abseil_enabled": ["VIOLET_FEATURE_ABSEIL=1"],
            "//conditions:default": [],
        }),
        **kwargs
    )

def violet_cc_test(
        name,
        deps = [],
        size = "small",
        copts = [],
        linkopts = [],
        env = {},
        with_gtest_main = True,
        **kwargs):
    if "visibility" in kwargs:
        fail("`violet_cc_test`(%s) defined `visibility` but all tests are marked as private")

    return cc_test(
        name = name,
        deps = deps + ["@googletest//:gtest"] + (["@googletest//:gtest_main"] if with_gtest_main else []),
        copts = copts + sanitizer["copts"],
        linkopts = linkopts + sanitizer["copts"],
        env = env | sanitizer["env"],
        visibility = ["//visibility:private"],
        size = size,
        **kwargs
    )

def violet_cc_runfile_test(name, deps = [], **kwargs):
    return violet_cc_test(
        name = name,
        with_gtest_main = False,
        deps = deps + ["//violet/testing:runfiles", "//violet/testing:runfiles_main"],
        **kwargs
    )
