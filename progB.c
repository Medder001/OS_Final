#include "ulib.h"
#define MAX_COUNT   50000000
#define PRINT_CHECK 5000000
#define YIELD_CHECK 1000000
#define STEP 1

__attribute__((section(".text.entry")))
void progB_entry(void){
	volatile i32 currCount = 0;
	const i32 ID = pid();
	char line[64];
	char num[12];

	while(currCount < MAX_COUNT) {
		currCount = currCount + STEP;
		if ((currCount % PRINT_CHECK) == 0) {
			u32 pos = 0;
			u_append(line, sizeof line, &pos, "[PID ");
			u_append(line, sizeof line, &pos, u_itoa(ID, num));
			u_append(line, sizeof line, &pos, "] count = ");
			u_append(line, sizeof line, &pos, u_itoa(currCount, num));
			u_append(line, sizeof line, &pos, "\n");
			write(line);
		}
		if ((currCount % YIELD_CHECK) == 0) {
			yield();
		}
	}
	exit();
}
