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
//
//! # 🌺💜 `violet/Experimental/Mutex.h`
//! **violet::experimental::Mutex** is a weird one. We don't implement our own implementation
//! as we prefer to use Abseil's `Mutex`, but we know that `Noelware.Violet` shouldn't really
//! rely on thirdparty dependencies, so we made this opt-in via feature flags:
//!
//! * Bazel: `--@violet//buildsystem/bazel/flags:abseil=True`
//! * Meson: `-Dabseil=true`
//! * CMake: `-DVIOLET_USE_ABSEIL:BOOL=ON`
//! * Foreign: set `-DVIOLET_FEATURE_ABSEIL=1` when compiling this header
//!
//! Features available on Abseil-enabled builds (documentated, not bridged):
//! * Deadlock detection (`EnableDebugLog`, `ForgetDeadlockInfo`)
//! * Invariant debugging (`EnableInvariantDebugging`)
//! * Reader/writer separation lives in `violet::experimental::sync::ReadWriteLock` instead. **Mutex**
//!   is exclusive only.

#pragma once

#include <violet/Experimental/Time/Instant.h>

/**
 * @macro VIOLET_LOCKABLE
 * @since 26.06.05
 *
 * Marks a class as a lock (a "capability") for Clang's [thread-safety analysis].
 *
 * Once a class is marked, its instances can be named in [`VIOLET_GUARDED_BY`],
 * [`VIOLET_EXCLUSIVE_LOCKS_REQUIRED`] and the other annotations. The analysis then
 * tracks when each instance is held. [`Mutex`] and [`RecursiveMutex`] are marked
 * with it.
 *
 * ## Remarks
 * On Abseil-enabled builds this expands to `ABSL_LOCKABLE`. Otherwise it expands to
 * `__attribute__((lockable))` when the compiler supports that attribute. On compilers
 * without it, such as GCC and MSVC, it expands to nothing, and so does every
 * annotation in this header. The analysis only runs under Clang with `-Wthread-safety`.
 *
 * [thread-safety analysis]: https://clang.llvm.org/docs/ThreadSafetyAnalysis.html
 *
 * ## Example
 * ```cpp
 * struct VIOLET_LOCKABLE SpinLock {
 *     void Lock() VIOLET_EXCLUSIVE_LOCK_FUNCTION();
 *     void Unlock() VIOLET_UNLOCK_FUNCTION();
 * };
 * ```
 */

/**
 * @macro VIOLET_SCOPED_LOCKABLE
 * @since 26.06.05
 *
 * Marks a class as an RAII guard whose lifetime holds a lock.
 *
 * The guard's constructor is annotated with [`VIOLET_EXCLUSIVE_LOCK_FUNCTION`] and names
 * the lock it acquires. Its destructor is annotated with [`VIOLET_UNLOCK_FUNCTION`]. The
 * analysis then treats that lock as held for as long as the guard is in scope.
 * [`MutexLock`], [`LockGuard`] and [`UniqueLock`] are marked with it.
 *
 * ## Example
 * ```cpp
 * struct VIOLET_SCOPED_LOCKABLE SpinGuard {
 *     explicit SpinGuard(SpinLock& lock) VIOLET_EXCLUSIVE_LOCK_FUNCTION(lock);
 *     ~SpinGuard() VIOLET_UNLOCK_FUNCTION();
 * };
 * ```
 */

/**
 * @macro VIOLET_GUARDED_BY
 * @since 26.06.05
 * @param ... the lock that must be held to read or write the annotated member.
 *
 * Declares that a data member may only be accessed while the given lock is held.
 *
 * Reading or writing the member without holding the lock produces a warning.
 *
 * ## Example
 * ```cpp
 * struct Counter {
 *     void Bump()
 *     {
 *         MutexLock lock(n_mux);
 *         n_value++;
 *     }
 *
 * private:
 *     Mutex n_mux;
 *     Int32 n_value VIOLET_GUARDED_BY(n_mux) = 0;
 * };
 * ```
 */

/**
 * @macro VIOLET_PT_GUARDED_BY
 * @since 26.06.05
 * @param ... the lock that must be held to access the data the annotated pointer points to.
 *
 * Declares that the data a pointer member points to may only be accessed while the
 * given lock is held. The pointer itself is not guarded.
 *
 * Combine it with [`VIOLET_GUARDED_BY`] if the pointer itself also needs protecting.
 *
 * ## Example
 * ```cpp
 * Mutex mux;
 * std::unique_ptr<State> state VIOLET_PT_GUARDED_BY(mux);
 * ```
 */

/**
 * @macro VIOLET_EXCLUSIVE_LOCKS_REQUIRED
 * @since 26.06.05
 * @param ... one or more locks the caller must hold.
 *
 * Declares that a function may only be called while the caller holds the given locks.
 *
 * The function does not acquire or release the locks. It assumes they are held for its
 * whole body. Calling it without holding them produces a warning. [`Mutex::Await`] and
 * [`Condvar::Wait`] use it.
 *
 * ## Example
 * ```cpp
 * void FlushLocked() VIOLET_EXCLUSIVE_LOCKS_REQUIRED(n_mux);
 * ```
 */

/**
 * @macro VIOLET_EXCLUSIVE_LOCK_FUNCTION
 * @since 26.06.05
 * @param ... the locks the function acquires. Leave it empty when the function locks
 *            `this`.
 *
 * Declares that a function acquires the given locks and still holds them when it
 * returns.
 *
 * Use it on `Lock()` methods with no arguments, and on guard constructors with the lock
 * they take, as in [`LockGuard`].
 *
 * ## Example
 * ```cpp
 * void Lock() VIOLET_EXCLUSIVE_LOCK_FUNCTION();
 * explicit SpinGuard(SpinLock& lock) VIOLET_EXCLUSIVE_LOCK_FUNCTION(lock);
 * ```
 */

/**
 * @macro VIOLET_UNLOCK_FUNCTION
 * @since 26.06.05
 * @param ... the locks the function releases. Leave it empty when the function unlocks
 *            `this`, or for a guard's destructor.
 *
 * Declares that a function releases the given locks. The caller must hold them when it
 * calls the function.
 *
 * ## Example
 * ```cpp
 * void Unlock() VIOLET_UNLOCK_FUNCTION();
 * ~SpinGuard() VIOLET_UNLOCK_FUNCTION();
 * ```
 */

/**
 * @macro VIOLET_EXCLUSIVE_TRYLOCK_FUNCTION
 * @since 26.06.05
 * @param ... the return value that means success, usually `true`, optionally followed
 *            by the locks acquired.
 *
 * Declares that a function may acquire a lock, and that its return value says whether
 * it did.
 *
 * The analysis treats the lock as held only on the branch where the result equals the
 * success value.
 *
 * ## Example
 * ```cpp
 * bool TryLock() VIOLET_EXCLUSIVE_TRYLOCK_FUNCTION(true);
 *
 * if (mux.TryLock()) {
 *     // `mux` is held here
 *     mux.Unlock();
 * }
 * ```
 */

/**
 * @macro VIOLET_LOCKS_EXCLUDED
 * @since current
 * @param ... one or more locks the caller must **not** hold.
 *
 * Declares that a function must not be called while the caller holds the given locks.
 *
 * Use it on functions that acquire the lock themselves, so that a caller already
 * holding it, which would deadlock on a non-recursive [`Mutex`], gets a warning
 * instead. [`UniqueLock`]'s [`defer_lock`] constructor uses it.
 *
 * ## Remarks
 * Clang only enforces this under `-Wthread-safety-negative`; plain `-Wthread-safety`
 * does not check it.
 *
 * ## Example
 * ```cpp
 * void Push(Job job) VIOLET_LOCKS_EXCLUDED(n_mux)
 * {
 *     MutexLock lock(n_mux);
 *     n_queue.push_back(std::move(job));
 * }
 * ```
 */

