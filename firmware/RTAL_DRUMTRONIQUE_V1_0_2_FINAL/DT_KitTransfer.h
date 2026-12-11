// SPDX-License-Identifier: GPL-3.0-only
// RealTimeAudioLab DRUMTRONIQUE: single-flight kit mailbox.
#pragma once
#include <stdint.h>
class DTKitTransfer {
 uint32_t state=0, next=0; // token occupies upper 30 bits; low bits = phase
public:
 // Control owner only. Prepare payload BEFORE publishing and enqueueing.
 uint32_t begin(){
   next=(next+4u)&~3u;if(!next)next=4u;
   __atomic_store_n(&state,next|1u,__ATOMIC_RELEASE);return next;
 }
 bool claim(uint32_t token){uint32_t expected=token|1u;return token&&__atomic_compare_exchange_n(&state,&expected,token|2u,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);}
 void finish(uint32_t token){__atomic_store_n(&state,token|3u,__ATOMIC_RELEASE);}
 bool done(uint32_t token)const{return __atomic_load_n(&state,__ATOMIC_ACQUIRE)==(token|3u);}
 // Cancellation succeeds only if the audio owner has not started work.
 bool cancel(uint32_t token){uint32_t expected=token|1u;return __atomic_compare_exchange_n(&state,&expected,0u,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);}
};
