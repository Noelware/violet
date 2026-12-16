---
title: Violet | Changelog
description: "Changelog for all of Noelware.Violet base frameworks"
availableAt:
    - https://github.com/Noelware/violet/blob/master/CHANGELOG.md
    - https://docs.noelware.org/violet/changelog
---

### unreleased
- **Breaking**: Removed `noexcept` on functions that allocate memory or don't make sense to be `noexcept`. ([`@auguwu`])

#### Noelware.Violet
- **breaking**: Rework **Result\<T, E\>** ([`@auguwu`])
    - One template now covers object types, `void`, and lvalue references; the separate <code>Result\<void, E\></code> specialization is gone, so <code>Result\<void, E\></code> gains `Map`, `MapErr`, `AndThen`, `OrElse`, `Unwrap`, `Expect`, `operator==`, and the rest. Its callbacks take no arguments
    - <code>Result\<T&, E\></code> is supported directly and replaces <code>Result\<std::reference_wrapper\<T\>, E\></code>. `std::reference_wrapper` is no longer unwrapped and is treated like any other value type
    - Assigning to a <code>Result\<T&, E\></code> rebinds the reference instead of assigning through it, a `const` <code>Result\<T&, E\></code> still gives a mutable `T&`, and moving one never moves the referred-to object
    - <code>Result\<T&, E\></code> can't be bound to a temporary, and `UnwrapOr` on it only accepts an lvalue fallback
    - `Map` passes `T&` on <code>Result\<T&, E\></code>, and a function returning an lvalue reference produces <code>Result\<U&, E\></code>; a function returning `void` produces <code>Result\<void, E\></code>
    - Storage is shared with a new internal tagged union, so copy, move, and destruction are trivial whenever `T`'s and `E`'s are. <code>Result\<int, int\></code> is trivially copyable
    - <code>Result\<void, E\></code> is a single pointer to its error. Fixed it leaking the previous error on copy assignment and when assigned from `std::expected`, and fixed `IntoErr` returning the pointer instead of the error
    - `AndThen` now requires the function to return a `Result` with the same error type, and returns it directly. Before, it wrapped the return value like `Map` did, producing a nested `Result`
    - `InspectErr` now calls its function when the `Result` holds an error. Before, it was called on `Ok` with a non-existent error. `Inspect` and `InspectErr` are no longer `[[nodiscard]]`, and on an rvalue they return the `Result` by value
    - `MapOr` returns <code>std::remove_cvref_t\<U\></code>, so passing an lvalue fallback no longer makes it return a reference. `MapOrElse` and `MapOrDefault` deduce their result type from the function instead of requiring it as a template argument
    - `UnwrapOr` accepts any fallback convertible to `T`, including lvalues. `UnwrapOr` and `UnwrapOrDefault` are no longer unconditionally `noexcept`
    - Rename **Except** to **Expect**
    - Rename **Transpose** to **Flatten**; it converts <code>Result\<Result\<U, E\>, E\></code> into <code>Result\<U, E\></code>. `Transpose` is kept as a deprecated alias
    - The value constructor is `explicit` when the value only explicitly converts to `T`, like `std::expected`
    - `Unwrap`, `Expect`, `UnwrapErr`, and `ExpectErr` include the error (or value) in the panic message when it is formattable
    - `ToString` prints `Ok(<value>)` or `Err(<error>)` (`Ok(())` for <code>Result\<void, E\></code>), is only available when both sides are stringifiable, and is no longer `noexcept`. `std::format` uses the same output
    - `std::expected` interop is guarded by `VIOLET_FEATURE_BACKWARDS_STL_EXPECTED`, which is enabled by default on C++23. Converting to `std::expected` is now implicit, and assigning from one goes through the converting constructor
    - Removed `operator std::unexpected<E>`, `IntoErr`, the non-`const` overloads of `Ok()` and `Err()`, and the `const&&` overloads of the combinators
- Add **OrElse**, **UnwrapOrElse**, **ExpectErr**, **Flatten**, and **swap** to `Result`, modeled after Rust's `Result` ([`@auguwu`])
- Add converting constructors from <code>Result\<U, F\></code> to <code>Result\<T, E\></code>, implicit when both the value and error conversions are. <code>Result\<void, F\></code> only converts to <code>Result\<void, E\></code>, and <code>Result\<U&, F\></code> only to <code>Result\<T&, E\></code> when `T` is `U` or one of its bases ([`@auguwu`])
- Add **operator==** between `Result`s, and between a `Result` and an `Ok` or `Err` ([`@auguwu`])
- **breaking**: Rework **Err\<E\>** ([`@auguwu`])
    - A single forwarding constructor replaces the `const E&` / `E&&` / variadic constructors, with an `Err(E) -> Err<E>` deduction guide; arguments are decayed, so `Err("literal")` is rejected instead of deducing an array
    - Converting from `Err<F>` works from both lvalues and rvalues, and is implicit only when `F` converts implicitly to `E`
    - Fix converting from <code>std::unexpected\<E\></code> into <code>Err\<E\></code>, which was rejected when both error types were the same; `Err(std::unexpected(e))` now deduces <code>Err\<E\></code>
    - Conversions to `std::expected` and `std::unexpected` are templates on the target error type and implicit when the error conversion is, so `return violet::Err(...)` works in functions returning `std::expected`
    - Removed `operator==`, `operator!=`, `ToString`, `operator<<`, and the conversion to `Result` (`Result` already constructs from `Err`)
- **breaking**: Rework **Ok\<T\>** ([`@auguwu`])
    - Add **Value** accessors. This also fixes converting <code>Ok\<U\></code> into <code>Ok\<T\></code>, which didn't compile
    - A single forwarding constructor and a single `Ok(T) -> Ok<T>` deduction guide replace the previous overloads. Non-`const` arrays now deduce <code>Ok\<T*\></code> instead of <code>Ok\<const T*\></code>
    - Converting to `std::expected` copies from lvalues and moves from rvalues; before, it always copied and was unconditionally `noexcept`
    - Removed `ToString`, `operator<<`, and the conversion to `Result`
- **breaking**: **VIOLET_TRY** is now **VIOLET_TRY(decl, expr)**, declaring `decl` from the value or returning the error. It no longer uses GCC/Clang statement expressions, so it works on every compiler ([`@auguwu`])
    - Rewrite `auto x = VIOLET_TRY(expr);` as `VIOLET_TRY(auto x, expr);`. Assignments work the same way: `VIOLET_TRY(existing, expr);`
    - The expression may contain commas, and an lvalue `Result` is no longer copied
    - **VIOLET_TRY_VOID** accepts any `Result` and discards its value
    - Both accept `std::expected` (with `VIOLET_FEATURE_BACKWARDS_STL_EXPECTED`) and `absl::StatusOr` / `absl::Status` (with `VIOLET_FEATURE_BACKWARDS_ABSL_STATUS`)
- Add `absl::Status` / `absl::StatusOr` interop to `Result`, guarded by `VIOLET_FEATURE_BACKWARDS_ABSL_STATUS`, which is enabled by default when Violet is built with Abseil ([`@auguwu`])
    - Construct a `Result` from `absl::StatusOr`, or a <code>Result\<void, E\></code> from `absl::Status`; convert back with **IntoStatusOr** and **IntoStatus**, or implicitly when returning
    - Error types opt in by defining `ToAbslStatus` and `FromAbslStatus` hooks, checked by the **absl_status_convertible** concept; `absl::Status` itself works out of the box
    - Add **VIOLET_TRY_STATUS(decl, expr)** and **VIOLET_TRY_STATUS_VOID(expr)** for functions returning `absl::Status` or `absl::StatusOr`
- Add `backwards_stl` Bazel flag, which can be repeated or comma-separated (`--@violet//buildsystem/bazel/flags:backwards_stl=pair`) to choose which `std` interop features are enabled ([`@auguwu`])
- Fix assigning a value or a <code>Some\<T\></code> to an engaged `Optional` destroying the held value before reading the new one, which broke self-assignment (`opt = *opt`). It now assigns over the held value when `T` is assignable ([`@auguwu`])
- `Optional`'s assignment operators from a value or a <code>Some\<U\></code>, and `Some`'s conversions to `Optional` and `std::optional` are now only `noexcept` when the underlying copy, move, or assignment is ([`@auguwu`])
- `Some`'s copy and move constructors now require `T` to be copy- or move-constructible instead of `std::copyable` / `std::movable`, so types that aren't assignable can be wrapped ([`@auguwu`])
- `Nothing` and `is_optional_v` are now `inline` instead of `static`, so every translation unit shares one definition. `optional_type` no longer has `VIOLET_API` ([`@auguwu`])

#### Noelware.Violet.Filesystem
- **PathRef** can now be constructed from a `const String&`, so a `String` converts to `PathRef` without going through `Str{...}`. The `String` must outlive the `PathRef`, which `VIOLET_LIFETIMEBOUND` checks on compilers that support it ([`@auguwu`])

#### Noelware.Violet.Experimental
- Fix <code>ptr::Unique\<const T\></code> failing to compile when it's destroyed or reset ([`@auguwu`])
- Fix <code>ptr::Unique\<const Base\>::New\<Derived\>()</code> not compiling when `Derived` isn't `const` ([`@auguwu`])
- Add **operator==** to `HashSet`, which is **true** when both sets contain the same elements, even if they use different hashers ([`@auguwu`])
- `UInt128`/`Int128` multiplication uses the `_umul128` (x64) and `__umulh` (ARM64) intrinsics on MSVC outside of constant evaluation ([`@auguwu`])