/**
 * @macro VIOLET_NO_THREAD_SAFETY_ANALYSIS
 * @since 26.06.05
 *
 * Turns off thread-safety analysis for the body of the annotated function.
 *
 * Use it when a function's locking is correct but the analysis cannot follow it. For
 * example: locks taken conditionally, ownership moved between objects as in
 * [`UniqueLock`]'s move assignment, or re-entrant locking on [`RecursiveMutex`].
 * Keep such functions small, since nothing inside them is checked.
 *
 * ## Remarks
 * This is defined the same way on Abseil and non-Abseil builds: it expands to
 * `__attribute__((no_thread_safety_analysis))` when supported, otherwise to nothing.
 *
 * ## Example
 * ```cpp
 * void Reenter() VIOLET_NO_THREAD_SAFETY_ANALYSIS
 * {
 *     LockGuard outer(n_rmux);
 *     LockGuard inner(n_rmux); // would otherwise warn: already held
 * }
 * ```
 */

#if defined(VIOLET_FEATURE_ABSEIL) && VIOLET_FEATURE_ABSEIL
#include "absl/base/thread_annotations.h" // IWYU pragma: export
#include "absl/synchronization/mutex.h"

#define VIOLET_LOCKABLE ABSL_LOCKABLE
#define VIOLET_SCOPED_LOCKABLE ABSL_SCOPED_LOCKABLE
#define VIOLET_GUARDED_BY(...) ABSL_GUARDED_BY(__VA_ARGS__)
#define VIOLET_PT_GUARDED_BY(...) ABSL_PT_GUARDED_BY(__VA_ARGS__)
#define VIOLET_EXCLUSIVE_LOCKS_REQUIRED(...) ABSL_EXCLUSIVE_LOCKS_REQUIRED(__VA_ARGS__)
#define VIOLET_EXCLUSIVE_LOCK_FUNCTION(...) ABSL_EXCLUSIVE_LOCK_FUNCTION(__VA_ARGS__)
#define VIOLET_UNLOCK_FUNCTION(...) ABSL_UNLOCK_FUNCTION(__VA_ARGS__)
#define VIOLET_EXCLUSIVE_TRYLOCK_FUNCTION(...) ABSL_EXCLUSIVE_TRYLOCK_FUNCTION(__VA_ARGS__)
#define VIOLET_LOCKS_EXCLUDED(...) ABSL_LOCKS_EXCLUDED(__VA_ARGS__)
#define VIOLET_SHARED_LOCK_FUNCTION(...) ABSL_SHARED_LOCK_FUNCTION(__VA_ARGS__)
#define VIOLET_SHARED_TRYLOCK_FUNCTION(...) ABSL_SHARED_TRYLOCK_FUNCTION(__VA_ARGS__)
#define VIOLET_SHARED_LOCKS_REQUIRED(...) ABSL_SHARED_LOCKS_REQUIRED(__VA_ARGS__)
#else
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <shared_mutex>

#if VIOLET_HAS_ATTRIBUTE(lockable)
#define VIOLET_LOCKABLE __attribute__((lockable))
#else
#define VIOLET_LOCKABLE
#endif

#if VIOLET_HAS_ATTRIBUTE(scoped_lockable)
#define VIOLET_SCOPED_LOCKABLE __attribute__((scoped_lockable))
#else
#define VIOLET_SCOPED_LOCKABLE
#endif

#if VIOLET_HAS_ATTRIBUTE(guarded_by)
#define VIOLET_GUARDED_BY(...) __attribute__((guarded_by(__VA_ARGS__)))
#else
#define VIOLET_GUARDED_BY(...)
#endif

#if VIOLET_HAS_ATTRIBUTE(pt_guarded_by)
#define VIOLET_PT_GUARDED_BY(...) __attribute__((pt_guarded_by(__VA_ARGS__)))
#else
#define VIOLET_PT_GUARDED_BY(...)
#endif

#if VIOLET_HAS_ATTRIBUTE(exclusive_lock_function)
#define VIOLET_EXCLUSIVE_LOCK_FUNCTION(...) __attribute__((exclusive_lock_function(__VA_ARGS__)))
#else
#define VIOLET_EXCLUSIVE_LOCK_FUNCTION(...)
#endif

#if VIOLET_HAS_ATTRIBUTE(unlock_function)
#define VIOLET_UNLOCK_FUNCTION(...) __attribute__((unlock_function(__VA_ARGS__)))
#else
#define VIOLET_UNLOCK_FUNCTION(...)
#endif

#if VIOLET_HAS_ATTRIBUTE(exclusive_locks_required)
#define VIOLET_EXCLUSIVE_LOCKS_REQUIRED(...) __attribute__((exclusive_locks_required(__VA_ARGS__)))
#else
#define VIOLET_EXCLUSIVE_LOCKS_REQUIRED(...)
#endif

#if VIOLET_HAS_ATTRIBUTE(exclusive_trylock_function)
#define VIOLET_EXCLUSIVE_TRYLOCK_FUNCTION(...) __attribute__((exclusive_trylock_function(__VA_ARGS__)))
#else
#define VIOLET_EXCLUSIVE_TRYLOCK_FUNCTION(...)
#endif

#if VIOLET_HAVE_ATTRIBUTE(locks_excluded)
#define VIOLET_LOCKS_EXCLUDED(...) __attribute__((locks_excluded(__VA_ARGS__)))
#else
#define VIOLET_LOCKS_EXCLUDED(...)
#endif

#if VIOLET_HAVE_ATTRIBUTE(shared_lock_function)
#define VIOLET_SHARED_TRYLOCK_FUNCTION(...) __attribute__((shared_lock_function(__VA_ARGS__)))
#else
#define VIOLET_SHARED_TRYLOCK_FUNCTION(...)
#endif

#if VIOLET_HAVE_ATTRIBUTE(shared_trylock_function)
#define VIOLET_SHARED_TRYLOCK_FUNCTION(...) __attribute__((shared_trylock_function(__VA_ARGS__)))
#else
#define VIOLET_SHARED_TRYLOCK_FUNCTION(...)
#endif

#if VIOLET_HAVE_ATTRIBUTE(shared_locks_required)
#define VIOLET_SHARED_LOCKS_REQUIRED(...) __attribute__((shared_locks_required(__VA_ARGS__)))
#else
#define VIOLET_SHARED_LOCKS_REQUIRED(...)
#endif
#endif

#if VIOLET_HAS_ATTRIBUTE(no_thread_safety_analysis)
#define VIOLET_NO_THREAD_SAFETY_ANALYSIS __attribute__((no_thread_safety_analysis))
#else
#define VIOLET_NO_THREAD_SAFETY_ANALYSIS
#endif

namespace violet::experimental {
namespace chrono {
struct Duration;
}

struct Condvar;

namespace mutex {

/// Tag type that tells a lock wrapper **not** to acquire the lock when it is constructed.
///
/// Use the [`defer_lock`] constant rather than constructing this type yourself.
/// [`UniqueLock`] takes this tag to bind to a lockable without locking it. You then
/// call [`UniqueLock::Lock`] or [`UniqueLock::TryLock`] when you are ready.
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") defer_lock_t final {
    VIOLET_EXPLICIT defer_lock_t() noexcept = default;
};

/// Tag type that tells a lock wrapper to **try** to acquire the lock without blocking.
///
/// Use the [`try_to_lock`] constant rather than constructing this type yourself.
/// [`UniqueLock`] takes this tag to call `TryLock()` on construction. Check
/// [`UniqueLock::OwnsLock`] afterwards to see whether it succeeded. The lockable must
/// satisfy [`Lockable`].
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") try_to_lock_t final {
    VIOLET_EXPLICIT try_to_lock_t() noexcept = default;
};

