connect -url tcp:127.0.0.1:3121
targets -set -nocase -filter {name =~"APU*" && jtag_cable_name =~ "Digilent JTAG-SMT3 210357A7D00EA"} -index 0
loadhw -hw /home/paprika/project/xilinx-linux/workspace/hybrid_arch_test/pl/HA_OS_9361PL_driver/AD9361_test.sdk/system_hw_platform_0/system.hdf -mem-ranges [list {0x40000000 0xbfffffff}]
configparams force-mem-access 1
targets -set -nocase -filter {name =~ "ARM*#1" && jtag_cable_name =~ "Digilent JTAG-SMT3 210357A7D00EA"} -index 0
rst -processor
targets -set -nocase -filter {name =~ "ARM*#1" && jtag_cable_name =~ "Digilent JTAG-SMT3 210357A7D00EA"} -index 0
dow /home/paprika/project/xilinx-linux/workspace/hybrid_arch_test/pl/HA_OS_9361PL_driver/AD9361_test.sdk/app/Debug/app.elf
configparams force-mem-access 0
bpadd -addr &main
