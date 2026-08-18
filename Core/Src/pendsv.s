    .syntax unified
    .cpu cortex-m3
    .thumb

    .global PendSV_Handler
    .type PendSV_Handler, %function

PendSV_Handler:
    /* 禁止中断 */
    CPSID   I

    /* 获取进程栈指针 */
    MRS     r0, psp

    /* 判断是否是第一次运行 */
    CBZ     r0, PendSV_Handler_Switch

    /* 保存现场到任务栈 */
    STMDB   r0!, {r4-r11}

    /* 将保存后的栈顶指针存入当前任务的 TCB 中 */
    LDR     r1, =current_task
    LDR     r2, [r1]
    STR     r0, [r2]

PendSV_Handler_Switch:

	PUSH    {lr}

    /* 切换 current_task 指针到下一个任务 */
    BL      task_switch

    POP     {lr}

    /* 获取新任务栈顶指针 */
    LDR     r1, =current_task
    LDR     r2, [r1]
    LDR     r0, [r2]

    /* 从新任务栈中恢复现场 */
    LDMIA   r0!, {r4-r11}

    /* 更新 PSP */
    MSR     psp, r0

    /* 开启中断 */
    CPSIE   I

    /* 返回并继续执行新任务 */
    BX      lr

    .align 2
    .end