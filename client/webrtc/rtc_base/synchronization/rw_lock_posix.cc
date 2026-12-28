/*
 *  Copyright (c) 2012 The WebRTC project authors. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license
 *  that can be found in the LICENSE file in the root of the source
 *  tree. An additional intellectual property rights grant can be found
 *  in the file PATENTS.  All contributing project authors may
 *  be found in the AUTHORS file in the root of the source tree.
 */

#include "stdinc.h"

#include "rtc_base/synchronization/rw_lock_posix.h"

#include <new>

namespace webrtc {

RWLockPosix* RWLockPosix::Create() {
  pthread_rwlock_t* l_lock = new (std::nothrow) pthread_rwlock_t();
  if (!l_lock) {
    return nullptr;
  }
  if (pthread_rwlock_init(l_lock, nullptr) != 0) {
    delete l_lock;
    return nullptr;
  }
  RWLockPosix* l_result = new (std::nothrow) RWLockPosix(l_lock);
  if (!l_result) {
    pthread_rwlock_destroy(l_lock);
    delete l_lock;
  }
  return l_result;
}

RWLockPosix::~RWLockPosix() {
  pthread_rwlock_destroy(m_lock);
  delete m_lock;
}

void RWLockPosix::AcquireLockExclusive() {
  pthread_rwlock_wrlock(m_lock);
}

void RWLockPosix::ReleaseLockExclusive() {
  pthread_rwlock_unlock(m_lock);
}

void RWLockPosix::AcquireLockShared() {
  pthread_rwlock_rdlock(m_lock);
}

void RWLockPosix::ReleaseLockShared() {
  pthread_rwlock_unlock(m_lock);
}

}  // namespace webrtc