#### Noelware.Violet.Experimental.Filesystem
- Add a new experimental filesystem API under `violet::fs::experimental` (`violet/Experimental/Filesystem.h`), for Linux and macOS ([`@auguwu`])
    - **FileSystem** and **FileSystemProvider** abstract a filesystem by URI scheme. **FileSystems** keeps the registry of providers; **FileSystems::Default** is the local (`file`) filesystem
    - **Dir** is an open directory handle. Its operations are resolved relative to it, and **Dir::Walk** walks a directory tree recursively with **WalkOptions** (`MaxDepth`, `FollowSymlinks`), `SkipCurrentDir()`, and `StopTraversing()`
    - **File** is an input and output stream with positional I/O (`ReadAt`, `WriteAt`, `ReadExactAt`, `WriteAllAt`), `SetLength`, `Sync`, `SyncData`, `SetPermissions`, `SetTimes`, and `TryClone`
    - **OpenOptions**, **Metadata**, **FileType**, **Permissions**, and **FileAttributes** describe how files are opened and what they are
    - **FileStore** describes the mounted filesystem (device) that a path lives on
    - **TempBuilder**, **TempFile**, and **TempDir** create temporary files and directories that are removed when dropped. **CreateAnonTempFile** creates a file with no name (`O_TMPFILE` on Linux)
    - Free functions such as **CreateDirectories**, **RemoveAllDirs**, **Copy**, **Rename**, **Symlink**, and **ReadLink** forward to the default filesystem
    - `RemoveAllDirs` never follows symbolic links out of the tree it removes
    - Extended attributes are available on Linux and macOS through **ext::GetXAttr**, **ext::SetXAttr**, **ext::RemoveXAttr**, and **ext::XAttrs** in `violet/Experimental/Filesystem/Extensions/XAttr.h`

#### Noelware.Violet.Experimental.IO
- **breaking**: Rework the **InputStream** and **OutputStream** interfaces ([`@auguwu`])
    - Methods are no longer `noexcept`
    - `InputStream::Skip` takes a `UInt64` and returns <code>Result\<UInt64\></code> with how many bytes were actually skipped, instead of <code>Result\<void\></code>
    - `InputStream::Available` is no longer pure virtual, returns <code>Result\<UInt64\></code>, and defaults to `0`
    - Add **OutputStream::WriteVectored**, which writes a span of **Slice**s; the default writes the first non-empty one
- **breaking**: Remove the old stream headers under `Input/` and `Output/` ([`@auguwu`])
    - `StringInputStream` ~> **ByteArrayInputStream** (borrows) or **BufInputStream** (owns)
    - `StdinInputStream` ~> **Stdin**, and `StdoutOutputStream` / `StderrOutputStream` ~> **Stdout** / **Stderr**, all in `violet/IO/Experimental/Stdio.h`
    - `ByteArrayOutputStream` ~> **BytesOutputStream** or **VecOutputStream**
    - `StringOutputStream` moved to `violet/IO/Experimental/Output/ContainerOutputStream.h`
    - `FileInputStream` and `FileOutputStream` were removed
    - The `:buffered_input_stream` and `:buffered_output_stream` Bazel targets are deprecated aliases of `:input_stream` and `:output_stream`; they'll be removed in a future release
- Add **ZeroCopyInputStream** and **ZeroCopyOutputStream**, which lend buffers through `Next()` / `Backup()` instead of copying ([`@auguwu`])
    - `ZeroCopyInputStream::NextOwned` returns a chunk as a **Buf**; streams that already own their bytes, like **BufInputStream**, return a slice without copying
    - **BufferedInputStream**, **BufferedOutputStream**, **ByteArrayInputStream**, **BufInputStream**, **BytesOutputStream**, and **ContainerOutputStream** implement both the plain and zero-copy interfaces
- Add **Seekable** and **SeekFrom**, with **Position** and **Length** helpers ([`@auguwu`])
    - **ByteArrayInputStream**, **BufInputStream**, and **BufferedInputStream** (when its source is seekable) implement it
- Add **StreamHandle\<Base\>**, which borrows a stream passed as an lvalue and owns one passed as an rvalue or a `ptr::Unique`. Stream wrappers take their inner stream through it ([`@auguwu`])
- Add **BufferedOutputStream**'s `FlushMode::Line`, which also writes out every complete line, for terminals ([`@auguwu`])
- Add **BufInputStream**, an input stream that owns its bytes as a reference-counted **Buf**; copies share the bytes but keep their own position ([`@auguwu`])
- Add **BytesOutputStream**, which collects output into a growable `Bytes` that can be frozen into a **Buf** ([`@auguwu`])
- Add **ContainerOutputStream\<Container\>**, which appends to any byte-sized container, with **StringOutputStream** and **VecOutputStream** aliases ([`@auguwu`])
- Add **Stdin**, **Stdout**, and **Stderr**; `Lock()` returns a **StdinLock** or **StdoutLock** that holds the stream's lock and implements the zero-copy interface ([`@auguwu`])
- Add **Slice**, a non-owning byte view that can be built from a `Span`, `Str`, `String`, string literal, **Buf**, or `Bytes` ([`@auguwu`])
- Add free functions in `violet/IO/Experimental/IO.h` ([`@auguwu`])
    - **Read**, **ReadExact**, **ReadUntil**, **ReadToEnd**, **ReadToString**, and **ReadLine**, plus a **Lines** iterator
    - **WriteAll** for plain and zero-copy output streams
    - **Copy**, which picks a zero-copy path at compile time when either side supports it
    - All of them retry calls that fail with `ErrorKind::Interrupted`
- Add streaming compression ([`@auguwu`])
    - **compress::Codec**, a step-based interface for encoders and decoders, in `violet/IO/Experimental/Compression/Codec.h`
    - **CompressingOutputStream** and **DecompressingInputStream** wrap a stream with a `Codec`. Both have a `Buffered` factory for streams that aren't zero-copy
    - **DecompressOptions::MaxOutput** caps how much a stream may decompress (failing with `ErrorKind::FileTooLarge`), to guard against decompression bombs
    - **DecompressOptions::Concatenated** decodes multi-member gzip and multi-frame zstd input as one stream (on by default)
    - Zstandard (**NewZstdEncoder** / **NewZstdDecoder**), DEFLATE in gzip, zlib, or raw framing (**NewDeflateEncoder** / **NewDeflateDecoder**, **NewGzipEncoder** / **NewGzipDecoder**), and Brotli (**NewBrotliEncoder** / **NewBrotliDecoder**) backends

New Bazel build flags are now provided:
- `@violet//buildsystem/bazel/flags:io_compression`: Which compression backends to build in (`zstd`, `zlib`, `brotli`), comma-separated or repeated. Empty by default. Check for one in C++ with `#if VIOLET_FEATURE(IO_COMPRESSION_ZSTD)` (or `_ZLIB` / `_BROTLI`).

#### Noelware.Violet.Experimental.Logging
- Include `AsyncSink.h` and `Sink.h` so that `Own`'s constructors work with `std::default_delete` ([`@auguwu`])

**Git History**: <https://github.com/Noelware/violet/compare/26.11...master>

