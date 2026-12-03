//#include <stdio.h>
//Add definitions here
#define MAX_COUNT 1000000000
#define YIELD_CHECK 100000
#define PRINT_CHECK 1000

__attribute__((section("text.entry")))
void _start(void){
	// TODO: Decide how the timer interupt should work here
	volatile int currCount = 0;
	char * msg = "%i is divisible by 1000";

	while(currCount < MAX_COUNT){
		currCount = currCount + 100;
		if((currCount % PRINT_CHECK) == 0){
			write(msg, currCount);
		}
		if((currCount % YIELD_CHECK) == 0){
			// TODO: Decide how to yield in a process
			//yield();
		}
	}
	exit();
}
