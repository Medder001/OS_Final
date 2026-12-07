#include "kernel.h"
#include "sbi.h"
#include "strings.h"
#include "shell.h"
#include "O5.h"
#include "config.h"

// Layout shared with user_trap and restore_user in boot.s.
typedef struct {
    u32 regs[32];
    u32 pc;
    u32 status;
    u64 fp[32];
    u32 fcsr;
} trap_frame_t;

typedef struct process {
    trap_frame_t frame;
    i32 pid;
    struct process *next;
    struct process *next_waiter;
    int blocked;
} process_t;

typedef struct {
    process_t *owner;
    process_t *first;
    process_t *last;
} mutex_t;

usize kernel_id_hart = 0;
usize kernel_ptr_dtb = 0;

static process_t *current_process;
static process_t procs[PROCESS_COUNT];
static u32 next_pid = 1;
static mutex_t console_mutex;
static u32 console_written;
#define O5_WRITE_RETRY 1
#define CONSOLE_WRITE_CHUNK 64u
#define TIME_SLICE_TICKS 1000000u
#define SCAUSE_INTERRUPT 0x80000000u
#define SCAUSE_S_TIMER   (SCAUSE_INTERRUPT | 5u)
#define SCAUSE_U_ECALL 8u
// Remove these later
extern u8 __bss_start[];
extern u8 __bss_end[];
static void kernel_boot_check(void);

// Prototype methods used in this file earlier than implementation
void kernel_msg(char *msg);


u64 timer_get(void);
void user_init(trap_frame_t *frame);

// TODO: Ask M if this was her process or if I just added PID to it - E
// Called at boot with a fresh process record and a 16-byte aligned stack.
static i32 start_process(process_t *proc, u32 prog, u32 base) {
    memcpy((void *)base, (void *)prog, SLOT_SIZE);
    for (u32 i = 0; i < sizeof(proc->frame); i++) ((u8 *)&proc->frame)[i] = 0;
    proc->pid = next_pid++; 
    proc->frame.pc = base; 
    proc->frame.regs[2] = base + CHUNK_SIZE;
    proc->frame.status = 0;
    if (current_process) {
        process_t *tail = current_process;
        while (tail->next != current_process) {
            tail = tail->next;
        }
        tail->next = proc;
        proc->next = current_process;
    } else {
        proc->next = proc;
        current_process = proc;
    }
    __asm__ volatile("fence.i"); // Ensure instruction cache is updated after copying program into memory
    return 0;
}

// With a single console mutex, its owner always remains runnable.
static void schedule_next(void) {
    do {
        current_process = current_process->next;
    } while (current_process->blocked);
}

// Every context switch gives the next process a chance to run with a full time slice
// This ensures fair CPU time distribution among all processes.
static trap_frame_t *switch_to_next(void) {
    sbi_set_timer(timer_get() + TIME_SLICE_TICKS);
    schedule_next();
    return &current_process->frame;
}

static void kernel_msg_hex(char *label, u32 value){
    char ch_buf[24];
    kernel_msg(label);
    u32_to_chars_fmt(value, ch_buf, sizeof ch_buf, FMT_SHOW_HEX);
    kernel_msg(ch_buf);
    kernel_msg("\n");
}

static char *trap_cause_name(u32 cause) {
    switch (cause) {
    case 0:  return "instruction address misaligned";
    case 1:  return "instruction access fault";
    case 2:  return "illegal instruction";
    case 3:  return "breakpoint";
    case 4:  return "load address misaligned";
    case 5:  return "load access fault";
    case 6:  return "store address misaligned";
    case 7:  return "store access fault";
    case 12: return "instruction page fault";
    case 13: return "load page fault";
    case 15: return "store page fault";
    default: return "unknown exception";
    }
}

static void kernel_report_fault(u32 cause, u32 tval) {
    char cbuf[12];
    i32_to_chars(current_process->pid, cbuf, sizeof cbuf);
    kernel_msg("[kernel] pid ");
    kernel_msg(cbuf);
    kernel_msg(" fault: ");
    kernel_msg(trap_cause_name(cause));
    kernel_msg("\n");
    kernel_msg_hex("  scause = ", cause);
    kernel_msg_hex("  sepc   = ", current_process->frame.pc);
    kernel_msg_hex("  stval  = ", tval);
}

void kernel_panic(u32 cause, u32 epc, u32 tval) {
    kernel_msg("[kernel] PANIC: unexpected trap\n");
    kernel_msg_hex("  scause = ", cause);
    kernel_msg_hex("  sepc   = ", epc);
    kernel_msg_hex("  stval  = ", tval);
    sbi_system_reset(SBI_SRST_TYPE_SHUTDOWN, SBI_SRST_REASON_NONE);
    for(;;);
}

