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

#if !defined(VIOLET_FEATURE_ABSEIL)
#error "don't include this when building Violet without Abseil support"
#endif

#include <violet/Experimental/Mutex.h>
#include <violet/Experimental/Time/Duration.h>

namespace violet::experimental {

void Mutex::Lock()
{
    this->n_mux.lock();
}

void Mutex::Unlock()
{
    this->n_mux.unlock();
}

auto Mutex::TryLock() -> bool
{
    return this->n_mux.try_lock();
}

MutexLock::MutexLock(Mutex& mux)
    : n_mux(mux)
{
    this->n_mux.Lock();
}

MutexLock::~MutexLock()
{
    this->n_mux.Unlock();
}

void Condvar::Wait(Mutex* mux)
{
    this->n_cv.Wait(&mux->n_mux);
}

auto Condvar::WaitWithTimeout(Mutex* mux, std::chrono::nanoseconds timeout) -> bool
{
    return this->WaitWithTimeout(mux, absl::FromChrono(timeout));
}

auto Condvar::WaitWithTimeout(Mutex* mux, absl::Duration dur) -> bool
{
    return this->n_cv.WaitWithTimeout(&mux->n_mux, dur);
}

auto Condvar::WaitWithTimeout(Mutex* mux, chrono::Duration dur) -> bool
{
    return this->WaitWithTimeout(mux, dur.ToAbsl());
}

auto Condvar::WaitUntil(Mutex* mux, chrono::Instant deadline) -> bool
{
    return this->n_cv.WaitWithTimeout(&mux->n_mux, violet::experimental::mutex_internal::ToAbslT(deadline));
}

void Condvar::Signal()
{
    this->n_cv.Signal();
}

void Condvar::SignalAll()
{
    this->n_cv.SignalAll();
}

void SharedMutex::Lock()
{
    this->n_mux.lock();
}

void SharedMutex::Unlock()
{
    this->n_mux.unlock();
}

auto SharedMutex::TryLock() -> bool
{
    return this->n_mux.try_lock();
}

void SharedMutex::LockShared()
{
    this->n_mux.lock_shared();
}

void SharedMutex::UnlockShared()
{
    this->n_mux.unlock_shared();
}

auto SharedMutex::TryLockShared() -> bool
{
    return this->n_mux.try_lock_shared();
}

} // namespace violet::experimental