/// Tag type that tells a lock wrapper the calling thread **already holds** the lock.
///
/// Use the [`adopt_lock`] constant rather than constructing this type yourself.
/// [`LockGuard`] and [`UniqueLock`] take this tag to take over a lock that is already
/// held without acquiring it again. The wrapper still releases the lock when it is
/// destroyed.
///
/// ## Remarks
/// Adopting a lock that the current thread does not hold is undefined behaviour.
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("current") adopt_lock_t final {
    VIOLET_EXPLICIT adopt_lock_t() noexcept = default;
};

} // namespace mutex

/// An instance of [`mutex::defer_lock_t`]: bind a lock wrapper without acquiring the lock.
///
/// ## Example
/// ```cpp
/// UniqueLock lock(mux, violet::experimental::defer_lock);
/// /* ... */
/// lock.Lock();
/// ```
NOELDOC_EXPERIMENTAL_SINCE("current")
inline constexpr mutex::defer_lock_t defer_lock{};

/// An instance of [`mutex::try_to_lock_t`]: try to acquire the lock without blocking.
///
/// ## Example
/// ```cpp
/// UniqueLock lock(mux, violet::experimental::try_to_lock);
/// if (!lock) {
///     return; // someone else holds it
/// }
/// ```
NOELDOC_EXPERIMENTAL_SINCE("current")
inline constexpr mutex::try_to_lock_t try_to_lock{};

/// An instance of [`mutex::adopt_lock_t`]: take over a lock the current thread already holds.
///
/// ## Example
/// ```cpp
/// mux.Lock();
/// LockGuard guard(mux, violet::experimental::adopt_lock); // releases `mux` at scope exit
/// ```
NOELDOC_EXPERIMENTAL_SINCE("current")
inline constexpr mutex::adopt_lock_t adopt_lock{};

/// Checks whether `L` can be exclusively locked and unlocked by Violet's lock wrappers.
///
/// A type satisfies `BasicLockable` if it has a `Lock()` member function that blocks
/// until the calling thread holds the lock, and an `Unlock()` member function that
/// releases it. This is Violet's version of C++'s [`BasicLockable`] named requirement,
/// using PascalCase names instead of `lock()`/`unlock()`.
///
/// [`LockGuard`] and [`UniqueLock`] require it, and [`Mutex`] and [`RecursiveMutex`]
/// satisfy it.
///
/// ## Remarks
/// The concept only checks that the calls compile. It cannot check what they do: types
/// that model it should make `Unlock()` release a lock acquired with `Lock()`. Calling
/// `Unlock()` without holding the lock is undefined unless the type documents otherwise.
///
/// [`BasicLockable`]: https://en.cppreference.com/cpp/named_req/BasicLockable
///
/// ## Example
/// ```cpp
/// #include <violet/Experimental/Mutex.h>
///
/// using violet::experimental::BasicLockable;
/// using violet::experimental::LockGuard;
///
/// struct SpinLock {
///     void Lock() { while (n_flag.test_and_set(std::memory_order_acquire)) {} }
///     void Unlock() { n_flag.clear(std::memory_order_release); }
///
/// private:
///     std::atomic_flag n_flag;
/// };
///
/// static_assert(BasicLockable<SpinLock>);
///
/// SpinLock spin;
/// {
///     LockGuard guard(spin);
///     /* access shared data here */
/// }
/// ```
///
/// @since current
template<typename L>
concept BasicLockable = requires(L& lock) {
    lock.Lock();
    lock.Unlock();
};

/// Checks whether `L` satisfies [`BasicLockable`] and also supports acquiring the lock
/// without blocking.
///
/// On top of [`BasicLockable`], the type needs a `TryLock()` member function that returns
/// exactly `bool`: **true** if the lock was acquired, otherwise **false**, and it must
/// not block. This is Violet's version of C++'s [`Lockable`] named requirement.
///
/// [`UniqueLock::TryLock`] and the [`try_to_lock`] constructor of [`UniqueLock`] require
/// it, and [`Mutex`] and [`RecursiveMutex`] satisfy it.
///
/// ## Remarks
/// The return type is checked with `std::same_as<bool>`, so a `TryLock()` that returns
/// something merely convertible to `bool` (an `int`, or a `Result`) does **not** satisfy
/// this concept.
///
/// [`Lockable`]: https://en.cppreference.com/cpp/named_req/Lockable
///
/// ## Example
/// ```cpp
/// #include <violet/Experimental/Mutex.h>
///
/// using violet::experimental::Lockable;
/// using violet::experimental::Mutex;
/// using violet::experimental::UniqueLock;
///
/// static_assert(Lockable<Mutex>);
///
/// Mutex mux;
/// UniqueLock lock(mux, violet::experimental::try_to_lock);
/// if (lock.OwnsLock()) {
///     /* got it without blocking */
/// }
/// ```
///
/// @since current
template<typename L>
concept Lockable = BasicLockable<L> && requires(L& lock) {
    { lock.TryLock() } -> std::same_as<bool>;
};

template<typename L>
concept SharedLockable = requires(L& lock) {
    lock.LockShared();
    lock.UnlockShared();
    { lock.TryLockShared() } -> std::same_as<bool>;
};

// NOLINTBEGIN(modernize-use-trailing-return-type)

/// A mutual exclusion primitive for protecting shared data bridged by [`absl::Mutex`] on Abseil-enabled
/// builds or [`std::mutex`] otherwise. View the [module documentation](#) on why we decided to bridge
/// versus building our own.
///
/// Violet's Mutex provides exclusive access to shared data ensuring that only one thread
/// can access the protected resource at a time. This lockable class also supports C++'s standard
/// `Lockable` named requirements, making it compatible with [`std::unique_lock`], [`std::lock_guard`],
/// and other RAII lock wrappers.
///
/// We decided to split the structure of "read / write" locks to
/// [`ReadWriteLock`][violet::experimental::sync::ReadWriteLock], while `Mutex` is an "exclusive only" lock.
///
/// When built with Abseil support (`VIOLET_FEATURE_ABSEIL`), this wraps `absl::Mutex`
/// and gains access to Abseil's efficient condition-based waiting via `Await` and
/// `LockUntil`. Otherwise, it falls back to `std::mutex` with a
/// `std::condition_variable` for equivalent functionality.
///
/// ## Example
/// ```cpp
/// #include <violet/Experimental/Mutex.h>
///
/// using violet::experimental::Mutex;
/// using violet::experimental::MutexLock;
///
/// Mutex mux;
///
/// // manual lock/unlock
/// mux.Lock();
/// /* do some computation here */
/// mux.Unlock();
///
/// // RAII via MutexLock
/// {
///     MutexLock lock(mux);
///     /* access shared data here */
/// }
/// /* lock is dropped */
///
/// // Wait for a condition while holding the lock
/// mux.Lock();
/// mux.Await([&] -> bool { return queue.size() > 0; });
/// /* condition was reached and returned `true`, lock is still held though */
/// mux.Unlock();
/// ```
struct VIOLET_API VIOLET_LOCKABLE NOELDOC_EXPERIMENTAL_SINCE("26.06.05") Mutex final {
    VIOLET_DISALLOW_COPY_AND_MOVE(Mutex);
    VIOLET_IMPLICIT Mutex() = default;
    ~Mutex() = default;

    /// Acquires the mutex, blocking the current thread until it is available.
    void Lock() VIOLET_EXCLUSIVE_LOCK_FUNCTION();

    /// Releases the mutex.
    ///
    /// The caller must hold the lock when calling this method.
    void Unlock() VIOLET_UNLOCK_FUNCTION();

    /// Attempts to acquire the mutex without blocking. If the acquision was successful,
    /// **true** is returned, otherwise `false`.
    bool TryLock() VIOLET_EXCLUSIVE_TRYLOCK_FUNCTION(true);

    /// Implemented for parity of C++'s [`BasicLockable`] named requirement.
    ///
    /// [`BasicLockable`]: https://en.cppreference.com/cpp/named_req/BasicLockable
    void lock() VIOLET_EXCLUSIVE_LOCK_FUNCTION()
    {
        this->Lock();
    }