// All changes to the mutex and runnable state happen inside a trap on
// one hart. Returning zero suspends the syscall at its original ecall.
static int mutex_acquire(mutex_t *mutex) {
    if (!mutex->owner || mutex->owner == current_process) {
        mutex->owner = current_process;
        return 1;
    }

    current_process->blocked = 1;
    if (mutex->last) {
        mutex->last->next_waiter = current_process;
    } else {
        mutex->first = current_process;
    }
    mutex->last = current_process;
    return 0;
}

static void mutex_release(mutex_t *mutex) {
    process_t *next = mutex->first;
    mutex->owner = next;
    if (next) {
        mutex->first = next->next_waiter;
        if (!mutex->first) {
            mutex->last = 0;
        }
        next->next_waiter = 0;
        next->blocked = 0;
    }
}

void kernel_msg(char *str_nt) {
    isize len = chars_len(str_nt);
    sbi_debug_console_write(len, (u32) str_nt, 0);
}

void kernel_msg_bstr(BStr *bstr) {
    sbi_debug_console_write(bstr->len, (u32) bstr->bytes, 0);
}


void kernel_init_msg() {
	kernel_msg("\n");
	kernel_msg(O5_NAME " '" O5_EDITION "'");
	kernel_msg(" (" O5_VERSION ")\n");
	kernel_msg("\n");

    const isize cbuf_len = 256;
    char cbuf[cbuf_len];
    kernel_msg("  id_hart = ");
    i32_to_chars(kernel_id_hart, cbuf, cbuf_len);
    kernel_msg(cbuf);
    kernel_msg("\n");

    kernel_msg("  ptr_dtb = ");
    u32_to_chars_fmt(kernel_ptr_dtb, cbuf, cbuf_len, FMT_SHOW_HEX | FMT_SHOW_SEP4 | FMT_SHOW_SIGN );
    kernel_msg(cbuf);
    kernel_msg("\n");
    kernel_msg("\n");
}


// note: executed in USER MODE
void user_init_frame(void) {
    user_shell();
    // User shell will eventually call o5_exit to terminate the process.
}


void kernel_init() {

    kernel_init_msg();
    kernel_boot_check(); // Temporary boot check for debugging

    for (int i = 0; i < PROCESS_COUNT; i++) {
        if (start_process(&procs[i], (i % 2) ? PROGRAM_B : PROGRAM_A, USER_BASE + i * CHUNK_SIZE) != 0) {
            kernel_msg("[kernel] Failed to create process ");
            return;
        }
    }
    sbi_set_timer(timer_get() + TIME_SLICE_TICKS);
    user_init(&current_process->frame);
}

o5ret_t kernel_scall_read(u32 port, u32 num_bytes, u8 *ptr_bytes) {
    // kernel_msg("[kernel_scall_read]\n");
    sbiret_t sbiret = sbi_debug_console_read(num_bytes, (u32) ptr_bytes, 0);
    o5ret_t ret = { .status = sbiret.error, .value = sbiret.value };
    return ret;
}

static o5ret_t kernel_scall_write(u32 port, u32 num_bytes, u8 *ptr_bytes) {
    if (num_bytes == 0) {
        return (o5ret_t){ O5_SUCCESS, 0 };
    }
    u32 remaining = num_bytes - console_written;
    // Bound time spent in a single trap so long writes can be preempted.
    u32 chunk = remaining < CONSOLE_WRITE_CHUNK ? remaining : CONSOLE_WRITE_CHUNK;
    sbiret_t result = sbi_debug_console_write(chunk,
        (u32)(ptr_bytes + console_written), 0);
    if (result.error == SBI_SUCCESS) {
        console_written += result.value;
        if (console_written < num_bytes) {
            return (o5ret_t){ O5_WRITE_RETRY, 0 };
        }
    }

    o5ret_t ret = { console_written ? O5_SUCCESS : result.error, console_written };
    console_written = 0;
    return ret;
}

o5ret_t kernel_scall_info() {
    kernel_msg("[kernel:scall_info]\n");
    kernel_msg("  Note: We are in S-mode now.\n");
    kernel_msg("  \n");
    o5ret_t ret = { .status = O5_SUCCESS, .value = 0 };
    return ret;
}

void kernel_scall_fini() {
    kernel_msg("[kernel:scall_fini] SHUTDOWN\n");
    sbi_system_reset(SBI_SRST_TYPE_SHUTDOWN, SBI_SRST_REASON_NONE);
    // no-return
}

