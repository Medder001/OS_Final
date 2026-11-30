#include "strings.h"
#include "O5.h"

//TODO: Make this synchronous in the future
i32 write(char *cs){
    isize len = chars_len(cs);
    o5ret_t ret = o5_write(O5_IN, len, cs);
	return ret.value;
}

//TODO: Implement this properly in the future
i32 pid(){

}

void exit(){
}

void yield(){

}