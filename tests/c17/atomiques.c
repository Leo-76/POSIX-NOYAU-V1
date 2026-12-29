/* _Atomic et <stdatomic.h> */
#include <pthread.h>
#include <stdatomic.h>
#include <stddef.h>
#include "verifie.h"
#define N 20000
static _Atomic int a;
static atomic_long b;
static _Atomic(unsigned char) octet;
static _Atomic short court;
static _Atomic double reel;
static atomic_flag verrou = ATOMIC_FLAG_INIT;
static long protege, cases[4];
static long *_Atomic curseur;
static void *travail(void *arg)
{
    (void)arg;
    for (int i = 0; i < N; i++) {
        a++; ++a; a -= 1;
        atomic_fetch_add(&b, 3);
        octet += 1; court++; reel += 0.5;
        while (atomic_flag_test_and_set_explicit(&verrou, memory_order_acquire)) { }
        protege++;
        atomic_flag_clear_explicit(&verrou, memory_order_release);
        int vu = atomic_load(&a);
        (void)vu;
    }
    return 0;
}
int main(void)
{
    pthread_t f[4];
    for (int i = 0; i < 4; i++) pthread_create(&f[i], 0, travail, 0);
    for (int i = 0; i < 4; i++) pthread_join(f[i], 0);
    VERIFIE(a == 4 * N && b == 12 * N && protege == 4 * N);
    VERIFIE(octet == (unsigned char)(4 * N) && court == (short)(4 * N) && reel == 2.0 * N);
    atomic_int x = ATOMIC_VAR_INIT(5);
    VERIFIE(x++ == 5 && x == 6 && ++x == 7 && x-- == 7 && --x == 5);
    VERIFIE((x += 10) == 15 && (x <<= 1) == 30 && (x /= 4) == 7 && (x = -3) == -3 && x == -3);
    VERIFIE(atomic_exchange(&x, 9) == -3 && atomic_load(&x) == 9);
    int attendu = 1;
    VERIFIE(!atomic_compare_exchange_strong(&x, &attendu, 100) && attendu == 9 && x == 9);
    VERIFIE(atomic_compare_exchange_weak(&x, &attendu, 100) && x == 100);
    atomic_store(&x, 40); atomic_init(&b, 8);
    VERIFIE(atomic_fetch_or(&x, 3) == 40 && atomic_fetch_and(&x, 9) == 43 && atomic_fetch_xor(&x, 1) == 9 && x == 8 && b == 8);
    VERIFIE(atomic_fetch_sub_explicit(&x, 2, memory_order_relaxed) == 8 && x == 6);
    atomic_thread_fence(memory_order_seq_cst); atomic_signal_fence(memory_order_seq_cst);
    curseur = cases;
    VERIFIE(curseur++ == cases && curseur == cases + 1 && atomic_fetch_add(&curseur, 2) == cases + 1 && curseur == cases + 3);
    curseur -= 1; VERIFIE(*curseur == 0 && curseur == cases + 2);
    int plain = 4; __atomic_fetch_add(&plain, 2, __ATOMIC_SEQ_CST); VERIFIE(plain == 6);
    VERIFIE(atomic_is_lock_free(&x) && _Generic(x + 0, int: 1, default: 0) && _Generic(&x, _Atomic int *: 1, int *: 2) == 1);
    return BILAN();
}