static trap_frame_t *kernel_scall_exit(void) {
    process_t *exiting = current_process;
    
    char char_buff[12];
    i32_to_chars(exiting->pid, char_buff, sizeof char_buff);
    kernel_msg("[kernel] pid ");
    kernel_msg(char_buff);
    kernel_msg(" exiting\n");

    // Defensive: the mutex owner is normally parked on its write ecall and
    // can't exit or fault, but never leave the console orphaned.
    if (console_mutex.owner == exiting) {
        console_written = 0;
        mutex_release(&console_mutex);
    }

    if(exiting->next == exiting){
        kernel_scall_fini();
        for(;;);
    }

    // Find the predecessor and unlink the exiting process from the list.
    process_t *prev = exiting->next;
    while(prev->next != exiting){
        prev = prev->next;
    }
    prev->next = exiting->next;
    exiting->next = 0;

    current_process = prev;
    return switch_to_next();
}

o5ret_t kernel_scall_pid() {
    if(!current_process) {
        return (o5ret_t) { .status = -1, .value = 0 };
    }
    return (o5ret_t) { .status = O5_SUCCESS, .value = current_process->pid };
}

// Keeping the saved PC on the ecall lets a woken process resume the
// original request with all of its arguments intact.
trap_frame_t *kernel_user_trap(u32 cause, u32 tval) {
    trap_frame_t *frame = &current_process->frame;

    if (cause & SCAUSE_INTERRUPT) {
        if (cause == SCAUSE_S_TIMER) {
            return switch_to_next();
        }
        // Only STIE is enabled in sie; anything else means the setup is wrong.
        kernel_panic(cause, frame->pc, tval);
    }

    if (cause != SCAUSE_U_ECALL) {
        // The process caused this. Report it and kill it; never resume it.
        kernel_report_fault(cause, tval);
        return kernel_scall_exit();
    }

    u32 *args = &frame->regs[10];
    u32 call = args[7];
    int raw_console = call == 0x4442434eu;
    int output = (raw_console && args[6] != 1)
        || call == (O5_MAGIC | O5_CALL_WRITE)
        || call == (O5_MAGIC | O5_CALL_INFO)
        || call == (O5_MAGIC | O5_CALL_FINI);
    if (output && !mutex_acquire(&console_mutex)) {
        // Blocked: pc stays on the ecall, so the call retries once woken.
        return switch_to_next();
    }

    o5ret_t ret = { SBI_ERR_NOT_SUPPORTED, 0 };
    switch (call) {
    case O5_MAGIC | O5_CALL_WRITE:
        ret = kernel_scall_write(args[0], args[1], (u8 *)args[2]);
        if (ret.status == O5_WRITE_RETRY) {
            return frame;
        }
        break;
    case O5_MAGIC | O5_CALL_READ:
        ret = kernel_scall_read(args[0], args[1], (u8 *)args[2]);
        break;
    case O5_MAGIC | O5_CALL_PID:
        ret = kernel_scall_pid();
        break;
    case O5_MAGIC | O5_CALL_INFO:
        ret = kernel_scall_info();
        break;
    case O5_MAGIC | O5_CALL_FINI:
        kernel_scall_fini();
        break;
    case O5_MAGIC | O5_CALL_EXIT:
        return kernel_scall_exit();
    case O5_MAGIC | O5_CALL_YIELD:
        // Finish the yielder's syscall before switching away from it.
        // frame and args still point at the yielder's saved state.
        args[0] = O5_SUCCESS;
        args[1] = 0;
        frame->pc += 4;
        schedule_next();
        return &current_process->frame;
    default:
        if (raw_console) {
            sbiret_t raw = sbi_ecall(args[0], args[1], args[2], args[3],
                args[4], args[5], args[6], call);
            ret = (o5ret_t){ raw.error, raw.value };
        }
        break;
    }
    if (output) {
        mutex_release(&console_mutex);
    }
    args[0] = ret.status;
    args[1] = ret.value;
    frame->pc += 4;
    return frame;
}



// Debug functions to check bounds and that the RAM disk survived boot.
static void kernel_boot_check(void) {
    kernel_msg_hex(" bss_start = ", (u32) __bss_start);
    kernel_msg_hex(" bss_end   = ", (u32) __bss_end);
    kernel_msg_hex(" progA[0] = ", *(volatile u32 *) PROGRAM_A);
    kernel_msg_hex(" progB[0] = ", *(volatile u32 *) PROGRAM_B);
    kernel_msg("\n");
}