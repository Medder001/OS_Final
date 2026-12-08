#include "ulib.h"

#define A_LIMIT   1000000u   // test every number 2 through A_LIMIT for primality
#define A_ROUNDS  10u        // progress lines printed per A process

typedef struct {
    u32 next;    // next candidate to test
    u32 found;   // primes found so far
} a_work_t;

// Trial division by odd divisors up to sqrt(n). Division-heavy and branchy,
// with a cost that depends on n: a deliberately different profile from A.
static u32 a_is_prime(u32 n) {
    if (n < 2u) return 0;
    if (n < 4u) return 1;            // 2 and 3
    if ((n & 1u) == 0u) return 0;    // even numbers above 2

    for (u32 d = 3u; d * d <= n; d += 2u) {
        if (n % d == 0u) return 0;
    }
    return 1;
}

// Test every candidate up to and including `end`, updating the shared state.
static void a_do_round(a_work_t *w, u32 end) {
    while (w->next <= end) {
        w->found += a_is_prime(w->next);
        w->next += 1u;
    }
}

// Build and print one line, e.g. "[PID 2] round 3/10 primes <= 300000: 25997".
static void a_report(i32 id, u32 round, u32 end, u32 found) {
    char line[64];
    char num[12];
    u32 pos = 0;
    u_append(line, sizeof line, &pos, "[PID ");
    u_append(line, sizeof line, &pos, u_itoa(id, num));
    u_append(line, sizeof line, &pos, "] round ");
    u_append(line, sizeof line, &pos, u_itoa((i32)round, num));
    u_append(line, sizeof line, &pos, "/");
    u_append(line, sizeof line, &pos, u_itoa((i32)A_ROUNDS, num));
    u_append(line, sizeof line, &pos, " primes <= ");
    u_append(line, sizeof line, &pos, u_itoa((i32)end, num));
    u_append(line, sizeof line, &pos, ": ");
    u_append(line, sizeof line, &pos, u_itoa((i32)found, num));
    u_append(line, sizeof line, &pos, "\n");
    write(line);
}

__attribute__((section(".text.entry")))
void progA_entry(void) {
    a_work_t work;               // field-by-field init, same reason as in A
    work.next = 2u;
    work.found = 0u;
    const i32 id = pid();

    for (u32 round = 1; round <= A_ROUNDS; ++round) {
        // Split 2 to A_LIMIT into equal chunks. The last round always ends
        // exactly at A_LIMIT even if A_ROUNDS doesn't divide it evenly.
        u32 end = (round == A_ROUNDS) ? A_LIMIT : (A_LIMIT / A_ROUNDS) * round;
        a_do_round(&work, end);
        a_report(id, round, end, work.found);
        // No explicit yield; relies on timer preemption.
    }
    exit();
}