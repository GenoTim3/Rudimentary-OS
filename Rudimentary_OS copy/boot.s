# boot + small helpers. Trap entry/exit lives in switch.s.

	.global _start
	.section .text

_start:
    la t0, kernel_id_hart   # store Hart ID
    sw a0, 0(t0)            #   in C-code variable
    la t0, kernel_ptr_dtb   # store DTB address
    sw a1, 0(t0)            #   in C-code variable

	li sp, 0x80400000	    # isr stack at 4MB from base
	csrw sscratch, sp	    #   into supervisor scratch reg
	li sp, 0x80800000	    # kernel stack at 8MB from base
	call kernel_init

loop:
	j loop


	.global sbi_ecall
sbi_ecall:
	ecall
	ret


# install the trap vector (direct mode: every trap goes to trap_entry).
# sstatus.SIE is deliberately NOT set: the kernel never takes interrupts in
# S-mode. User mode always takes S-mode interrupts, and sret restores SIE.
	.global interrupts_enable
interrupts_enable:
	la a0, trap_entry
	csrw stvec, a0
	ret


	.global interrupts_timer_enable
interrupts_timer_enable:
	li a0, 0b00100000	# bit mask
	csrs sie, a0		# set bit 5 (SIE.STIE)
	ret


	.global timer_get
timer_get:
	rdtimeh a2
	rdtime a0
	rdtimeh a1
	bne a1, a2, timer_get
	ret


	.global o5_ecall
o5_ecall:
	ecall			    # call into S-mode (trap)
    ret 			    # return to U-mode code