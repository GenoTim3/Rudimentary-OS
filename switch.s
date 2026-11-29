# trap entry / exit and first-process entry
# Frame layout (128 bytes on the ISR stack): word i = register xi, word 0 unused.
# This is exactly the layout of proc_t.regs[], so C can copy frame <-> regs[].
#
# Convention: while a process runs in U-mode, sscratch holds the ISR stack top.
# Interrupts stay disabled in S-mode (sstatus.SIE = 0), so traps never nest.

	.section .text

	.global trap_entry
	.align 2
trap_entry:
	csrrw sp, sscratch, sp	# sp = ISR stack top, sscratch = user sp
	addi sp, sp, -128
	sw x1, 4(sp)
	sw x3, 12(sp)
	sw x4, 16(sp)
	sw x5, 20(sp)
	sw x6, 24(sp)
	sw x7, 28(sp)
	sw x8, 32(sp)
	sw x9, 36(sp)
	sw x10, 40(sp)
	sw x11, 44(sp)
	sw x12, 48(sp)
	sw x13, 52(sp)
	sw x14, 56(sp)
	sw x15, 60(sp)
	sw x16, 64(sp)
	sw x17, 68(sp)
	sw x18, 72(sp)
	sw x19, 76(sp)
	sw x20, 80(sp)
	sw x21, 84(sp)
	sw x22, 88(sp)
	sw x23, 92(sp)
	sw x24, 96(sp)
	sw x25, 100(sp)
	sw x26, 104(sp)
	sw x27, 108(sp)
	sw x28, 112(sp)
	sw x29, 116(sp)
	sw x30, 120(sp)
	sw x31, 124(sp)
	csrr t0, sscratch		# user sp (x2)
	sw t0, 8(sp)

	mv a0, sp			# a0 = pointer to frame
	call trap_handler		# may rewrite frame + sepc for the next process

trap_restore:
	addi t0, sp, 128
	csrw sscratch, t0		# ISR stack top again for the next trap
	lw x1, 4(sp)
	lw x3, 12(sp)
	lw x4, 16(sp)
	lw x5, 20(sp)
	lw x6, 24(sp)
	lw x7, 28(sp)
	lw x8, 32(sp)
	lw x9, 36(sp)
	lw x10, 40(sp)
	lw x11, 44(sp)
	lw x12, 48(sp)
	lw x13, 52(sp)
	lw x14, 56(sp)
	lw x15, 60(sp)
	lw x16, 64(sp)
	lw x17, 68(sp)
	lw x18, 72(sp)
	lw x19, 76(sp)
	lw x20, 80(sp)
	lw x21, 84(sp)
	lw x22, 88(sp)
	lw x23, 92(sp)
	lw x24, 96(sp)
	lw x25, 100(sp)
	lw x26, 104(sp)
	lw x27, 108(sp)
	lw x28, 112(sp)
	lw x29, 116(sp)
	lw x30, 120(sp)
	lw x31, 124(sp)
	lw sp, 8(sp)		# user sp last
	sret

# void trap_resume(u32 *frame /*a0*/, usize sepc /*a1*/)
# Start running a process from a prepared frame (used once, for pid 0). No return.
	.global trap_resume
trap_resume:
	csrw sepc, a1
	li t0, 0x00000100		# sstatus.SPP = 0 -> sret goes to U-mode
	csrc sstatus, t0
	li t0, 0x00000020		# sstatus.SPIE = 1 -> SIE = 1 after sret
	csrs sstatus, t0
	mv sp, a0
	j trap_restore
