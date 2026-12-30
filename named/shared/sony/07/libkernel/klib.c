/* klib.s, wrapped in C. Assembly kernel entries pass the call number in v1. */
char __ps2_klibinfo__[16] = "PsIIlibkernl2100";

#define KERNEL_CALL(name, number)           \
    __asm__(".text\n.set noreorder\n"       \
            ".globl " #name "\n"           \
            ".ent " #name "\n"             \
            #name ":\n"                    \
            "addiu $3,$0," #number "\n" \
            "syscall\n"                    \
            "jr $31\n"                     \
            "nop\n"                        \
            ".end " #name "\n.set reorder\n")

/* Exit the program. */
KERNEL_CALL(Exit, 4);

/* Load and run an executable. */
KERNEL_CALL(LoadExecPS2, 6);

/* Run an executable already in memory. */
KERNEL_CALL(ExecPS2, 7);

/* Schedule an alarm. */
KERNEL_CALL(_SetAlarm, 24);

/* Cancel an alarm. */
KERNEL_CALL(_ReleaseAlarm, 25);

/* Schedule an alarm from an interrupt. */
KERNEL_CALL(_iSetAlarm, -30);

/* Cancel an alarm from an interrupt. */
KERNEL_CALL(_iReleaseAlarm, -31);

/* Print through the kernel. */
KERNEL_CALL(print, 117);

/* Run the on-screen display. */
KERNEL_CALL(ExecOSD, 123);
