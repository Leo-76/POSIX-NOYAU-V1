/* operations atomiques, sur les primitives du compilateur ; c17 ne les compile pas */
#ifndef STDATOMIC_H
#define STDATOMIC_H
#ifdef __STDC_NO_ATOMICS__
#error "ce compilateur n'a pas les types atomiques"
#endif
#include "libc.h"
typedef enum { memory_order_relaxed = __ATOMIC_RELAXED, memory_order_consume = __ATOMIC_CONSUME, memory_order_acquire = __ATOMIC_ACQUIRE,
    memory_order_release = __ATOMIC_RELEASE, memory_order_acq_rel = __ATOMIC_ACQ_REL, memory_order_seq_cst = __ATOMIC_SEQ_CST } memory_order;
typedef _Atomic _Bool atomic_bool;
typedef _Atomic char atomic_char;
typedef _Atomic signed char atomic_schar;
typedef _Atomic unsigned char atomic_uchar;
typedef _Atomic short atomic_short;
typedef _Atomic unsigned short atomic_ushort;
typedef _Atomic int atomic_int;
typedef _Atomic unsigned atomic_uint;
typedef _Atomic long atomic_long;
typedef _Atomic unsigned long atomic_ulong;
typedef _Atomic long long atomic_llong;
typedef _Atomic unsigned long long atomic_ullong;
typedef _Atomic unsigned long atomic_size_t;
typedef _Atomic long atomic_ptrdiff_t, atomic_intptr_t, atomic_intmax_t;
typedef _Atomic unsigned long atomic_uintptr_t, atomic_uintmax_t;
typedef struct { atomic_bool v; } atomic_flag;
#define ATOMIC_FLAG_INIT { 0 }
#define ATOMIC_BOOL_LOCK_FREE 2
#define ATOMIC_CHAR_LOCK_FREE 2
#define ATOMIC_CHAR16_T_LOCK_FREE 2
#define ATOMIC_CHAR32_T_LOCK_FREE 2
#define ATOMIC_WCHAR_T_LOCK_FREE 2
#define ATOMIC_SHORT_LOCK_FREE 2
#define ATOMIC_INT_LOCK_FREE 2
#define ATOMIC_LONG_LOCK_FREE 2
#define ATOMIC_LLONG_LOCK_FREE 2
#define ATOMIC_POINTER_LOCK_FREE 2
#define ATOMIC_VAR_INIT(v) (v)
#define kill_dependency(x) (x)
#define atomic_init(p, v) __c11_ou_gnu_store(p, v, __ATOMIC_RELAXED)
#define __c11_ou_gnu_store(p, v, o) __extension__ ({ __auto_type __p = (p); __typeof__(__atomic_load_n(__p, __ATOMIC_RELAXED)) __v = (v); __atomic_store_n(__p, __v, (o)); })
#define atomic_thread_fence(o) __atomic_thread_fence(o)
#define atomic_signal_fence(o) __atomic_signal_fence(o)
#define atomic_is_lock_free(p) __atomic_is_lock_free(sizeof *(p), (p))
#define atomic_store_explicit(p, v, o) __c11_ou_gnu_store(p, v, o)
#define atomic_store(p, v) atomic_store_explicit(p, v, memory_order_seq_cst)
#define atomic_load_explicit(p, o) __atomic_load_n(p, o)
#define atomic_load(p) __atomic_load_n(p, __ATOMIC_SEQ_CST)
#define atomic_exchange_explicit(p, v, o) __atomic_exchange_n(p, v, o)
#define atomic_exchange(p, v) __atomic_exchange_n(p, v, __ATOMIC_SEQ_CST)
#define atomic_compare_exchange_strong_explicit(p, a, v, s, e) __extension__ ({ __typeof__(__atomic_load_n((p), __ATOMIC_RELAXED)) __w = (v); __atomic_compare_exchange_n((p), (a), __w, 0, (s), (e)); })
#define atomic_compare_exchange_weak_explicit(p, a, v, s, e) atomic_compare_exchange_strong_explicit(p, a, v, s, e)
#define atomic_compare_exchange_strong(p, a, v) atomic_compare_exchange_strong_explicit(p, a, v, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)
#define atomic_compare_exchange_weak(p, a, v) atomic_compare_exchange_strong(p, a, v)
#define atomic_fetch_add_explicit(p, v, o) __atomic_fetch_add(p, v, o)
#define atomic_fetch_sub_explicit(p, v, o) __atomic_fetch_sub(p, v, o)
#define atomic_fetch_or_explicit(p, v, o) __atomic_fetch_or(p, v, o)
#define atomic_fetch_and_explicit(p, v, o) __atomic_fetch_and(p, v, o)
#define atomic_fetch_xor_explicit(p, v, o) __atomic_fetch_xor(p, v, o)
#define atomic_fetch_add(p, v) __atomic_fetch_add(p, v, __ATOMIC_SEQ_CST)
#define atomic_fetch_sub(p, v) __atomic_fetch_sub(p, v, __ATOMIC_SEQ_CST)
#define atomic_fetch_or(p, v) __atomic_fetch_or(p, v, __ATOMIC_SEQ_CST)
#define atomic_fetch_and(p, v) __atomic_fetch_and(p, v, __ATOMIC_SEQ_CST)
#define atomic_fetch_xor(p, v) __atomic_fetch_xor(p, v, __ATOMIC_SEQ_CST)
#ifdef __c17__
/* c17 n'a pas d'expressions-instructions : ses fonctions integrees suffisent */
#undef __c11_ou_gnu_store
#define __c11_ou_gnu_store(p, v, o) __atomic_store_n(p, v, o)
#undef atomic_is_lock_free
#define atomic_is_lock_free(p) (sizeof *(p) <= 8)
#undef atomic_compare_exchange_strong_explicit
#define atomic_compare_exchange_strong_explicit(p, a, v, s, e) __atomic_compare_exchange_n(p, a, v, 0, s, e)
#undef atomic_fetch_add_explicit
#undef atomic_fetch_sub_explicit
#undef atomic_fetch_add
#undef atomic_fetch_sub
#define atomic_fetch_add_explicit(p, v, o) __c11_atomic_fetch_add(p, v, o)
#define atomic_fetch_sub_explicit(p, v, o) __c11_atomic_fetch_sub(p, v, o)
#define atomic_fetch_add(p, v) __c11_atomic_fetch_add(p, v, __ATOMIC_SEQ_CST)
#define atomic_fetch_sub(p, v) __c11_atomic_fetch_sub(p, v, __ATOMIC_SEQ_CST)
#endif
#define atomic_flag_test_and_set_explicit(f, o) __atomic_exchange_n(&(f)->v, 1, o)
#define atomic_flag_test_and_set(f) atomic_flag_test_and_set_explicit(f, __ATOMIC_SEQ_CST)
#define atomic_flag_clear_explicit(f, o) __atomic_store_n(&(f)->v, 0, o)
#define atomic_flag_clear(f) atomic_flag_clear_explicit(f, __ATOMIC_SEQ_CST)
#endif
