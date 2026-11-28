# process entry / switching helpers
# (trap entry stays in boot.s)

	.section .text

# void user_enter(usize entry /*a0*/, usize sp /*a1*/)
# sret into U-mode at entry with the given user stack, no return
	.global user_enter
user_enter:
	mv sp, a1
	li t0, 0x00000100	# sstatus.SPP (bit 8)
	csrc sstatus, t0	#   = 0, next mode is U-mode
	li t0, 0x00000020	# sstatus.SPIE (bit 5)
	csrs sstatus, t0	#   = 1, interrupts on in U-mode (needed from CP3)
	csrw sepc, a0
	sret