### 26.11
#### Noelware.Violet
- Add **VIOLET_ASSUME** macro, expanding to `[[assume(expr)]]` when available ([`@auguwu`])
- Add **violet::trivially_relocatable** / **is_trivially_relocatable_v**, plus **VIOLET_DECLARE_TRIVIALLY_RELOCATABLE** and **VIOLET_DECLARE_TRIVIALLY_RELOCATABLE_UNSAFE** to opt types into relocation-by-memcpy ([`@auguwu`])
- Add **complete_object**, **alignable**, and **constructible** concepts ([`@auguwu`])
- Add **VIOLET_STD_LIBCXX**, **VIOLET_STD_GNU**, **VIOLET_STD_MSVC**, and **VIOLET_STDLIB** macros for detecting the active standard library implementation ([`@auguwu`])
- Add **VIOLET_CORO_AWAIT_ELIDABLE** macro ([`@auguwu`])
- Add **VIOLET_RETURN_ADDRESS** macro ([`@auguwu`])
- `VIOLET_MIN_CPP_VERSION` can now be overridden by the embedder; defining it below C++20 is a hard error ([`@auguwu`])
- Fix missing leading space in the default panic hook's userland location message ([`@auguwu`])
- Add `unsafe_polymorphic_relocation` Bazel build flag, gating `VIOLET_DECLARE_TRIVIALLY_RELOCATABLE_UNSAFE` ([`@auguwu`])
- Allow copy/move assignment for <code>Optional = Some\<T\></code> ([`@auguwu`])
- Allow implicit conversion from <code>Some\<T\></code> to <code>Optional\<T\></code> and `std::optional<T>` (previously explicit-only), with separate rvalue-qualified overloads that move instead of copy ([`@auguwu`])
- Add **operator==** / **operator!=** between <code>Optional\<T\></code> and <code>Some\<T\></code> ([`@auguwu`])
- **breaking**: Rework **Optional\<T\>** ([`@auguwu`])
    - <code>Optional\<T&\></code> is supported directly and replaces <code>Optional\<std::reference_wrapper\<T\>\></code>. `std::reference_wrapper` is no longer unwrapped and is treated like any other value type
    - <code>Optional\<T&\></code> stores a pointer, so it is the same size as `T*` and trivially copyable
    - Assigning to an <code>Optional\<T&\></code> rebinds the reference instead of assigning through it, and a `const` <code>Optional\<T&\></code> still gives a mutable `T&`
    - <code>Optional\<T&\></code> can't be bound to a temporary: constructing, assigning, `std::in_place`-constructing, or calling `Replace` with an rvalue is deleted, including for <code>Optional\<const T&\></code>
    - On <code>Optional\<T&\></code>, `Value`, `Unwrap`, `Expect`, `UnwrapUnchecked`, `operator*`, and `operator->` return the referred-to object. `UnwrapOr` returns a copy when `T` is copyable; otherwise it only accepts an lvalue fallback and returns a reference. `UnwrapOrDefault` always returns a copy
    - `Map` on <code>Optional\<T&\></code> passes `T&` to the function, and a function returning an lvalue reference produces <code>Optional\<U&\></code>. On an rvalue <code>Optional\<T\></code>, `Map` always stores its result by value
    - `Take` on <code>Optional\<T&\></code> returns an <code>Optional\<T&\></code> referring to the same object
    - Copy and move operations are trivial when `T`'s are, so <code>Optional\<T\></code> is trivially copyable whenever `T` is
    - A moved-from <code>Optional\<T\></code> now still holds its (moved-from) value, like `std::optional`. Previously it was left empty; use `Take()` for that
    - Constructing from a value now forwards it instead of always copying, so move-only types like `std::unique_ptr` can be stored directly
    - **violet::Nothing** is now its own type (`violet::nothing_t`) instead of an alias for `std::nullopt`
    - `std::optional` interop (constructors, assignment, comparisons, and conversion to `std::optional`) is guarded by `VIOLET_FEATURE_BACKWARDS_STL_OPTIONAL`, which is enabled by default. Converting to `std::optional` from an rvalue moves the value
    - Rename **Except** to **Expect**
    - `Unwrap`, `Expect`, `UnwrapOr`, and `UnwrapOrDefault` have `const&` and `&&` overloads only, and `UnwrapOr`/`UnwrapOrDefault` are only `noexcept` when copying or moving `T` is
    - `MapOr` returns <code>std::remove_cvref_t\<U\></code>, so passing an lvalue fallback no longer makes it return a reference
    - `operator!=` is no longer declared; C++20 rewrites `a != b` from `operator==`, so existing code keeps working
    - `operator==` with a value accepts any type the held value is comparable with, like `std::optional`. Comparing <code>Optional\<String\></code> with a string literal is no longer ambiguous, and <code>Optional\<T&\></code> can be compared with `const` objects and temporaries
    - The `std::optional` assignment, comparison, and conversion overloads are now templates, so they never name <code>std::optional\<T&\></code>. Before, comparing an <code>Optional\<T&\></code> with a value failed to compile against libstdc++
- Add **UnwrapOrElse**, **TakeIf**, **GetOrInsert**, **GetOrInsertDefault**, **Or**, **OrElse**, **Xor**, and **Filter** to `Optional`, modeled after Rust's `Option` ([`@auguwu`])
    - All but `GetOrInsertDefault` also work on <code>Optional\<T&\></code>, without copying the referred-to object. `GetOrInsert` on <code>Optional\<T&\></code> only accepts lvalues
    - `UnwrapOrElse` on <code>Optional\<T&\></code> returns a reference when the callback returns one, and a copy otherwise