    /// Implemented for parity of C++'s [`BasicLockable`] named requirement.
    ///
    /// [`BasicLockable`]: https://en.cppreference.com/cpp/named_req/BasicLockable
    void unlock() VIOLET_UNLOCK_FUNCTION()
    {
        this->Unlock();
    }

    /// Implemented for C++'s [`Lockable`] named requirement.
    ///
    /// [`Lockable`]: https://en.cppreference.com/cpp/named_req/Lockable
    bool try_lock() VIOLET_EXCLUSIVE_TRYLOCK_FUNCTION(true)
    {
        return this->TryLock();
    }

    /// Blocks until `predicate` returns `true`, keeping the lock held throughout.
    ///
    /// The caller must already hold the lock. The mutex may be temporarily released
    /// internally to allow other threads to make progress, but it is guaranteed to be
    /// held when this method returns and when `predicate` is evaluated.
    ///
    /// @param predicate callable returning `bool` that describes the condition to wait for.
    template<typename F>
    void Await(F&& predicate) VIOLET_EXCLUSIVE_LOCKS_REQUIRED(this);

    template<typename F>
    NOELDOC_SINCE("26.11")
    bool AwaitUntil(F&& predicate, chrono::Instant deadline) VIOLET_EXCLUSIVE_LOCKS_REQUIRED(this);

    /// Acquires the mutex, then blocks until `predicate` returns `true`.
    ///
    /// This is equivalent to calling `Lock()` followed by `Await(predicate)`, but may
    /// be implemented more efficiently.
    ///
    /// @param predicate callable returning `bool` that describes the condition to wait for.
    template<typename F>
    void LockUntil(F&& predicate) VIOLET_NO_THREAD_SAFETY_ANALYSIS;

    template<typename F>
    NOELDOC_SINCE("26.11")
    bool LockUntil(F&& predicate, chrono::Instant deadline) VIOLET_NO_THREAD_SAFETY_ANALYSIS;

private:
    friend struct Condvar;

#if defined(VIOLET_FEATURE_ABSEIL) && VIOLET_FEATURE_ABSEIL
    absl::Mutex n_mux;
#else
    std::mutex n_mux;
    std::condition_variable n_cv;
    std::atomic<Int32> n_waiters = 0;
#endif
};

/// An RAII guard that holds a [`Mutex`] for the duration of its lifetime.
///
/// The lock is acquired when `MutexLock` is constructed and released when it is
/// destroyed. This ensures the mutex is always released, even if the scope exits
/// via an early return or exception (if enabled).
///
/// ## When to use
/// This is the default choice for holding a [`Mutex`] for a whole scope. It is not a
/// template, it cannot be moved, and Clang's thread-safety analysis sees exactly which
/// [`Mutex`] it holds.
///
/// * The lockable isn't a [`Mutex`] (for example [`RecursiveMutex`]), or the lock is
///   already held: use [`LockGuard`].
/// * You need to defer, try, release early, or move ownership: use [`UniqueLock`].
struct VIOLET_API VIOLET_SCOPED_LOCKABLE NOELDOC_EXPERIMENTAL_SINCE("26.06.05") MutexLock final {
    VIOLET_DISALLOW_COPY_AND_MOVE(MutexLock);

    /// Releases the held mutex.
    ~MutexLock() VIOLET_UNLOCK_FUNCTION();

    /// Constructs a `MutexLock` that acquires `mux`.
    /// @param mux mutex to acquire and hold.
    VIOLET_EXPLICIT MutexLock(Mutex& mux) VIOLET_EXCLUSIVE_LOCK_FUNCTION(mux);

private:
    Mutex& n_mux;
};

/// A condition variable for coordinating threads waiting on a [`Mutex`].
///
/// `Condvar` allows threads to block until a particular condition becomes true.
/// It is always used in conjunction with a [`Mutex`], the caller must hold the
/// lock before calling [`Wait`] or [`WaitWithTimeout`], and the lock is
/// re-acquired before those methods return.
///
/// ## Example
/// ```cpp
/// #include <violet/Experimental/Mutex.h>
///
/// using violet::experimental::Mutex;
/// using violet::experimental::Condvar;
///
/// Mutex mux;
/// Condvar cv;
/// bool ready = false;
///
/// // waiting thread:
/// mux.Lock();
/// while (!ready) {
///     cv.Wait(&mux);
/// }
///
/// /* proceed with shared data */
/// mux.Unlock();
///
/// // Signalling thread:
/// mux.Lock();
/// ready = true;
///
/// mux.Unlock();
/// cv.Signal();
/// ```
struct VIOLET_API NOELDOC_EXPERIMENTAL_SINCE("26.06.05") Condvar final {
    VIOLET_DISALLOW_COPY_AND_MOVE(Condvar);
    VIOLET_IMPLICIT Condvar() = default;
    ~Condvar() = default;

    /// Blocks the current thread until the condition variable is signalled.
    ///
    /// The caller must hold `mux`. The mutex is released while waiting and
    /// re-acquired before this method returns.
    ///
    /// @param mux mutex that guards the shared state.
    void Wait(Mutex* mux) VIOLET_EXCLUSIVE_LOCKS_REQUIRED(mux);

    /// Blocks until the condition variable is signalled or the timeout expires.
    /// Returns **true** if the condition variable was signalled before the timeout expired,
    /// otherwise **false** if the wait timed out.
    ///
    /// @param mux     mutex that guards the shared state.
    /// @param timeout maximum duration to wait as [`std::chrono::nanoseconds`]
    bool WaitWithTimeout(Mutex* mux, std::chrono::nanoseconds timeout) VIOLET_EXCLUSIVE_LOCKS_REQUIRED(mux);

    /// Blocks until the condition variable is signalled or the timeout expires.
    /// Returns **true** if the condition variable was signalled before the timeout expired,
    /// otherwise **false** if the wait timed out.
    ///
    /// @param mux     mutex that guards the shared state.
    /// @param timeout maximum duration to wait as [`violet::experimental::time::Duration`]
    bool WaitWithTimeout(Mutex* mux, chrono::Duration dur) VIOLET_EXCLUSIVE_LOCKS_REQUIRED(mux);

    /// Blocks until the condition variable is signalled or the timeout expires.
    /// Returns **true** if the condition variable was signalled before the timeout expired,
    /// otherwise **false** if the wait timed out.
    ///
    /// This is a convenience overload that accepts any `std::chrono::duration` and
    /// converts it to nanoseconds internally.
    ///
    /// @param mux     mutex that guards the shared state.
    /// @param timeout maximum duration to wait as [`std::chrono::nanoseconds`]
    template<typename Rep, typename Period>
    bool WaitWithTimeout(Mutex* mux, std::chrono::duration<Rep, Period> dur) VIOLET_EXCLUSIVE_LOCKS_REQUIRED(mux)
    {
        return this->WaitWithTimeout(mux, std::chrono::duration_cast<std::chrono::nanoseconds>(dur));
    }

#if defined(VIOLET_FEATURE_ABSEIL) && VIOLET_FEATURE_ABSEIL
    /// Blocks until the condition variable is signalled or the timeout expires.
    /// Returns **true** if the condition variable was signalled before the timeout expired,
    /// otherwise **false** if the wait timed out.
    ///
    /// This is a convenience overload that accepts any [`absl::Duration`] and
    /// converts it to [`std::chrono::nanoseconds`]
    ///
    /// @param mux     mutex that guards the shared state.
    /// @param timeout maximum duration to wait as [`std::chrono::nanoseconds`]
    bool WaitWithTimeout(Mutex* mux, absl::Duration dur) VIOLET_EXCLUSIVE_LOCKS_REQUIRED(mux);
#endif

    /// Blocks until the condition variable is signalled or `deadline` is reached.
    /// Returns **true** if `deadline` passed without a signal, otherwise **false**.
    ///
    /// @param mux      mutex that guards the shared state.
    /// @param deadline monotonic point in time to stop waiting at.
    NOELDOC_SINCE("26.11")
    bool WaitUntil(Mutex* mux, chrono::Instant deadline) VIOLET_EXCLUSIVE_LOCKS_REQUIRED(mux);

