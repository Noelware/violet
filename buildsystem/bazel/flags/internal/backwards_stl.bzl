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

load("@bazel_skylib//rules:common_settings.bzl", "BuildSettingInfo")
load("@rules_cc//cc/common:cc_common.bzl", "cc_common")
load("@rules_cc//cc/common:cc_info.bzl", "CcInfo")

def _backwards_stl_defines_impl(ctx):
    enabled = [
        value
        for raw in ctx.attr._flag[BuildSettingInfo].value
        for value in raw.split(",")
        if value
    ]

    unknown = [value for value in enabled if value not in ctx.attr.known]
    if unknown:
        fail("`--//buildsystem/bazel/flags:backwards_stl`: unknown value(s) [%s]; expected any of %s" % (unknown, ctx.attr.known))

    defines = [
        "VIOLET_FEATURE_BACKWARDS_%s=%d" % (name.upper() if name == "absl_status" else ("STL_%s" % name.upper()), 1 if name in enabled else 0)
        for name in ctx.attr.known
    ]

    return [
        CcInfo(
            compilation_context = cc_common.create_compilation_context(
                defines = depset(defines),
            ),
        ),
    ]

backwards_stl_defines = rule(
    implementation = _backwards_stl_defines_impl,
    doc = "Turns `--//buildsystem/bazel/flags:backwards_stl` into `VIOLET_FEATURE_BACKWARDS_STL_*` defines for dependents.",
    attrs = {
        "known": attr.string_list(mandatory = True),
        "_flag": attr.label(default = "//buildsystem/bazel/flags:backwards_stl"),
    },
)
