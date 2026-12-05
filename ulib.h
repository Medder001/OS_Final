#pragma once
#include "O5.h"

// Perform an O5 ecall with the given arguments and call number, returning the result in an o5ret_t structure.
static inline o5ret_t u_ecall(u32 arg0, u32 arg1, u32 arg2, u32 call){
    // Prepare registers for ecall
    register u32 a0 __asm__("a0") = arg0;
    register u32 a1 __asm__("a1") = arg1;
    register u32 a2 __asm__("a2") = arg2;
    register u32 a7 __asm__("a7") = O5_MAGIC | call;
    __asm__ volatile( // Perform the ecall with prepared registers
        "ecall"
        : "+r"(a0)
        : "r"(a1), "r"(a2), "r"(a7)
        : "memory"
    );
    o5ret_t ret; // Store the result of the ecall
    ret.status = (isize) a0;
    ret.value = (isize) a1;
    return ret;
}

// Compute the length of a null-terminated string.
static inline u32 u_strlen(const char *str){
    u32 n = 0;
    while (str[n] != '\0')
        ++n;
    return n;
}

// Convert an integer value to a null-terminated string in the given buffer.
static inline char *u_itoa(i32 val, char *buffer) {
    char temp[10];
    u32 i = 0;
    u32 mag = (val < 0) ? (0u - (u32)val) : (u32)val; // Absolute value of val as unsigned
    do {
        temp[i] = (char) ('0' + (mag % 10u));
        ++i;
        mag /= 10u;
    } while (mag > 0u); // Convert the number to a reversed string in temp[]
    u32 j = 0; // Index for the buffer
    if (val < 0) { // Add the negative sign if the value is negative
        buffer[j] = '-';
        ++j;
    }
    while (i > 0) { // Copy the reversed string from temp[] to buffer[]
        --i;
        buffer[j] = temp[i];
        ++j;
    }
    buffer[j] = '\0'; // Null-terminate the string in the buffer
    return buffer;
}

// Append a null-terminated string to the buffer, ensuring it does not exceed the given capacity.
static inline void u_append(char *buffer, u32 cap, u32 *pos, const char *str){
    while(*str != '\0' && *pos + 1 < cap){
        buffer[*pos] = *str;
        ++(*pos);
        ++str;
    }
    buffer[*pos] = '\0'; // Null-terminate the buffer after appending
}

static inline i32 write(const char *str){
    o5ret_t ret = u_ecall(O5_OUT, u_strlen(str), (u32)str, O5_CALL_WRITE);
    return (ret.status == O5_SUCCESS) ? (i32) ret.value : -1;
}

static inline i32 pid(void) {
    o5ret_t ret = u_ecall(0, 0, 0, O5_CALL_PID);
    return (ret.status == O5_SUCCESS) ? (i32) ret.value : -1;
}

static inline void yield(void) {
    u_ecall(0, 0, 0, O5_CALL_YIELD); // TODO: Actually implement this later
}

__attribute__ ((noreturn)) static inline void exit(void) {
    u_ecall(0, 0, 0, O5_CALL_EXIT); // Perform the exit ecall
    for(;;);
}