    /// Blocks until `predicate` returns **true** or `deadline` is reached.
    ///
    /// The caller must hold `mux`. `predicate` is always evaluated with `mux` held,
    /// and is checked once more after the deadline expires, so a signal racing the
    /// timeout is not lost.
    ///
    /// @param mux       mutex that guards the shared state.
    /// @param predicate callable returning `bool` that describes the condition to wait for.
    /// @param deadline  monotonic point in time to stop waiting at.
    /// @return the final result of `predicate`.
    ///
    /// ## Example
    /// ```cpp
    /// mux.Lock();
    /// const bool ready = cv.WaitUntil(&mux, [&] -> bool { return !queue.empty(); },
    ///     chrono::Instant::Now() + chrono::Duration::Seconds(5));
    /// mux.Unlock();
    /// ```
    template<typename F>
    NOELDOC_SINCE("26.11")
    // `predicate` is invoked repeatedly, so it is never forwarded.
    // NOLINTNEXTLINE(cppcoreguidelines-missing-std-forward)
    bool WaitUntil(Mutex* mux, F&& predicate, chrono::Instant deadline) VIOLET_EXCLUSIVE_LOCKS_REQUIRED(mux)
    {
        while (!std::invoke(predicate)) {
            if (this->WaitUntil(mux, deadline)) {
                return std::invoke(predicate);
            }
        }

        return true;
    }

    /// Blocks until `predicate` returns **true**.
    ///
    /// The caller must hold `mux`. `predicate` is always evaluated with `mux` held,
    /// and spurious wakeups are handled by re-checking it.
    ///
    /// @param mux       mutex that guards the shared state.
    /// @param predicate callable returning `bool` that describes the condition to wait for.
    ///
    /// ## Example
    /// ```cpp
    /// mux.Lock();
    /// cv.WaitUntil(&mux, [&] -> bool { return !queue.empty(); });
    /// /* queue is non-empty and the lock is still held */
    /// mux.Unlock();
    /// ```
    template<typename F>
        requires std::predicate<F&>
    NOELDOC_SINCE("26.11")
    // `predicate` is invoked repeatedly, so it is never forwarded.
    // NOLINTNEXTLINE(cppcoreguidelines-missing-std-forward)
    void WaitUntil(Mutex* mux, F&& predicate) VIOLET_EXCLUSIVE_LOCKS_REQUIRED(mux)
    {
        while (!std::invoke(predicate)) {
            this->Wait(mux);
        }
    }

    /// Wakes one thread waiting on this condition variable.
    void Signal();

    /// Wakes all threads waiting on this condition variable.
    void SignalAll();

private:
#if defined(VIOLET_FEATURE_ABSEIL) && VIOLET_FEATURE_ABSEIL
    absl::CondVar n_cv;
#else
    std::condition_variable n_cv;
#endif
};

/// A re-entrant mutual exclusion primitive: the thread that holds the lock can acquire it
/// again without deadlocking itself.
///
/// `RecursiveMutex` is built on [`Mutex`]. It records which thread owns the lock and how
/// many times that thread has acquired it. If the owning thread calls [`Lock`] or
/// [`TryLock`] again, the count goes up and the call returns right away. The underlying
/// [`Mutex`] is released only when [`Unlock`] has been called once for every successful
/// acquisition. Other threads block (or fail, with [`TryLock`]) as they would with a plain
/// [`Mutex`].
///
/// Like [`Mutex`], it meets C++'s [`Lockable`] named requirement, so it works with
/// [`std::lock_guard`], [`std::unique_lock`], and [`std::scoped_lock`].
///
/// ## Remarks
/// * Prefer [`Mutex`] when you can. A recursive lock is mostly useful when a callback or
///   a public method can re-enter code that already holds the lock. It usually means
///   locking happens at the wrong layer.
/// * [`MutexLock`] and [`Condvar`] only accept a [`Mutex`], and `RecursiveMutex` has no
///   `Await`. Use [`std::lock_guard`] or [`std::unique_lock`] for RAII instead.
/// * Clang's thread-safety analysis does not model re-entrance. Acquiring the lock twice
///   in the same function is reported as "acquiring mutex that is already held". Annotate
///   such call sites with `VIOLET_NO_THREAD_SAFETY_ANALYSIS`.
/// * Debug builds assert if the mutex is destroyed while it is held, or if a thread
///   unlocks it without owning it.
///
/// [`Lockable`]: https://en.cppreference.com/cpp/named_req/Lockable
///
/// ## Example
/// ```cpp
/// #include <violet/Experimental/Mutex.h>
///
/// #include <mutex>
///
/// using violet::experimental::RecursiveMutex;
///
/// RecursiveMutex mux;
///
/// void Inner()
/// {
///     std::lock_guard lock(mux); // already held by this thread; depth = 2
///     /* access shared data here */
/// }
///
/// void Outer()
/// {
///     std::lock_guard lock(mux); // depth = 1
///     Inner();
/// } // depth = 0, the underlying mutex is released
/// ```
struct VIOLET_API VIOLET_LOCKABLE NOELDOC_EXPERIMENTAL_SINCE("current") RecursiveMutex final {
    VIOLET_DISALLOW_COPY_AND_MOVE(RecursiveMutex);
    VIOLET_IMPLICIT RecursiveMutex() = default;

    ~RecursiveMutex()
    {
        VIOLET_DEBUG_ASSERT(
            this->n_owner.load(std::memory_order_relaxed) == 0, "recursive mutex dtor called while locked");
    }

    /// Acquires the mutex, blocking the current thread until it is available.
    ///
    /// If the current thread already holds the lock, this increases the depth and
    /// returns right away. Each call must be matched by one [`Unlock`].
    void Lock() VIOLET_EXCLUSIVE_LOCK_FUNCTION()
    {
        const auto self = currentThreadToken();
        if (this->n_owner.load(std::memory_order_relaxed) == self) {
            this->n_depth++;
            return;
        }

        this->n_mux.Lock();
        this->n_owner.store(self, std::memory_order_relaxed);
        this->n_depth = 1;
    }

    /// Attempts to acquire the mutex without blocking. Returns **true** if the lock was
    /// acquired, otherwise **false**.
    ///
    /// This always succeeds if the current thread already holds the lock. A successful
    /// call must be matched by one [`Unlock`].
    bool TryLock() VIOLET_EXCLUSIVE_TRYLOCK_FUNCTION(true)
    {
        const auto self = currentThreadToken();
        if (this->n_owner.load(std::memory_order_relaxed) == self) {
            this->n_depth++;
            return true;
        }

        if (!this->n_mux.TryLock()) {
            return false;
        }

        this->n_owner.store(self, std::memory_order_relaxed);
        this->n_depth = 1;

        return true;
    }

    /// Releases one level of ownership of the mutex.
    ///
    /// The calling thread must hold the lock. The underlying [`Mutex`] is released only
    /// when the depth reaches zero, which makes the lock available to other threads.
    void Unlock() VIOLET_UNLOCK_FUNCTION()
    {
        VIOLET_DEBUG_ASSERT(this->n_owner.load(std::memory_order_relaxed) == currentThreadToken(),
            "recursive mutex unlocked by a thread that doesn't own it");

        if (--this->n_depth == 0) {
            this->n_owner.store(0, std::memory_order_relaxed);
            this->n_mux.Unlock();
        }
    }

    /// Implemented for parity of C++'s [`BasicLockable`] named requirement.
    ///
    /// [`BasicLockable`]: https://en.cppreference.com/cpp/named_req/BasicLockable
    void lock() VIOLET_EXCLUSIVE_LOCK_FUNCTION()
    {
        this->Lock();
    }