- Add **VIOLET_UNWRAP(decl, expr)** macro, which declares `decl` from an `Optional`'s value or returns `Nothing` from the enclosing function if it is empty. Unlike `VIOLET_TRY`, it doesn't use statement expressions, so it works on every compiler ([`@auguwu`])
- **Some\<T\>** can be default-constructed when `T` is, and its copy and move constructors are constrained on `std::copyable<T>` and `std::movable<T>` ([`@auguwu`])
- Fix **RefCnt**'s `Traits::BumpRef`/`DecRef`/`Valid` `noexcept` checks to use `std::is_nothrow_invocable_v` instead of a bare `noexcept(...)` expression ([`@auguwu`])
- Add move-construction into iterator adapters ([`@auguwu`])
- Added **VIOLET_TRAIT_FOR_ALL_TYPES** macro ([`@auguwu`])
- Added **VIOLET_TRAIT_FOR_ANY_TYPES** macro ([`@auguwu`])
- Added **VIOLET_FEATURE_CPP_REFLECTION** macro ([`@auguwu`])
- Add **violet::formattable** concept, which uses C++23's `std::formattable` when available and a C++20 fallback otherwise ([`@auguwu`])
- Type-trait-like classes are no longer `final`: `is_optional`, `is_result`, `pack_element`, `pack_index`, `is_shared_ptr`, `FunctionParams`, and `trivially_relocatable<T[N]>` ([`@auguwu`])
- Fix **pack_element** failing to compile on GCC when named with an empty pack; an out-of-range index now fails with a readable `static_assert` ([`@auguwu`])
- Fix the `__cpp_pack_indexing` feature check for **pack_element_t**, which compared `defined(...)` against the version number and was always false ([`@auguwu`])
- Add string type traits to `violet::strings` ([`@auguwu`])
    - **character** / **character_t**: the character type of a string (`value_type`, or `character` for Violet's string types)
    - **unsigned_char** / **unsigned_char_t**: the unsigned counterpart of `character_t`
    - **view** / **view_type**: the non-owning view of a string (`std::basic_string` ~> `std::basic_string_view`, or a type's `view_type`)
    - **owned** / **owned_type**: the owning counterpart of a string (`std::basic_string_view` ~> `std::basic_string`, or a type's `owned_type`)
    - **is_view_type** / **is_view_type_v** and **is_owned_type** / **is_owned_type_v**
- **strings::TrimStart**, **strings::TrimEnd**, and **strings::Trim** are now generic over the string type ([`@auguwu`])
    - Views (`Str`, any `std::basic_string_view`) are trimmed without allocating; owned strings (any `std::basic_string`) are trimmed in place and returned by value
    - The predicate is called with `unsigned_char_t<StringType>` instead of `unsigned char`
    - Types providing their own `TrimStart`/`trim_start`, `TrimEnd`/`trim_end`, or `Trim`/`trim` methods are dispatched to them
    - C-style strings and string literals (`const CharT*`) are trimmed as a `std::basic_string_view<CharT>`
- Split `violet/Violet.h` into smaller headers, which `Violet.h` still re-exports ([`@auguwu`])
    - Type aliases (`Int64`, `String`, `Str`, `Vec`, ...) are in `violet/Language/TypeAliases.h` (`//violet:type_aliases`)
    - **Unsafe** is in `violet/Language/Unsafe.h` (`//violet:unsafe`)
    - **Infallible** is in `violet/Language/Infallible.h` (`//violet:infallible`)
    - **Drop** is in `violet/Language/Drop.h` (`//violet:drop`)
    - **ToString** and **Stringify** are in `violet/Stringify.h` (`//violet:stringify`)
    - `Violet.h` no longer includes `<format>` or `<cstddef>`. Code that relied on them coming in transitively has to include them directly
- **breaking**: Rework **violet::ToString** and the **Stringify** concept ([`@auguwu`])
    - `Stringify<T>` is now satisfied by anything `violet::ToString` accepts (strings, `bool`, `nullptr`, characters, numbers, types with a `ToString()` member), instead of only types with a `ToString()` member. It takes an optional `Char` parameter (`Stringify<T, wchar_t>`) and ignores cv/ref-qualifiers on `T`
    - The `bool` overload only accepts an actual `bool`; pointers, `char`, and unscoped enums no longer silently become `"true"`/`"false"`
    - Add overloads for C-style strings and single characters of any character type (`char`, `wchar_t`, `char8_t`, `char16_t`, `char32_t`). A null C-string becomes an empty string
    - Numbers are now formatted with `std::to_string` instead of `std::format("{}", ...)`, so floating-point output changes (`1.5` is now `1.500000`)
    - `ToString` on a type with a `ToString()` member always returns `std::string` instead of `decltype(auto)`, which could dangle on temporaries
    - Add an overload for types with an `AbslStringify` extension when built with Abseil (`VIOLET_FEATURE_ABSEIL`). A `ToString()` member takes priority
    - Remove the `Str`, <code>Pair\<T, U\></code>, and `std::nullopt_t` overloads
- Add **VIOLET_THROW(ex, ...)** macro, which throws `ex{...}` when exceptions are enabled and is unreachable otherwise ([`@auguwu`])
- Add **size()** and **data()** to `SmolString` ([`@auguwu`])

#### Noelware.Violet.Filesystem
- **BasePath** can now be backed by any standard library string type or Violet's experimental string types, and exposes `size_type` and `character` member aliases ([`@auguwu`])
- **BasePath** methods now return the path's own types instead of always allocating ([`@auguwu`])
    - `Filename()`, `Stem()`, `Extension()`, and `ToString()` return `StringType` (a `Str` view for `PathRef`) instead of `String`
    - `Parent()`, `Join()`, `WithFilename()`, and `WithExtension()` return `Derived` instead of `Path`, and take `StringType` instead of `Str`
- Add **BasePath::Size()** ([`@auguwu`])
- Add **BasePath::StartsWith(...)**, which forwards to the underlying string's `starts_with`. The `StartsWith(const Derived&)` overload compares by path component, so `/usr/libexec` does not start with `/usr/lib` ([`@auguwu`])
- Add **operator/** to `Path` and `PathRef` as a shorthand for `Join()` ([`@auguwu`])
- Add **operator<=>** between paths and any type their string is three-way comparable with, and between `Path` and `PathRef` ([`@auguwu`])
- **Path**/**PathRef** `operator==` / `operator!=` now accept any type their string is equality comparable with, rather than a fixed set of `CStr`, `String`, and `Str` overloads ([`@auguwu`])
- **PathRef**'s conversions to `Str` and `const char*`, and **BasePath**'s conversion to its string type, are now implicit (previously explicit) ([`@auguwu`])
- **WithCStr** now passes `const character*` and propagates the callable's `noexcept` ([`@auguwu`])
- Remove the `std::ostream` `operator<<` for paths; use `std::format` instead ([`@auguwu`])
- Remove **PathRef::FromFileDescriptor**; use `Path::FromFileDescriptor` instead ([`@auguwu`])
- **BasePath**, **Path::FromFileDescriptor**, and **PathRef::Canonicalize** are no longer `VIOLET_API`-exported ([`@auguwu`])
- **PathSeparator** is now `inline constexpr` ([`@auguwu`])
- Fix **Canonicalize** only stripping the separator before `..` instead of the previous component; `..` can no longer escape the root (`/..` is `/`), leading `..` in relative paths are kept, and a relative path that collapses entirely becomes `.` ([`@auguwu`])
- Fix **Parent()** dropping the leading `/` from absolute paths (`/home/noeltowa/file.txt` returned `home/noeltowa`) ([`@auguwu`])

#### Noelware.Violet.Experimental
- Added **Synchroized\<T\>::With(<lambda>)** method ([`@auguwu`])
- Add **NonNull\<T\>**, a non-nullable non-owning pointer wrapper modeled after Rust's `std::ptr::NonNull<T>` ([`@auguwu`])
- **OneOf** is no-longer `final`, which can be inherited ([`@auguwu`])
- **OneOf** can be fully used in `constexpr` contexts ([`@auguwu`])
- Add **GetUnchecked** to `OneOf` to get a value without checking for anything ([`@auguwu`])
- Remove **constexpr** in `TypeId::HashCode()` ([`@auguwu`])
- Added new collection types: **HashMap** and **HashSet** ([`@auguwu`])
    - These types are not reimplementations, they're bridged from Abseil's SwissTables if the Abseil feature is enabled, otherwise the C++ STL implementations are used instead.
- Added new types: Pair and Tuple ([`@auguwu`])
    - They mimic the STL types but adds combinators and makes code less "funky" in my opinion
- Added **LockUntil** and **AwaitUntil** for `Mutex` ([`@auguwu`])
- **is_owned** is no longer `final` ([`@auguwu`])
- Added **Buf** and **Bytes** containers ([`@auguwu`])
- Added **UInt128**/**Int128** types ([`@auguwu`])
- **breaking**: Move `violet::numeric` to `violet::experimental::numeric` ([`@auguwu`])
- **breaking**: **numeric::Parse** returns <code>Result\<N, numeric::Error\></code> instead of <code>anyhow::Result\<N\></code> ([`@auguwu`])
    - **numeric::Error** is a `OneOf` of `std::error_code`, `error::TrailingGarbage`, and `error::InputTooLong`, and has a `ToString()` method
    - Out-of-range integers report `std::errc::result_out_of_range`
- Add **VIOLET_FEATURE_PORTABLE_ARITHEMTIC** to force the portable `Checked{Add,Sub,Mul}` fallbacks. `VIOLET_USE_PORTABLE_ARITHEMTIC` still works but is deprecated and emits a warning ([`@auguwu`])
- **WouldAddingOverflow**, **WouldSubtractingOverflow**, **CheckedAdd**, **CheckedSub**, and **CheckedMul** are now `noexcept` and constrained on `std::signed_integral` ([`@auguwu`])
- Add **ToString()** to `OneOf`, which stringifies the active alternative with `violet::ToString` ([`@auguwu`])
- `OneOf::Visit` on an rvalue `OneOf` now passes the alternative as an rvalue, so move-only alternatives can be consumed ([`@auguwu`])
- Fix `OneOf::Visit` on a `const` `OneOf` computing its return type from a non-`const` reference ([`@auguwu`])
- Add a deduction guide for **Overloaded** ([`@auguwu`])
- **breaking**: APIs that returned <code>Optional\<std::reference_wrapper\<T\>\></code> now return <code>Optional\<T&\></code> ([`@auguwu`])
    - **OneOf::Get**
    - **Slice::Front** and **Slice::Back**
    - **HashMap::Get**, `HashMap::operator[] const`, and **Entry::AsOccupied** / **Entry::AsVacant**
    - **HashSet::Get**
- Fix the `const` overloads of **Entry::AsOccupied** and **Entry::AsVacant** returning a `const` `std::reference_wrapper` to a mutable entry instead of a reference to a `const` entry ([`@auguwu`])
- Fix **numeric::Parse** for floating-point types tripping `Slice`'s bounds assertion when writing the NUL terminator, which also broke **Duration::FromStr** ([`@auguwu`])

#### Noelware.Violet.Experimental.IO
- Added an experimental implementation of `violet::io::Error` called `violet::io::experimental::Error` ([`@auguwu`])
    - In the next generation implementation:
        - Any payload that are not strings are no longer available. To us, it didn't really make sense.
        - The error type will use Violet's `OneOf` structure instead of `std::variant`.
    - Once the interface and implementation is stablised, this will replace `violet::io::Error`. This will be a breaking change. Violet doesn't guarantee ABI compatibility as of September 3rd, 2026.

- Added an experimental implementation of `violet::io::FileDescriptor` called `violet::io::experimental::Descriptor` ([`@auguwu`])
    - In the next generation implementation:
        - file descriptors can be borrowed via the `Borrow()` method with the `Descriptor::Borrow` class.
        - When writing generic I/O code, you can use the `AsFd` concept in your I/O-related code that can call `Borrow()` on any type (even your own!):
        ```cpp
        template<violet::io::experimental::AsFd Fd>
        auto read(Fd desc, Span<UInt8> buf) -> Result<UInt> {
            auto fd = desc.Borrow();
            /* do things to `fd`... */

            return totalBytes;
        }
        ```
    - Once the interface and implementation is stablised, this will replace `violet::io::FileDescriptor`. This will be a breaking change. Violet doesn't guarantee ABI compatibility as of September 3rd, 2026.

- `violet::io::experimental::Error` can be constructed from a `violet::io::Error`, and `PlatformError` from a `violet::io::PlatformError` ([`@auguwu`])
- **Descriptor::Borrowed** is now explicitly convertible to `bool` (whether it holds a valid descriptor) and implicitly convertible to `RawFd` ([`@auguwu`])

#### Noelware.Violet.Experimental.Logging
This is a whole new framework that is a port of Noel's [`logrin`] library that is now a Violet framework since we heavily use it.

New Bazel build flags are now provided:
- `@violet//buildsystem/bazel/flags:otel_sink`: This will enable the **OpenTelemetry** sink, which requires pulling the [`@opentelemetry`] Bazel module. By default, this is set to **False** as it's a secondary dependency to add. You can check if it's enabled in C++ by: `#if VIOLET_FEATURE(EXPERIMENTAL_LOGGING_OPENTELEMETRY)`.

[`@opentelemetry`]: https://registry.bazel.build/modules/opentelemetry-cpp
[`logrin`]: https://github.com/auguwu/logrin

#### Noelware.Violet.Experimental.Synchronization
- Added **SpinLock**: an adaptive, word-sized lock ([`@auguwu`])

#### Noelware.Violet.Experimental.Threading
- Add **Thread**, **Thread::Builder**, and **ThreadId** (`//violet/experimental/threading:thread`), backed by pthreads on Linux and macOS ([`@auguwu`])
    - `Thread::Builder` can set a thread's name and stack size, and `Spawn` returns <code>io::experimental::Result\<Thread\></code>
    - `Thread::Current()` and `Thread::Main()` return the calling thread and the main thread
- Add **SleepFor**, which takes a `chrono::Duration` or, when built with Abseil, an `absl::Duration` (`//violet/experimental/threading:sleep`) ([`@auguwu`])
- Add **AvailableParallelism**, which returns how many threads the process can run in parallel (`//violet/experimental/threading:parallelism`) ([`@auguwu`])
    - On Linux, this respects the CPU affinity mask and cgroup v1/v2 CPU quotas
- **CancellationTokenSource** now uses `violet::experimental::Mutex` and `violet::experimental::Condvar` (backed by Abseil when `VIOLET_FEATURE_ABSEIL` is enabled), and `//violet/experimental/threading:cancellation_token` now depends on `//violet/experimental:mutex` ([`@auguwu`])
- Fix **CancellationTokenSource** having a different memory layout depending on whether `violet/Experimental/Mutex.h` was included before `violet/Experimental/Threading/CancellationToken.h`, which could hang or crash in **Cancel()** with `mutex lock failed: Invalid argument` ([`@auguwu`])
- Fix **CancellationToken::OnCancelled** invoking a moved-from callable when the token was already cancelled ([`@auguwu`])
- Added **Yield** ([`@auguwu`])

#### Noelware.Violet.Experimental.Time
- **breaking**: **Duration::FromStr** returns <code>Result\<Duration, ParseDurationError\></code> instead of <code>anyhow::Result\<Duration\></code> ([`@auguwu`])
    - **ParseDurationError** is a `OneOf` of `numeric::Error`, `std::error_code`, and the `duration::InputEmpty`, `duration::DoNotPrefix`, `duration::MissingUnit`, and `duration::NotFinite` errors, and has a `ToString()` method
- **breaking**: **TimePoint::FromISO8601** returns <code>Result\<TimePoint, numeric::Error\></code> instead of <code>anyhow::Result\<TimePoint\></code> ([`@auguwu`])
- Fix **TimePoint::FromISO8601** rejecting valid timestamps: January, December, the 1st of the month, hours `0`, `1`, and `23`, and minutes or seconds of `0` or `1`. It also no longer reads past the end of input that has no timezone designator ([`@auguwu`])
- Fix `TimePoint::IntoISO8601` to write into a bounds-checked buffer and assert on truncation instead of a fixed `char[32]` with an unchecked `snprintf` ([`@auguwu`])
- Added Abseil and `std::time_t` conversions and constructors for `Duration` ([`@auguwu`])
- Added Abseil conversions for `TimePoint` ([`@auguwu`])
- Fix default-constructed **Duration** holding an uninitialized (garbage) value instead of zero, which also corrupted every **Duration::FromStr** result ([`@auguwu`])

[`std::ptr::NonNull`]: https://doc.rust-lang.org/std/ptr/struct.NonNull.html

**Git History**: <https://github.com/Noelware/violet/compare/26.07.03...26.11>

### 26.07.03
#### Noelware.Violet.Experimental
- [own] Add type traits for `Weak<T>` ([`@auguwu`])
- [own] Add **DynamicCast**, **StaticCast**, and **ConstCast** for `Own<T>` to act like C++'s [`std::dynamic_pointer_cast`][cpp-pointer-cast], [`std::static_pointer_cast`][cpp-pointer-cast], and [`std::const_pointer_cast`][cpp-pointer-cast]. ([`@auguwu`])
- [own] Add **==**, **!=**, and **<=>** operators for `Own<T>` ([`@auguwu`])
- [own] Add **NoOpDeleter** deleter ([`@auguwu`])

#### Noelware.Violet.Experimental.Time
- [duration] Added **ToString** and specialize `std::formatter` ([`@auguwu`])
- Document which version what object was added ([`@auguwu`])

[cpp-pointer-cast]: https://en.cppreference.com/cpp/memory/shared_ptr/pointer_cast

**Git History**: <https://github.com/Noelware/violet/compare/26.07.02...26.07.03>

### 26.07.02
#### Noelware.Violet
- Add include guard in `Traits.h` ([`@auguwu`])

**Git History**: <https://github.com/Noelware/violet/compare/26.07.01...26.07.02>

### 26.07.01
#### Noelware.Violet
- Fix compilation error in `Runtime/Info.h` header ([`@auguwu`])

**Git History**: <https://github.com/Noelware/violet/compare/26.07...26.07.01>

### 26.07
- **breaking**: Merge `Noelware.Violet.Subprocess` into the main repository. Everything is now available under `//violet/subprocess`
  rather than a separate framework package. ([`@auguwu`])
- **breaking**: `VIOLET_DEPRECATED` / `VIOLET_DEPRECATED_BECAUSE` now take the version as a string literal (e.g. `"26.07"`) instead of a bare token; the previous form silently produced malformed deprecation messages ([`@auguwu`])
- Some classes, methods, typedefs, functions, etc. is marked with what versions they were introduced. Also, stablization points for experimental frameworks. ([`@auguwu`])
- Remove **violet::experimental::SmolString**, now use **violet::SmolString** ([`@auguwu`])

#### Noelware.Violet
- **breaking**: Removed `ThreadSafety` template paramter in `CancellableDefer` and added `LocalCancellableDefer` instead ([`@auguwu`])
- **breaking**: Removed more deprecated macros ([`@auguwu`])
- Added **RefCnt** and **RefCntTraits**, a way to externally provide reference counting ([`@auguwu`])
- Added **violet::Drop\<T\>**, a no-op sink to deliberately consume and destroy a value ([`@auguwu`])
- Added **VIOLET_DISALLOW_COPY_SINCE** macro, for deleting copy operations with a `NOELDOC_SINCE` annotation ([`@auguwu`])
  capacity matches the requested `N` ([`@auguwu`])
- [events] Disallow copy and move on **events::Emitter\<Event\>** ([`@auguwu`])
- [events] Allow persisted guards to cleanup itself rather than doing it manually ([`@auguwu`])
- [support/demangle] Added initial support for MSVC C++'s ABI but is unavailable. This will properly be available once Windows support
  is available ([`@auguwu`])
- [support/demangle] Added getting the demangled C++ exception type if we are in a `catch (...)` block ([`@auguwu`])
- [container/optional] Allow **T** in `Optional` to have non-copyable and non-movable types ([`@auguwu`])
- [container/optional] Remove **Value()** accessor and **operator==** from `Some<T>` ([`@auguwu`])
- [container/optional] Disallow copy and move operations if `T` is not copy or movable ([`@auguwu`])
- [container/result] Remove **Value()** accessor and **operator==** from `Ok<T>` ([`@auguwu`])

#### Noelware.Violet.IO
- Add source location tracking for OS-level errors ([`@auguwu`])
- Disallow copies on **FileDescriptor** ([`@auguwu`])
- Add **FileDescriptor::Release()**, which will release the descriptor to the caller ([`@auguwu`])
- **FileDescriptor** is now non-copyable ([`@auguwu`])
- **FileDescriptor** is now from 16 bytes to 4 bytes on Unix platforms, the `SharedPtr<Impl>` indirection is gone and the descriptor is stored inline ([`@auguwu`])
- Add `operator<<(std::ostream&, FileDescriptor)`. `ToString()` format changed from `FileDescriptor(<id>)` to `fd(<id>)` ([`@auguwu`])
- On Windows, `FileDescriptor::value_type` is now `HANDLE` rather than `void*` ([`@auguwu`])

#### Noelware.Violet.Filesystem
- **breaking**: Deprecate the free `filesystem::Metadata(PathRef, bool followSymlinks)` function in favour of `Metadata::For(path, SymlinkResolution)` ([`@auguwu`])
- Add **Metadata::For** overloads for an open `FileDescriptor`, a `(dirfd, path)` pair (resolved via `fstatat`), and `PathRef` ([`@auguwu`])
- Add **SymlinkResolution** enum (`Follow` / `NoFollow`) to make symlink behaviour explicit at call sites ([`@auguwu`])
- Extend **Metadata** on Unix with `Inode`, `Device`, `DeviceMajor`, `DeviceMinor`, `Rdev`, `RdevMajor`, `RdevMinor`, `UserID`, `GroupID`, and `HardLinks` ([`@auguwu`])
- Add **Mode::GroupCanRead / GroupCanWrite / GroupCanExecute**, which had been missing from the POSIX mode accessors ([`@auguwu`])
- Add **BasePath::WithCStr**, which invokes a callable with a NUL-terminated view of the path, borrowing the existing storage when possible and falling back to a stack buffer or temporary `String` otherwise ([`@auguwu`])
- `Dirs` and `WalkDirs` now derive from `Iterator<...>`, are non-copyable but move-constructible, and expose **StopTraversing()** to end iteration early ([`@auguwu`])
- `WalkDirs` no longer silently swallows directories it cannot descend into, the failing `openat` surfaces as an `io::Error` item on the next `Next()` call ([`@auguwu`])
- `ReadDir`, `SetWorkingDir`, and `File::Open` route their paths through `WithCStr`, removing the implicit `static_cast<CStr>(path)` copies ([`@auguwu`])
- `filesystem::Copy` on Linux now falls back to a userspace read/write loop when `copy_file_range` is unusable (cross-filesystem copies on kernels < 5.3 returning `EXDEV`, sandboxes that block the syscall with `ENOSYS`, and `EINVAL` / `EOPNOTSUPP` / `EPERM` / `EBADF` from certain filesystems and pseudo-files), instead of failing outright ([`@auguwu`])
- `filesystem::Copy` on Linux now mirrors the source file's permission bits onto the destination rather than hardcoding `0644` ([`@auguwu`])
- Fix `RemoveAllDirs` failing with `ENOTEMPTY`: directories are now removed after their contents (deepest-first) instead of on first visit during the pre-order walk ([`@auguwu`])

#### Noelware.Violet.Filesystem.Experimental
- Added **Dir**, analogus to `violet::filesystem::File` but for directories ([`@auguwu`])

#### Noelware.Violet.Subprocess (from [`26.06`][subprocess-26.04])
- `ChildStdin`, `ChildStdout`, and `ChildStderr` are now non-default-constructible, non-copyable, and move-only, they wrap an owning `FileDescriptor` and the previous implicit copies were unsound ([`@auguwu`])
- [macOS] `Child::Wait` now falls back to `waitpid` when `kevent` registration fails with `ESRCH` (the child already exited between `Spawn` and `Wait`), instead of surfacing the error ([`@auguwu`])

[subprocess-26.04]: https://github.com/Noelware/Violet.Subprocess/releases/tag/26.06

#### Noelware.Violet.Experimental
- Added **violet::experimental::Slice**, which is a `std::array`-like container ([`@auguwu`])

#### Noelware.Violet.Experimental.Synchronization
- Added **violet::experimental::sync::ReadWriteLock**, which is a shared-or-exclusive mutex ([`@auguwu`])
- Added **violet::experimental::sync::WaitGroup** ([`@auguwu`])

**Git History**: <https://github.com/Noelware/violet/compare/26.06.05...master>

### 26.06.05
#### Noelware.Violet
- Move type traits and concepts into their own header: `violet/Traits.h` (still re-exported when using `violet/Violet.h` header) ([`@auguwu`])
- **Optional**: Allow non-assignable copy/move operations to be available.
    - This disallowed `Optional<std::pair<const K, V>>` (like Abseil's **absl::flat_hash_map**) when building iterators.

#### Noelware.Violet.Experimental
- New types: **Mutex** (MutexLock, Condvar), **Synchronized**, and **Own**. ([`@auguwu`])
    - Violet can use Abseil's Mutex types if provided via `--@violet//buildsystem/bazel/flags:abseil=True`. We set this to `False`; Noelware interally uses Abseil but for consumers that don't want to depend on Abseil.
    - **Own** is a version of **std::shared_ptr** that works with shared base types that point to derived types and other fixes.
- New integral-based functions arrive from Eous' codebase. ([`@auguwu`])
- Deprecate **VIOLET_HAS_EXCEPTIONS**, **VIOLET_USE_RTTI**, **VIOLET_IS_LITTLE_ENDIAN**, and **VIOLET_IS_BIG_ENDIAN** for **VIOLET_FEATURE_{EXCEPTIONS|RTTI} / VIOLET_PLATFORM_{LITTLE|BIG}_ENDIAN** for consistency ([`@auguwu`])
- Add **anyhow::Error::ToString** ([`@auguwu`])

#### Noelware.Violet.Experimental.Time
This is a brand new framework that was brought from Eous' codebase.

This comes with **Duration**, **TimePoint**, and **Instant** for time manipulation and parsing that bridges C++'s `std::chrono`. Also provides `Clock` and `FakeClock`, which can be used instead of `std::chrono::{system|steady}_clock`. `FakeClock`'s primary use is for tests.

#### Noelware.Violet.Filesystem
- Fix bug where `CreateDirectories` using the full path instead of current segment ([`@auguwu`], [#47])

**Git History**: <https://github.com/Noelware/violet/compare/26.06.04...26.06.05>

### 26.06.04
This is a patch revision, nothing much has changed than the Meson distribution.

**Git History**: <https://github.com/Noelware/violet/compare/26.06.03...26.06.04>

### 26.06.03
This is a patch revision, nothing much has changed than the Meson distribution.

**Git History**: <https://github.com/Noelware/violet/compare/26.06.02...26.06.03>

### 26.06.02
#### Meson
- Fix issues where platform-specific defines were not being propagated ([`@auguwu`])
- **Meson** is now fully supported as a secondary buildsystem ([`@auguwu`])
    - Changelogs in releases will now include a way to add **Noelware.Violet** as a Meson wrapdb file
    - There is a new tarball (**mesondist.tgz**) that should be used over the Git repository or release tarballs as it strips all Bazel and CMake configurations.

#### Noelware.Violet.Experimental
- Add **violet::experimental::Any**, a new type originated from Noelware's Eous project that is type-erased, RTTI-friendly type over `std::any` ([`@auguwu`])

**Git History**: <https://github.com/Noelware/violet/compare/26.06.01...26.06.02>

### 26.06.01
#### Noelware.Violet
- **SmolString**: Expose `Data` and `Size` so that NTTP works ([`@auguwu`])

#### Noelware.Violet.Filesystem
- Remove deprecated parameters in `OpenOptions` ([`@auguwu`])

**Git History**: <https://github.com/Noelware/violet/compare/26.06...26.06.01>

### 26.06
- (breaking) Remove the old, deprecated platform/compiler/buildsystem/architecture-based macros that were deprecated in [26.05.05](#260505) ([`@auguwu`])
- (breaking) Deprecate `VIOLET_{M|T|UB|A}SAN` for `VIOLET_SANITIZER_{ADDRESS|MEMORY|THREAD|UNDEFINED}`, will be removed in a 26.07 release ([`@auguwu`])

#### CMake
- Improve interface around the CMake build. Getting closer to codegen from Bazel to CMake targets. ([`@auguwu`])

#### Meson
- Initial support for Meson. ([`@auguwu`])

#### Noelware.Violet
- Promote **violet::experimental::SmolString** to Noelware.Violet (now as `violet::SmolString`)
- **Iterator**: Add forwarded declarations for all iterable combinators ([`@auguwu`])
- **Iterator**: Make the return type for combinators more obvious ([`@auguwu`])
- **Iterator**: Add documentation for all iterable combinators ([`@auguwu`])
- **Iterator**: Add `underlying_iterator` and `underlying_iterator_t` type trait ([`@auguwu`])
- **Optional**: Add `Optional::operator<=>` for `violet::Nothing`, `violet::Optional`, `std::optional`, and `T` ([`@auguwu`])

#### Noelware.Violet.Filesystem
- Fix a issue where when using `WalkDirs`/`Dirs` fails to compile ([`@auguwu`])

**Git History**: <https://github.com/Noelware/violet/compare/26.05.08...26.06>

### 26.05.08
#### Noelware.Violet
- Fix more regressions in `Result` from returning the wrong type ([`@auguwu`])

#### Noelware.Violet.Experimental.Threading
- Make **CancellationTokenSource** copyable ([`@auguwu`])

**Git History**: <https://github.com/Noelware/violet/compare/26.05.07...26.05.08>

### 26.05.07
#### Noelware.Violet
- Fix regressions in **Result** and **Optional** by adding tests for std::reference_wrapper and `std::expected` on C++23 for **Result** and `std::optional` for **Optional** ([`@auguwu`])

**Git History**: <https://github.com/Noelware/violet/compare/26.05.06...26.05.07>

### 26.05.06
#### Noelware.Violet
- Add support for references in **Result** via `std::reference_wrapper`, like **Optional** ([`@auguwu`])
- Add a new panic system that should resembles Rust's panic interface ([`@auguwu`])
    - It'll use **std::terminate** by default, which means you can setup your own termination handlers via [`std::set_terminate`](https://en.cppreference.com/cpp/error/set_terminate).
    - Assertions don't use the new panic system as they should only `std::abort` the process. They'll use the backtrace system once that's available.
- Add `ANYHOW`, `ANYHOW_FMT`, `ENSURE`, and `ENSURE_FMT` macros in anyhow ([`@auguwu`])
    - Originated and ported from [`Noelware/Eous@5f1fb256`](https://github.com/Noelware/Eous/blob/5f1fb25692f054acea6695eed9cc8e575439ff71/src/eous/Macros.h#L16-L27)
- Add converting constructor for **Result\<T, E\>(Err\<F\>)** ([`@auguwu`])
- Add more methods to **Result** (not available in `Result<void, E>` specialization):
    - `Map`, `MapOr`, `MapOrElse`, `MapOrDefault`
    - `UnwrapOrDefault`

**Git History**: <https://github.com/Noelware/violet/compare/26.05.05...master>

### 26.05.05
- (breaking) Deprecate the `VIOLET_{COMPILER|ARCH|OS}` macros with `VIOLET_{PLATFORM|COMPILER|ARCH}_` prefix and add `VIOLET_BUILDSYSTEM_`-set of macros that are defined by the build system. ([`@auguwu`])
    - If no `VIOLET_BUILDSYSTEM_{<name>}` is set or if it's not Bazel, CMake, Meson, or GN, then a warning is emitted
    - The deprecated macros will still be available but will be removed in a 26.06 release.

#### Noelware.Violet
- Fix unwrapping a `Optional` not being constexpr-safe ([`@auguwu`])
- Add **VIOLET_IF_CONSTEVAL**/**VIOLET_IF_NOT_CONSTEVAL** for `if consteval {}` ([`@auguwu`])
- Move `Defer` and `CancellableDefer` to `violet/Defer.h` (`//violet:defer` Bazel target) ([`@auguwu`])
- **Result** and **Optional** can now work in constexpr contexts ([`@auguwu`])
- Add **UnwrapOrDefault** in **Result** and **Optional** if the value type supports default construction ([`@auguwu`])

#### Noelware.Violet.Testing
- **Runfiles**: Expose the test and non-test workspace name ([`@auguwu`])
- **Runfiles**: Expose Runfiles without being in a `cc_test`-like context ([`@auguwu`])
- **Runfiles**: Deprecate `VIOLET_TESTING_RUNFILES_WORKSPACE_NAME` as `_NAME` is redundant in the context of runfiles, use `VIOLET_TESTING_RUNFILES_WORKSPACE` instead ([`@auguwu`])

**Git History**: <https://github.com/Noelware/violet/compare/26.05.04...26.05.05>

### 26.05.04
- **Bazel**: Allow to use sanitizer flags together rather than exclusively ([`@auguwu`])

#### Noelware.Violet
- Fix `violet::Println(fmt, args...)` and `violet::Print(fmt, args...)` from recursively calling itself ([`@auguwu`])
- Cleanup the macros header file (which is Violet's `config.h` equivalent) ([`@auguwu`])
- Improve **Optional\<T\>**'s interface for `std::reference_wrapper` types, they work for all methods and functions ([`@auguwu`])

**Git History**: <https://github.com/Noelware/violet/compare/26.05.03...26.05.04>

### 26.05.03
- (breaking) Violet will now require the MSVC flag `/Zc:preprocessor` to be present

#### Noelware.Violet
- (breaking) Remove **violet::Optional<T&>** in favour of **violet::Optional\<std::reference_wrapper\<T\>\>** ([`@auguwu`])

#### Noelware.Violet.Experimental
- Don't decay return types in `OneOf::Visit` ([`@auguwu`])
- Add default constructor for `OneOf` if the first type is default constructible ([`@auguwu`])
- Add **const&&** overload for `OneOf::Visit` ([`@auguwu`])

**Git History**: <https://github.com/Noelware/violet/compare/26.05.02...26.05.03>

### 26.05.02
#### Noelware.Violet
- Add **violet::Some**, which acts like **violet::Ok** but for optional values ([`@auguwu`])

#### Noelware.Violet.Experimental
- Add **TypeId** for safe, no-RTTI-enabled type indexes ([`@auguwu`])
- Add **Mono** for a replacement for `std::monostate` ([`@auguwu`])

**Git History**: <https://github.com/Noelware/violet/compare/26.05.01...26.05.02>

### 26.05.01
#### Noelware.Violet
- Make `violet::Ok` as a struct instead of a constexpr function ([`@auguwu`])
- Added an implicit converting constructor from `violet::Err<Other>` -> `violet::Err<E>` when `E`
  is constructible from `Other`, which fixes issues with `VIOLET_TRY` on `violet::io::Error` ([`@auguwu`])
- Replaced the unconstrained `T` constructor in **violet::anyhow::Error** that conflicted with the new forwarding, constrained `E&&` overload ([`@auguwu`])

**Git History**: <https://github.com/Noelware/violet/compare/26.05...26.05.01>

### 26.05
- **Breaking**: All Bazel targets now use hidden visibility by default, public APIs will be marked with `VIOLET_API` ([`@auguwu`])
    - On Windows, you can set the `win32_dllexport` flag to **True** (`--@violet//:win32_dllexport=[True|False]`) so that MSVC will see `__declspec(dllexport)` instead of `__declspec(dllimport)`.
- There is now more annotations related to lifetime bounds and more. ([`@auguwu`])

#### Noelware.Violet
- Add **operator bool()** definition to `violet::Bitflags` ([`@auguwu`])
- Make the default constructor for **violet::terminal::Style** be the "reset" marker (`\033[0m`) ([`@auguwu`])
- Add **violet::Defer** and **violet::CancellableDefer** (and C-style macros) ([`@auguwu`])
- Add **violet::strings::Join** and **violet::strings::Lines** utility ([`@auguwu`])
- Fix return type errors in **violet::Result** ([`@auguwu`])
- Improve iterators framework ([`@auguwu`])
    - `MkIterable` now supports rvalues **correctly**
    - Containers that have `.begin()` and `.end()` can resolve into `MkIterable` correctly

#### Noelware.Violet.IO
- Add implicit copy/move constructors for **Error** and **PlatformError** ([`@auguwu`])

#### Noelware.Violet.Experimental
- Delete copy constructors for **OneOf<Ts...>** if `<Ts...>` has one or more non-copyable constructors/copy assignments ([`@auguwu`])

#### Noelware.Violet.Experimental.Threading
- Add thread cancellation (**CancellationToken**, **CancellationTokenSource**) ([`@auguwu`])

**Git History**: <https://github.com/Noelware/violet/compare/26.04.06...26.05>

### 26.04.06
#### Noelware.Violet
- Fix GCC errors when **__builtin_COLUMN()** doesn't exist and `#pragma` errors as well ([`@auguwu`])
- **Optional** and **Result** now use the infrastructure of **violet::SourceLocation** and **violet::PrintErrln** ([`@auguwu`])

**Git History**: <https://github.com/Noelware/violet/compare/26.04.05...26.04.06>

### 26.04.05
#### Noelware.Violet
- Add **violet/SourceLocation.h** header to bridge **std::source_location** so it can be constructible ([`@auguwu`])

**Git History**: <https://github.com/Noelware/violet/compare/26.04.04...26.04.05>

### 26.04.04
#### Noelware.Violet
- Add **violet/Print.h** header to bridge the `<print>` header in C++23 that works in C++20 ([`@auguwu`])
- Moved all assertion logic into `violet/Language/Assert.h` so that it doesn't have to depend on `violet/Violet.h` if it is not needed ([`@auguwu`])

#### Noelware.Violet.Experimental
- **SmolString** now uses Violet's assertion logic rather than C's `assert` macro ([`@auguwu`])
- Fix bug in **OneOf** where `OneOf<Ts...>::IndexOf<T>` doesn't remove cvref qualifiers and other magic stuff ([`@auguwu`])

**Git History**: <https://github.com/Noelware/violet/compare/26.04.03...26.04.04>

### 26.04.03
#### Noelware.Violet
- Fix **missing `dummy.cc` file** when using any framework-specific targets like `@violet//:violet` ([`@auguwu`])

#### Noelware.Violet.IO
- Add **io::Error::FromOSError** to use a OS error instead of `errno` (on Unix) ([`@auguwu`])

**Git History**: <https://github.com/Noelware/violet/compare/26.04.02...26.04.03>

### 26.04.02
#### Noelware.Violet
- Fix distribution tool from removing a needed `cc_library` rule ([`@auguwu`])

**Git History**: <https://github.com/Noelware/violet/compare/26.04.01...26.04.02>

### 26.04.01
#### Noelware.Violet
- Allow **violet::Optional** to hold references ([`@auguwu`])

#### Noelware.Violet.Experimental
- Introduce **violet::experimental::OneOf**, a experimental type to be used as a discriminated union. ([`@auguwu`])

#### Noelware.Violet.IO
- Reimplement **violet::io::ReadToString** for readable types ([`@auguwu`])
- Fix issues within the `Vec<UInt8>` reader ([`@auguwu`])

#### Noelware.Violet.IO.Experimental
- Fully implement **violet::io::experimental::ReadToString** for any input streams and allow a `String` type to be specified that implements the following constraints: ([`@auguwu`])
    - `type value_type = ...;` must be present
    - `type size_type  = ...;` must be present
    - `String::reserve(size_type)` must be present
    - `String::append(value_type*, size_type)` must be present
- Fix bug in **ReadToString** and **ByteArrayInputStream** when reading will overflow a `UInt8` due to a dev issue ([`@auguwu`])

**Git History**: <https://github.com/Noelware/violet/compare/26.04...26.04.01>

### 26.04
- [Bazel] Add framework-specific "uber" libraries under `@violet` ([`@auguwu`])
    - This will ensure that you can pick out which framework you want to use. I.e, `@violet` will point to Noelware.Violet, `@violet//:io` will point to all `@violet//violet/io`.

#### Noelware.Violet
- Fix **VIOLET_VERSION** not being defined in `violet/Runtime/Info.h` ([`@auguwu`])
- Remove `violet/System/Which.h` header and implementation ([`@auguwu`])

#### Noelware.Violet.Experimental
- Add documentation for methods in **SmolString** ([`@auguwu`])

#### Noelware.Violet.Filesystem
- Fix bug where `violet::filesystem::RemoveAllDirs` doesn't properly clean up and throws `I/o error (system error «20»): Not a directory` ([`@auguwu`])
- Add `violet::filesystem::Executable` to check if a file is executable ([`@auguwu`])

#### Noelware.Violet.Testing
- Add **CaptureStream** RAII guard to capture a `std::ostream` for tests ([`@auguwu`])

**Git History**: <https://github.com/Noelware/violet/compare/26.03.09...26.04>

### 26.03.09
#### Noelware.Violet
- Add `violet/Runtime/Info.h` header to provide version information about the **Noelware.Violet** framework ([`@auguwu`])
- Add **SmolString** experimental primitive for small strings ([`@auguwu`])
- Add **anyhow::Chain** iterator to iterate over a error's contextual frames ([`@auguwu`])

**Git History**: <https://github.com/Noelware/violet/compare/26.03.08...26.03.09>

### 26.03.08
#### Noelware.Violet
- Add **violet::strings::SplitN** utility ([`@auguwu`])
- Added **VIOLET_DEPRECATED** and **VIOLET_DEPRECATED_BECAUSE** macros ([`@auguwu`])
- Fix `VIOLET_TRY_VOID` macro from expanding `#pragma`s ([`@auguwu`])

#### Noelware.Violet.Filesystem
- Fix issues when using `Create`, `CreateNew`, and `Write` open flags ([`@auguwu`])

#### Noelware.Violet.IO.Experimental
- Add output stream support ([`@auguwu`])
    - file
    - stdout, stderr
    - string
    - byte array

**Git History**: <https://github.com/Noelware/violet/compare/26.03.07...26.03.08>

### 26.03.07
#### Noelware.Violet
- Fix out of bounds string in **violet::sys::WorkingDirectory** ([`@auguwu`])
- Don't use `VIOLET_ASSERT` in `violet::sys::SetEnv`, `violet::sys::RemoveEnv`

**Git History**: <https://github.com/Noelware/violet/compare/26.03.07...26.03.06>

### 26.03.06
#### Noelware.Violet
- Fixed memory-related issues in **violet/anyhow.h** ([`@auguwu`])
- Use **std::abort** in `VIOLET_ASSERT`/`VIOLET_DEBUG_ASSERT` macros ([`@auguwu`])

**Git History**: <https://github.com/Noelware/violet/compare/26.03.06...26.03.05>

### 26.03.05
#### Noelware.Violet
- Add documentation for all headers inside of this framework ([`@auguwu`])
- Add **optional_type** and **optional_type_t** type traits inside of `violet/Container/Optional.h` rather than as internals ([`@auguwu`])
- Add **result_type**, **result_value_type_t**, and **result_error_type_t** type traits ([`@auguwu`])
- Remove source location printing in **violet::anyhow** ([`@auguwu`])
- Add **VIOLET_TRY** and **VIOLET_TRY_VOID** macros for Clang/GCC ([`@auguwu`])
- Add **VIOLET_UNIQUE_NAME** and **VIOLET_CONCAT** macros ([`@auguwu`])
- **Breaking**: Return `U` instead of an always engaged `Optional<U>` in `Optional::MapOr` ([`@auguwu`])
- **Breaking**: Add rvalue variants of `Result::Error()` and remove `Result::IntoErr()` ([`@auguwu`])
- **Breaking**: Remove Abseil dependency as it is no longer needed ([`@auguwu`], [#27])

#### Noelware.Violet.IO
- Add documentation for all headers inside of this framework ([`@auguwu`])

### Noelware.Violet.Filesystem
- Add documentation for all headers inside of this framework ([`@auguwu`])
- Added **xattr::List** to list a file's extended attributes, if supported ([`@auguwu`])
- **Breaking [Linux]**: In `filesystem::Copy`, return the total amount of bytes rather than the last counter ([`@auguwu`])

**Git History**: <https://github.com/Noelware/violet/compare/26.02.05...26.02.04>

### 26.03.04
- **Noelware.Violet.IO.Experimental**: Add `Position` and `EOS` methods to ByteArrayInputStream and StringInputStream ([`@auguwu`])
- **Noelware.Violet.IO.Experimental**: Add documentation to all InputStreams ([`@auguwu`])
- **Noelware.Violet**: Add `violet/Strings.h` header, which provide utilities for strings, original implementation originated from [`Noelware/Eous`](https://github.com/Noelware/Eous ([`@auguwu`])
- **Noelware.Violet**: Implement **violet::anyhow** (original impl from [`Noelware/Eous`](https://github.com/Noelware/Eous)) ([`@auguwu`])

**Git History**: <https://github.com/Noelware/violet/compare/26.02.03...26.02.04>

### 26.03.03
- **Noelware.Violet.IO**: Fix `stdin_input_stream` target not including the Unix implementation ([`@auguwu`])

**Git History**: <https://github.com/Noelware/violet/compare/26.03.02...26.03.03>

### 26.03.02
- **Noelware.Violet**: Get rid of `violet::StringifyFormatter` and write `std::formatter` in-place ([`@auguwu`])

**Git History**: <https://github.com/Noelware/violet/compare/26.03.01...26.03.02>

### 26.03.01
- **Noelware.Violet**: Fix ADL issues with `VIOLET_TO_STRING` macro (and `violet::StringifyFormatter` class) ([`@auguwu`])

**Git History**: <https://github.com/Noelware/violet/compare/26.03...26.03.01>

### 26.02.03
- **Noelware.Violet.IO**: Add `Noelware.Violet.IO.Experimental` framework ([`@auguwu`])
- **Noelware.Violet.IO.Experimental**: Add input streams for stdin, files, strings, and byte arrays (`Vec<UInt8>`) ([`@auguwu`])
- **Noelware.Violet.IO**: Fix issue where `free` wasn't found in `violet::util::DemangleCXXName` ([`@auguwu`])
- **Noelware.Violet**: Add `VIOLET_HOT` and `VIOLET_IS_{LITTLE|BIG}_ENDIAN` macros ([`@auguwu`])
- **Noelware.Violet**: Remove numeric framework as it wasn't needed ([`@auguwu`])
- **Noelware.Violet**: Remove `VIOLET_UNREACHABLE_WITH` and `VIOLET_UNREACHABLE` will use `std::unreachable()` in C++23 ([`@auguwu`])
- **Noelware.Violet.IO**, **Noelware.Violet** (`Support` framework): Fix errors with `-fno-exceptions`-enabled code ([`@auguwu`], [#22])
- **Noelware.Violet**: Remove flat hash map/set, btree maps from Abseil ([`@auguwu`])
- **Noelware.Violet**: Remove Numeric framework ([`@auguwu`])
- **Noelware.Violet**: Refractor `violet::Result<T, E>` API ([`@auguwu`])
    - Add stricter requirements for both `violet::Result` and `violet::Err`
    - Add `is_result`, `is_result_v` type traits and `nested_result` C++ concept
    - `Unwrap`, `UnwrapErr`, `Expect` will show source location where it was thrown at
    - Added new functions:
        - `AndThen`
        - `Transpose`
        - `Inspect`
        - `InspectErr`
        - `IntoErr`
        - `OkAnd`
        - `ErrAnd`
- **Noelware.Violet**: Refractor `violet::Optional<T>` API ([`@auguwu`], [PR #23])
    - Added stricter requirements
    - Add `is_optional`, `is_optional_v` type traits
    - `Unwrap`, `Expect` will show source location where it was thrown at

**Git History**: <https://github.com/Noelware/violet/compare/26.02.02...26.02.03>

### 26.02.03-dev.2
- **Noelware.Violet**: Add `VIOLET_HOT` and `VIOLET_IS_{LITTLE|BIG}_ENDIAN` macros ([`@auguwu`])
- **Noelware.Violet**: Remove numeric framework as it wasn't needed ([`@auguwu`])
- **Noelware.Violet**: Remove `VIOLET_UNREACHABLE_WITH` and `VIOLET_UNREACHABLE` will use `std::unreachable()` in C++23 ([`@auguwu`])
- **Noelware.Violet.IO**, **Noelware.Violet** (`Support` framework): Fix errors with `-fno-exceptions`-enabled code ([`@auguwu`], [#22])

**Git History**: <https://github.com/Noelware/violet/compare/26.02.03-dev.1...26.02.03-dev.2>

### 26.02.03-dev.1
- **Noelware.Violet.IO**: Fix issue where `free` wasn't found in `violet::util::DemangleCXXName` ([`@auguwu`])

**Git History**: <https://github.com/Noelware/violet/compare/26.02.03-dev...26.02.03-dev.1>

### 26.02.03-dev [prerelease]
- **Noelware.Violet.IO**: Add `Noelware.Violet.IO.Experimental` framework ([`@auguwu`])
- **Noelware.Violet.IO.Experimental**: Add input streams for stdin, files, strings, and byte arrays (`Vec<UInt8>`) ([`@auguwu`])

**Git History**: <https://github.com/Noelware/violet/compare/26.02.02...26.02.03-dev>

### 26.02.02
- **Noelware.Violet.Testing**: Add loose workspace name detection based off context (@auguwu)
- **Noelware.Violet.IO**: `FileDescriptor` flushes with `EINVAL` on non-file descriptors (i.e, `STDOUT_FILENO`) (#19, @auguwu)
- **Noelware.Violet.Filesystem**: Fix out-of-bounds error with `violet::filesystem::Canonicalize` (@auguwu)
- Fix `VIOLET_VERSION_STR` definition not encoded as a string (#20, @auguwu)

**Git History**: https://github.com/Noelware/violet/compare/26.02.01...26.02.02

### 26.02.01
- **Noelware.Violet.IO**: Make `FileDescriptor` copyable and movable

**Git History**: https://github.com/Noelware/violet/compare/26.02...26.02.01

### 26.02
This release indicates that Violet is ready to be shipped as a **MVP**. Report any issues you might have to our [issue tracker](https://github.com/Noelware/violet/issues/new).

#### Available Frameworks
- **Noelware.Violet** (`@violet//violet`, `@violet//violet/container`, `@violet//violet/iterator`, `@violet//violet/system`, `@violet//violet/support`, `@violet//violet/numeric`)
- **Noelware.Violet.Events** (`@violet//violet/events`)
- **Noelware.Violet.Filesystem** (`@violet//violet/filesystem`)
- **Noelware.Violet.IO** (`@violet//violet/io`)
- **Noelware.Violet.Testing** (`@violet//violet/testing`)

**Git History**: https://github.com/Noelware/violet/commits/26.02

[`@auguwu`]: https://github.com/auguwu

[PR #23]: https://github.com/Noelware/violet/pull/23
[#47]: https://github.com/Noelware/violet/issues/47
[#27]: https://github.com/Noelware/violet/issues/27
[#22]: https://github.com/Noelware/violet/issues/22
