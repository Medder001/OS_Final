#include "calls.h"
#include "strings.h"
#include "O5.h"

i32 write(char *cs) {
    isize len = chars_len(cs);
    if (len < 0) {
        return -1;
    }

    o5ret_t ret = o5_write(O5_OUT, len, (u8 *)cs);
    return ret.status == O5_SUCCESS ? ret.value : -1;
}

i32 pid(void){
    o5ret_t ret = o5_pid();
    return ret.status == O5_SUCCESS ? (i32) ret.value : -1;
}

void exit(void){
    o5_exit();
}

void yield(void){
    o5_yield();
}