    /// Implemented for parity of C++'s [`BasicLockable`] named requirement.
    ///
    /// [`BasicLockable`]: https://en.cppreference.com/cpp/named_req/BasicLockable
    void unlock() VIOLET_UNLOCK_FUNCTION()
    {
        this->Unlock();
    }

    /// Implemented for C++'s [`Lockable`] named requirement.
    ///
    /// [`Lockable`]: https://en.cppreference.com/cpp/named_req/Lockable
    bool try_lock() VIOLET_EXCLUSIVE_TRYLOCK_FUNCTION(true)
    {
        return this->TryLock();
    }

private:
    static auto currentThreadToken() noexcept -> std::uintptr_t
    {
        static thread_local char token{};
        return reinterpret_cast<std::uintptr_t>(std::addressof(token));
    }

    Mutex n_mux;
    std::atomic<std::uintptr_t> n_owner{0};
    UInt32 n_depth VIOLET_GUARDED_BY(this->n_mux) = 0;
};

struct VIOLET_API VIOLET_LOCKABLE NOELDOC_EXPERIMENTAL_SINCE("current") SharedMutex final {
    VIOLET_DISALLOW_COPY_AND_MOVE(SharedMutex);
    VIOLET_IMPLICIT SharedMutex() = default;
    ~SharedMutex() = default;

    void Lock() VIOLET_EXCLUSIVE_LOCK_FUNCTION();
    void Unlock() VIOLET_UNLOCK_FUNCTION();
    bool TryLock() VIOLET_EXCLUSIVE_TRYLOCK_FUNCTION(true);

    void LockShared() VIOLET_SHARED_LOCK_FUNCTION();
    void UnlockShared() VIOLET_UNLOCK_FUNCTION();
    bool TryLockShared() VIOLET_SHARED_TRYLOCK_FUNCTION(true);

    void lock() VIOLET_EXCLUSIVE_LOCK_FUNCTION()
    {
        this->Lock();
    }

    void unlock() VIOLET_UNLOCK_FUNCTION()
    {
        this->Unlock();
    }

    bool try_lock() VIOLET_EXCLUSIVE_TRYLOCK_FUNCTION(true)
    {
        return this->TryLock();
    }

    void lock_shared() VIOLET_SHARED_LOCK_FUNCTION()
    {
        this->LockShared();
    }

    void unlock_shared() VIOLET_UNLOCK_FUNCTION()
    {
        this->UnlockShared();
    }

    bool try_lock_shared() VIOLET_SHARED_TRYLOCK_FUNCTION(true)
    {
        return this->TryLockShared();
    }

private:
#if defined(VIOLET_FEATURE_ABSEIL) && VIOLET_FEATURE_ABSEIL
    absl::Mutex n_mux;
#else
    std::shared_mutex n_mux;
#endif
};

/// An RAII guard that holds any [`BasicLockable`] for the duration of its lifetime.
///
/// `LockGuard` is the generic form of [`MutexLock`]. It acquires the lock on
/// construction and releases it on destruction. It cannot be copied or moved, and it
/// cannot be released early.
///
/// ## When to use
/// * You want a scope-bound lock on something that isn't a [`Mutex`], such as
///   [`RecursiveMutex`] or your own type that provides `Lock()` and `Unlock()`.
/// * The lock is already held and you want it released at scope exit. Pass
///   [`adopt_lock`].
///
/// For a plain [`Mutex`], prefer [`MutexLock`]. If you need to unlock before the scope
/// ends, relock, try-lock, or move the lock somewhere else, use [`UniqueLock`].
///
/// ## Example
/// ```cpp
/// #include <violet/Experimental/Mutex.h>
///
/// using violet::experimental::LockGuard;
/// using violet::experimental::RecursiveMutex;
///
/// RecursiveMutex mux;
/// {
///     LockGuard guard(mux);
///     /* access shared data here */
/// }
/// /* lock is released */
/// ```
///
/// @tparam Lock type that satisfies [`BasicLockable`].
template<BasicLockable Lock>
struct VIOLET_SCOPED_LOCKABLE NOELDOC_EXPERIMENTAL_SINCE("current") LockGuard final {
    VIOLET_DISALLOW_COPY_AND_MOVE(LockGuard);

    /// Constructs a `LockGuard` that acquires `lock`, blocking until it is available.
    /// @param lock lockable to acquire and hold.
    VIOLET_EXPLICIT LockGuard(Lock& lock) VIOLET_EXCLUSIVE_LOCK_FUNCTION(lock)
        : n_lock(lock)
    {
        this->n_lock.Lock();
    }

    /// Constructs a `LockGuard` that takes over `lock`, which the calling thread must
    /// already hold. `lock` is not acquired again.
    ///
    /// @param lock lockable already held by the current thread.
    VIOLET_EXPLICIT LockGuard(Lock& lock, mutex::adopt_lock_t) VIOLET_EXCLUSIVE_LOCKS_REQUIRED(lock)
        : n_lock(lock)
    {
    }

    /// Releases the held lock.
    ~LockGuard() VIOLET_UNLOCK_FUNCTION()
    {
        this->n_lock.Unlock();
    }

private:
    Lock& n_lock;
};

/// A movable lock wrapper that may or may not own a [`BasicLockable`].
///
/// `UniqueLock` holds a pointer to a lockable and a flag saying whether it currently
/// owns the lock. If it owns the lock when it is destroyed, it releases it. Unlike
/// [`LockGuard`], it can be locked and unlocked repeatedly during its lifetime, it can
/// be constructed without locking, and ownership can be moved to another `UniqueLock`.
///
/// ## When to use
/// * You need to unlock before the scope ends, for example to drop the lock before a
///   slow call, and possibly relock afterwards.
/// * You want to bind the lock now and acquire it later ([`defer_lock`]), or try
///   without blocking ([`try_to_lock`]).
/// * Ownership of the lock has to leave the current scope, for example a function
///   that returns a held lock.
///
/// If you just hold a lock for one scope, [`MutexLock`] or [`LockGuard`] is simpler and
/// costs nothing beyond the reference.
///
/// ## Example
/// ```cpp
/// #include <violet/Experimental/Mutex.h>
///
/// using violet::experimental::Mutex;
/// using violet::experimental::UniqueLock;
///
/// Mutex mux;
///
/// UniqueLock lock(mux);
/// auto job = queue.Pop();
/// lock.Unlock(); // don't hold the lock while running the job
///
/// job.Run();
///
/// lock.Lock();
/// queue.MarkDone(job);
/// /* lock is released when `lock` goes out of scope */
/// ```
///
/// @tparam L type that satisfies [`BasicLockable`]. [`TryLock`] and the [`try_to_lock`]
///           constructor also require [`Lockable`].
template<BasicLockable L>
struct VIOLET_SCOPED_LOCKABLE NOELDOC_EXPERIMENTAL_SINCE("current") UniqueLock final {
    VIOLET_DISALLOW_COPY(UniqueLock);

    VIOLET_IMPLICIT UniqueLock() noexcept = default;
    VIOLET_EXPLICIT UniqueLock(L& lock) VIOLET_EXCLUSIVE_LOCK_FUNCTION(lock)
        : n_lock(std::addressof(lock))
        , n_owns(true)
    {
        lock.Lock();
    }

    VIOLET_IMPLICIT UniqueLock(L& lock, mutex::defer_lock_t) noexcept VIOLET_LOCKS_EXCLUDED(lock)
        : n_lock(std::addressof(lock))
    {
    }

    VIOLET_IMPLICIT UniqueLock(L& lock, mutex::adopt_lock_t) noexcept VIOLET_EXCLUSIVE_LOCKS_REQUIRED(lock)
        : n_lock(std::addressof(lock))
        , n_owns(true)
    {
    }

    VIOLET_IMPLICIT UniqueLock(L& lock, mutex::try_to_lock_t)
        requires(Lockable<L>)
    VIOLET_NO_THREAD_SAFETY_ANALYSIS: n_lock(std::addressof(lock)), n_owns(lock.TryLock())
    {
    }

