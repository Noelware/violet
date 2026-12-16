### 🌺💜 Violet
#### *Noelware's extended C++ standard library*
**Violet** is a C++20 (and newer) library that extends the C++ standard library with Rust-inspired types, such as `Optional`, `Result`, iterator adapters, and `anyhow`-style errors, together with cross-platform filesystem, I/O, and subprocess APIs.

> [!IMPORTANT]
> **Violet** is experimental and not production-ready: expect breaking changes between releases. Please report bugs on [GitHub Issues](https://github.com/Noelware/violet/issues/new).

## Example
```cpp
#include <violet/Container/Result.h>

using violet::Err;
using violet::Int32;
using violet::Result;
using violet::String;

auto Half(Int32 value) -> Result<Int32, String>
{
    if (value % 2 != 0) {
        return Err(String("odd number"));
    }

    return value / 2;
}

auto Quarter(Int32 value) -> Result<Int32, String>
{
    // Returns the error early, or declares `half` from the value.
    VIOLET_TRY(auto half, Half(value));
    return Half(half);
}
```

```python
cc_binary(
    name = "example",
    srcs = ["example.cc"],
    deps = ["@violet//violet/container:result"],
)
```

## Frameworks
Each framework is a set of Bazel targets under `@violet//violet/...`. Stable frameworks follow the **breaking** markers in the [changelog](./CHANGELOG.md). Everything under `Experimental/` (headers) and `::experimental` (namespaces) can change in any release.

| Framework | Bazel package | What's in it |
| :-------- | :------------ | :----------- |
| **Noelware.Violet** | `//violet`, `//violet/container`, `//violet/iterator` | `Optional`, `Result`, iterator adapters, strings, `anyhow`, `SmolString`, panics and assertions |
| **Noelware.Violet.Events** | `//violet/events` | Event emitters |
| **Noelware.Violet.Filesystem** | `//violet/filesystem` | Paths, files, metadata, permissions, temporary files, extended attributes |
| **Noelware.Violet.IO** | `//violet/io` | Descriptors, `Read`/`Write`, I/O errors |
| **Noelware.Violet.Subprocess** | `//violet/subprocess` | Spawning processes and capturing their output |
| **Noelware.Violet.Testing** | `//violet/testing` | Runfiles and stream capturing for tests |
| **Noelware.Violet.Experimental** | `//violet/experimental/...` | Collections, filesystem, I/O streams, logging, threading, synchronization, time, and more |

## Versioning
**Violet** uses a calendar-based version scheme, `year.month[.revision][-channel[.patch]]`:

* `26.11`
* `26.11.1`
* `26.12-dev`
* `26.12-dev.1`

The version tells you when a release was made. It doesn't follow [SemVer](https://semver.org); breaking changes are listed in the [changelog](./CHANGELOG.md) instead.

## Requirements
| | Supported |
| :- | :- |
| C++ standard | C++20, C++23, C++26 |
| Compilers | GCC 14 or higher, Clang 20 or higher (libstdc++ and libc++) |
| Platforms | Linux and macOS. Windows is partially supported |
| Build systems | Bazel 8.6 or higher, with Bzlmod |

Every supported compiler and C++ standard is tested in CI on Linux, along with builds with and without exceptions, RTTI, and Abseil, and with the sanitizers.

## Installation
### Bazel
Bazel is the primary build system. Only Bzlmod is supported, not the legacy `WORKSPACE` setup. Violet isn't on the Bazel Central Registry yet, so pin a commit:

```python
bazel_dep(name = "violet", version = "<version from .violet-version>")
git_override(
    module_name = "violet",
    remote = "https://github.com/Noelware/violet.git",
    commit = "<pinned commit>",
)
```

### CMake and Meson
The CMake and Meson build files were removed in **26.12**. They may come back in a later release.

## Bazel flags
Violet's optional features are controlled with build settings in `@violet//buildsystem/bazel/flags`. Every flag also has a short alias at the repository root, so `--@violet//:asan` is the same as `--@violet//buildsystem/bazel/flags:asan`.

<!-- flag-table-start -->
| Flag | Description | Default |
| :--- | :---------- | ------: |
| `abseil=[True\|False]` | Uses [Abseil](https://github.com/abseil/abseil-cpp) instead of the standard library for some types, mostly synchronization primitives. | `False` |
| `asan=[True\|False]` | Enables **AddressSanitizer** on every C++ target. Meant for workspaces that don't define their own C++ toolchains. | `False` |
| `msan=[True\|False]` | Enables **MemorySanitizer** on every C++ target. The C++ standard library must also be built with MemorySanitizer: this never works with libstdc++, and needs a self-built libc++. | `False` |
| `tsan=[True\|False]` | Enables **ThreadSanitizer** on every C++ target. | `False` |
| `ubsan=[True\|False]` | Enables **UndefinedBehaviorSanitizer** on every C++ target. | `False` |
| `backwards_stl=<values>` | Which Violet types get conversions to and from their standard library counterparts. Comma-separated or repeated: `optional` (`std::optional`), `expected` (`std::expected`, C++23), `absl_status` (`absl::StatusOr`, needs `abseil=True`), `pair` (`std::pair`), `tuple` (`std::tuple`). | none |
| `io_compression=<values>` | Which compression backends to build into `violet/IO/Experimental/Compression.h`: `zstd`, `zlib` (DEFLATE, gzip, and zlib framing), `brotli`. Comma-separated or repeated. | none |
| `bitflags_free_function_impls=[True\|False]` | Disables the free `operator\|`, `operator&`, `operator^`, and `operator~` for `violet::Bitflags`. | `False` |
| `portable_arithemtic=[True\|False]` | Uses portable overflow-checked arithmetic instead of the compiler's `__builtin_{add,sub,mul}_overflow`. | `False` |
| `unsafe_polymorphic_relocation=[True\|False]` | Allows polymorphic types to be declared trivially relocatable with `VIOLET_DECLARE_TRIVIALLY_RELOCATABLE_UNSAFE`. This is correct on every ABI Violet targets but not guaranteed by the standard; leave it off unless you've audited each type you annotate. | `False` |
| `otel_sink=[True\|False]` | Enables the OpenTelemetry sink for the experimental logging framework. | `False` |
| `syslog_sink=[True\|False]` | Enables the syslog sink for the experimental logging framework (POSIX only). | `False` |
| `oslog_sink=[True\|False]` | Enables the `os_log` sink for the experimental logging framework (macOS only). | `False` |
| `pipe_reader_impl=<value>` | Which pipe reader captures a subprocess's stdout and stderr: `platform-dependent`, `kqueue`, `epoll`, `iouring`, `windows`, or `none` to provide your own. | `platform-dependent` |
| `runfiles_logs=[True\|False]` | Prints verbose logs in tests that use the Runfiles support in **Noelware.Violet.Testing**. | `True` |
| `dwarf_backend=<value>` | How DWARF debug info is parsed on Linux by the experimental debugging framework: `libdwarf` (elfutils `libdw`), `llvm`, `violet` (very experimental), or `none` to provide your own. | `libdwarf` |
| `mach-o_backend=<value>` | How Mach-O binaries are parsed on macOS by the experimental debugging framework: `llvm`, `violet` (very experimental), `disable` (no line numbers or function names), or `none` to provide your own. | `llvm` |
<!-- flag-table-end -->

## Contributing
Build and run the tests with:

```shell
$ bazel test //violet/...
```

* Every new file starts with the license header used throughout the repository.
* Documentation comments use Markdown in the style of Rust's documentation (a one-line summary, then `## Remarks` and `## Example` sections), not Doxygen. The only tags are `@param`, `@tparam`, `@throws`, and `@return`.
* Add an entry to the `unreleased` section of the [changelog](./CHANGELOG.md), marking breaking changes with **breaking**.

## License
**Violet** is licensed under the **MIT** License with love and care by [Noelware, LLC.](https://noelware.org)
