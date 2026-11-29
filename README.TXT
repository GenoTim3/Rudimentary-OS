O5: A Rudimentary Preemptive Operating System for RISC-V
Operating Systems, Fall 2026, Final Project

Group members:
  Dakota Blacklock
  Tim Bassett

Contents of this zip:
  README.TXT                    this file
  OS_Final_Report.pdf           project report
  OS_Final_Project_Video.mp4    short screen recording of the OS running
  all other files               complete source code

Build and run (Ubuntu / WSL):
  Requires riscv64-unknown-elf-gcc and qemu-system-riscv32.
  Requires fw_dynamic32.bin (OpenSBI) in the project folder. Either run
  "make opensbi", or copy the firmware bundled with QEMU:
    cp /usr/share/qemu/opensbi-riscv32-generic-fw_dynamic.bin fw_dynamic32.bin
  Then:
    make clean
    make run
  The machine shuts itself down when all five processes have exited.
  (Ctrl+A, then X quits QEMU early.)