    VIOLET_IMPLICIT UniqueLock(UniqueLock&& other) noexcept
        : n_lock(std::exchange(other.n_lock, nullptr))
        , n_owns(std::exchange(other.n_owns, false))
    {
    }

    UniqueLock& operator=(UniqueLock&& other) noexcept VIOLET_NO_THREAD_SAFETY_ANALYSIS
    {
        if (this != &other) {
            if (this->n_owns) {
                this->n_lock->Unlock();
            }

            this->n_lock = std::exchange(other.n_lock, nullptr);
            this->n_owns = std::exchange(other.n_owns, false);
        }

        return *this;
    }

    ~UniqueLock() VIOLET_UNLOCK_FUNCTION()
    {
        if (this->n_owns) {
            this->n_lock->Unlock();
        }
    }

    /// Acquires the attached lockable, blocking until it is available.
    /// A lockable must be attached and not already owned. Debug builds assert both.
    void Lock() VIOLET_EXCLUSIVE_LOCK_FUNCTION()
    {
        VIOLET_DEBUG_ASSERT(
            this->n_lock != nullptr && !this->n_owns, "`UniqueLock::Lock`: no lock acquired, or already held");

        this->n_lock->Lock();
        this->n_owns = true;
    }

    /// Releases the attached lockable. The lock must be owned. Debug builds assert this.
    void Unlock() VIOLET_UNLOCK_FUNCTION()
    {
        VIOLET_DEBUG_ASSERT(this->n_owns, "UniqueLock::Unlock: not held");

        this->n_lock->Unlock();
        this->n_owns = false;
    }

    /// Attempts to acquire the attached lockable without blocking. Returns **true** if
    /// the lock was acquired, otherwise **false**.
    ///
    /// A lockable must be attached and not already owned. Debug builds assert both.
    bool TryLock()
        requires Lockable<L>
    VIOLET_EXCLUSIVE_TRYLOCK_FUNCTION(true)
    {
        VIOLET_DEBUG_ASSERT(
            this->n_lock != nullptr && !this->n_owns, "`UniqueLock::TryLock`: no lock acquired, or already held");

        return this->n_owns = this->n_lock->TryLock();
    }

    /// Detaches the lockable **without unlocking it** and returns it. The caller becomes
    /// responsible for unlocking it if it was owned.
    ///
    /// @return the previously attached lockable, or `nullptr` if none was attached.
    [[nodiscard]]
    auto Release() noexcept -> L*
    {
        this->n_owns = false;
        return std::exchange(this->n_lock, nullptr);
    }

    /// Returns **true** if this `UniqueLock` currently owns the lock.
    [[nodiscard]]
    auto OwnsLock() const noexcept -> bool
    {
        return this->n_owns;
    }

    /// Returns the attached lockable, or `nullptr` if none is attached. Ownership is
    /// not changed.
    [[nodiscard]]
    auto Lockable() const noexcept -> L*
    {
        return this->n_lock;
    }

    /// Implemented for parity of C++'s [`BasicLockable`] named requirement.
    ///
    /// [`BasicLockable`]: https://en.cppreference.com/cpp/named_req/BasicLockable
    void lock() VIOLET_EXCLUSIVE_LOCK_FUNCTION()
    {
        this->Lock();
    }

    /// Implemented for parity of C++'s [`BasicLockable`] named requirement.
    ///
    /// [`BasicLockable`]: https://en.cppreference.com/cpp/named_req/BasicLockable
    void unlock() VIOLET_UNLOCK_FUNCTION()
    {
        this->Unlock();
    }

    VIOLET_EXPLICIT operator bool() const noexcept
    {
        return this->OwnsLock();
    }

private:
    L* n_lock = nullptr;
    bool n_owns = false;
};

/// A movable lock wrapper that may or may not hold shared ownership of a [`SharedLockable`].
///
/// `SharedLockGuard` is the shared (reader) counterpart of [`UniqueLock`]. It holds a pointer to a
/// lockable and a flag saying whether it currently holds shared ownership. If it does when it is
/// destroyed, it releases that ownership with `SharedUnlock()`. Any number of `SharedLockGuard`s
/// can hold the same lockable at once, but they all exclude an exclusive holder such as a
/// [`UniqueLock`] or [`LockGuard`].
///
/// All of its operations (`Lock`, `Unlock`, `TryLock`, and the `lock`/`unlock`/`try_lock` shims)
/// act on **shared** ownership, so it can be passed anywhere a standard `Lockable` is expected,
/// and the caller gets a reader lock.
///
/// ## When to use
/// * Many threads read data that is written rarely, and readers shouldn't block each other.
/// * You need to drop the read lock before the scope ends, bind it now and acquire it later
///   ([`defer_lock`]), try without blocking ([`try_to_lock`]), or take over a shared lock that
///   is already held ([`adopt_lock`]).
/// * Ownership of the read lock has to leave the current scope.
///
/// For writers, use [`UniqueLock`] or [`LockGuard`] on the same lockable.
///
/// ## Remarks
/// A `SharedLockGuard` can't upgrade to exclusive ownership. Release it first, then acquire an
/// exclusive lock. Otherwise the thread deadlocks against itself.
///
/// ## Example
/// ```cpp
/// #include <violet/Experimental/Mutex.h>
///
/// using violet::experimental::SharedLockGuard;
/// using violet::experimental::SharedMutex;
/// using violet::experimental::UniqueLock;
///
/// SharedMutex mux;
/// int value = 0;
///
/// // writer
/// {
///     UniqueLock writer(mux);
///     value = 42;
/// }
///
/// // readers: several of these can run at the same time
/// {
///     SharedLockGuard reader(mux);
///     VIOLET_ASSERT(value == 42, "should observe the writer's update");
/// }
///
/// // non-blocking attempt
/// SharedLockGuard reader(mux, violet::experimental::try_to_lock);
/// if (reader.OwnsLock()) {
///     /* got shared ownership without blocking */
/// }
/// ```
///
/// @tparam L type that satisfies [`SharedLockable`].
template<SharedLockable L>
struct VIOLET_SCOPED_LOCKABLE NOELDOC_EXPERIMENTAL_SINCE("current") SharedLockGuard final {
    VIOLET_DISALLOW_COPY(SharedLockGuard);

    /// Constructs a `SharedLockGuard` with no lockable attached. [`Lock`], [`Unlock`], and
    /// [`TryLock`] must not be called until one is moved in.
    VIOLET_IMPLICIT SharedLockGuard() noexcept = default;

    /// Constructs a `SharedLockGuard` that acquires shared ownership of `lock`, blocking until it
    /// is available.
    ///
    /// @param lock lockable to acquire shared ownership of.
    VIOLET_EXPLICIT SharedLockGuard(L& lock) VIOLET_SHARED_LOCK_FUNCTION(lock)
        : n_lock(std::addressof(lock))
        , n_owns(true)
    {
        lock.SharedLock();
    }

    /// Constructs a `SharedLockGuard` that attaches `lock` without acquiring it. Call [`Lock`] or
    /// [`TryLock`] later to acquire shared ownership.
    ///
    /// @param lock lockable to attach; must not be held by the current thread.
    VIOLET_IMPLICIT SharedLockGuard(L& lock, mutex::defer_lock_t) noexcept VIOLET_LOCKS_EXCLUDED(lock)
        : n_lock(std::addressof(lock))
    {
    }

    /// Constructs a `SharedLockGuard` that takes over shared ownership of `lock`, which the calling
    /// thread must already hold through `SharedLock()`. `lock` is not acquired again.
    ///
    /// @param lock lockable already held in shared mode by the current thread.
    VIOLET_IMPLICIT SharedLockGuard(L& lock, mutex::adopt_lock_t) noexcept VIOLET_SHARED_LOCKS_REQUIRED(lock)
        : n_lock(std::addressof(lock))
        , n_owns(true)
    {
    }

    /// Constructs a `SharedLockGuard` that tries to acquire shared ownership of `lock` without
    /// blocking. Check [`OwnsLock`] to see whether it succeeded.
    ///
    /// @param lock lockable to try to acquire shared ownership of.
    VIOLET_IMPLICIT SharedLockGuard(L& lock, mutex::try_to_lock_t) VIOLET_NO_THREAD_SAFETY_ANALYSIS
        : n_lock(std::addressof(lock)),
          n_owns(lock.SharedTryLock())
    {
    }

    /// Moves the attached lockable and its ownership out of `other`, leaving `other` with no
    /// lockable attached.
    VIOLET_IMPLICIT SharedLockGuard(SharedLockGuard&& other) noexcept
        : n_lock(std::exchange(other.n_lock, nullptr))
        , n_owns(std::exchange(other.n_owns, false))
    {
    }

    /// Releases shared ownership of the current lockable if held, then moves the attached lockable
    /// and its ownership out of `other`.
    SharedLockGuard& operator=(SharedLockGuard&& other) noexcept VIOLET_NO_THREAD_SAFETY_ANALYSIS
    {
        if (this != &other) {
            if (this->n_owns) {
                this->n_lock->SharedUnlock();
            }

            this->n_lock = std::exchange(other.n_lock, nullptr);
            this->n_owns = std::exchange(other.n_owns, false);
        }

        return *this;
    }

    /// Releases shared ownership of the attached lockable if it is held.
    ~SharedLockGuard() VIOLET_UNLOCK_FUNCTION()
    {
        if (this->n_owns) {
            this->n_lock->SharedUnlock();
        }
    }

    /// Acquires shared ownership of the attached lockable, blocking until it is available.
    /// A lockable must be attached and not already owned. Debug builds assert both.
    void Lock() VIOLET_SHARED_LOCK_FUNCTION()
    {
        VIOLET_DEBUG_ASSERT(
            this->n_lock != nullptr && !this->n_owns, "`SharedLock::Lock`: no lock acquired, or already held");

        this->n_lock->SharedLock();
        this->n_owns = true;
    }

    /// Releases shared ownership of the attached lockable. The lock must be owned. Debug builds assert this.
    void Unlock() VIOLET_UNLOCK_FUNCTION()
    {
        VIOLET_DEBUG_ASSERT(this->n_owns, "`SharedLock::Unlock`: not held");

        this->n_lock->SharedUnlock();
        this->n_owns = false;
    }

    /// Attempts to acquire shared ownership of the attached lockable without blocking. Returns
    /// **true** if the lock was acquired, otherwise **false**.
    ///
    /// A lockable must be attached and not already owned. Debug builds assert both.
    bool TryLock() VIOLET_SHARED_TRYLOCK_FUNCTION(true)
    {
        VIOLET_DEBUG_ASSERT(
            this->n_lock != nullptr && !this->n_owns, "`SharedLock::TryLock`: no lock acquired, or already held");

        return this->n_owns = this->n_lock->SharedTryLock();
    }

    /// Detaches the lockable **without unlocking it** and returns it. The caller becomes
    /// responsible for releasing shared ownership if it was owned.
    ///
    /// @return the previously attached lockable, or `nullptr` if none was attached.
    [[nodiscard]]
    auto Release() noexcept -> L*
    {
        this->n_owns = false;
        return std::exchange(this->n_lock, nullptr);
    }

    /// Returns **true** if this `SharedLock` currently holds shared ownership.
    [[nodiscard]]
    auto OwnsLock() const noexcept -> bool
    {
        return this->n_owns;
    }

    /// Returns the attached lockable, or `nullptr` if none is attached. Ownership is
    /// not changed.
    [[nodiscard]]
    auto Lockable() const noexcept -> L*
    {
        return this->n_lock;
    }

    /// Implemented for parity with [`std::shared_lock`].
    ///
    /// [`std::shared_lock`]: https://en.cppreference.com/cpp/thread/shared_lock
    void lock() VIOLET_SHARED_LOCK_FUNCTION()
    {
        this->Lock();
    }

    /// Implemented for parity with [`std::shared_lock`].
    ///
    /// [`std::shared_lock`]: https://en.cppreference.com/cpp/thread/shared_lock
    void unlock() VIOLET_UNLOCK_FUNCTION()
    {
        this->Unlock();
    }

    /// Implemented for parity with [`std::shared_lock`].
    ///
    /// [`std::shared_lock`]: https://en.cppreference.com/cpp/thread/shared_lock
    bool try_lock() VIOLET_SHARED_TRYLOCK_FUNCTION(true)
    {
        return this->TryLock();
    }

    VIOLET_EXPLICIT operator bool() const noexcept
    {
        return this->OwnsLock();
    }

private:
    L* n_lock = nullptr;
    bool n_owns = false;
};

// NOLINTEND(modernize-use-trailing-return-type)

template<typename F>
inline void Mutex::LockUntil(F&& predicate)
{
    MutexLock lock(*this);
    this->Await(VIOLET_FWD(F, predicate));
}

template<typename F>
inline auto Mutex::LockUntil(F&& predicate, chrono::Instant deadline) -> bool
{
    MutexLock lock(*this);
    return this->AwaitUntil(VIOLET_FWD(F, predicate), deadline);
}

#if defined(VIOLET_FEATURE_ABSEIL) && VIOLET_FEATURE_ABSEIL

namespace mutex_internal {

inline auto ToAbslT(chrono::Instant deadline) noexcept -> absl::Duration
{
    if (deadline == chrono::Instant::Max()) {
        return absl::InfiniteDuration();
    }

    const chrono::Instant now = chrono::Instant::Now();
    return absl::FromChrono(deadline.DurationSince(now).ToStd());
}

} // namespace mutex_internal

template<typename F>
inline void Mutex::Await(F&& predicate)
{
    using predicate_fn = std::remove_reference_t<F>;

    predicate_fn local = VIOLET_FWD(F, predicate);
    this->n_mux.Await(absl::Condition(+[](predicate_fn* pred) -> bool { return std::invoke(*pred); }, &local));
}

template<typename F>
inline auto Mutex::AwaitUntil(F&& predicate, chrono::Instant deadline) -> bool
{
    using predicate_fn = std::remove_reference_t<F>;

    predicate_fn local = VIOLET_FWD(F, predicate);
    return this->n_mux.AwaitWithTimeout(absl::Condition(
                                            +[](predicate_fn* pred) -> bool { return std::invoke(*pred); }, &local),
        mutex_internal::ToAbslT(deadline));
}

#else

template<typename F>
inline void Mutex::Await(F&& predicate)
{
    std::unique_lock<std::mutex> lock(this->n_mux, std::adopt_lock);
    this->n_waiters.fetch_add(1, std::memory_order_release);
    this->n_cv.wait(lock, VIOLET_FWD(F, predicate));
    this->n_waiters.fetch_sub(1, std::memory_order_release);

    // We most-likely adopted an already-locked mutex; the user still owns
    // the lock and is responsible for calling `Unlock()`. Release the unique lock
    // so its destructor doesn't unlock.
    (void)lock.release();
}

template<typename F>
inline auto Mutex::AwaitUntil(F&& predicate, chrono::Instant deadline) -> bool
{
    std::unique_lock<std::mutex> lock(this->n_mux, std::adopt_lock);
    this->n_waiters.fetch_add(1, std::memory_order_relaxed);

    struct Guard {
        std::unique_lock<std::mutex>& Lock;
        std::atomic<Int32>& Waiters;

        ~Guard()
        {
            this->Waiters.fetch_sub(1, std::memory_order_relaxed);
            (void)this->Lock.release();
        }
    } guard{lock, this->n_waiters};

    if (deadline == chrono::Instant::Max()) {
        this->n_cv.wait(lock, VIOLET_FWD(F, predicate));
        return true;
    }

    return this->n_cv.wait_until(lock, deadline.ToStd(), VIOLET_FWD(F, predicate));
}

#endif

} // namespace violet::experimental
