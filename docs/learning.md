# 按提交学习 ToyOS

以下页码采用教材印刷页码。从 **684e15c** 开始，用 git show 提交号阅读每次差异。工作区干净时，可用 git switch --detach 提交号切到相应版本，执行 make clean && make && make run。结束后用 git switch main 返回。第 09 阶段提供 make test。

## 01 · 684e15c · 启动与 UART

- **目的**　让 OpenSBI 交接到裸机内核，并建立早期调试输出。
- **阅读顺序**　Makefile → kernel/kernel.ld → entry.S 的 BSS 与栈 → main.c 的 kernel_main → console.c → sbi.h 的 sbi_call。主要状态包括启动寄存器、静态内核栈和 boot_state。
- **验证**　观察 OpenSBI 的 Next Address 0x80200000、Next Mode S-mode、hart=0 与正常关机。
- **教材**　§1.6.2，第 43 页起。第二章 §§2.1–2.6，第 53–66 页。
- **答辩题**　谁把内核加载进内存，谁把 CPU 交给内核？为什么先清 BSS 并设置栈？
- **动手**　用交叉工具链的 readelf -h -l 查看镜像入口和 LOAD 段。

## 02 · 1b01316 · 物理内存分配

- **目的**　为用户栈提供可反复分配和释放的实际物理内存。
- **阅读顺序**　memory.h 的地址边界 → kernel.ld 的重叠检查 → memory.c 的 struct block、memory_init、kalloc、kfree → memory_check。
- **验证**　两个地址分别为 0x80410000 和 0x80411000，释放第一块后重新得到同一地址，最终 free=3056。
- **教材**　§5.5.2，第 160–163 页。
- **答辩题**　next 为什么放在空闲块内？为什么分配 4 KiB 块时仍可关闭地址转换？
- **动手**　交换自检中的两块释放顺序，先推导链表头再观察下一次分配地址。

## 03 · 9d45c31 · S-mode 异常入口与返回

- **目的**　建立将 CPU 现场交给 C 分发器并恢复执行的通路。
- **阅读顺序**　trap.h 的 TrapFrame → trap_init 写 stvec → trap_entry.S 逐寄存器保存 → trap_handle 处理断点 → trap_return → trap_check。
- **验证**　scause=3、SPP=1，返回后的加法得到 42。
- **教材**　§3.6，第 104–118 页。
- **答辩题**　入口为什么要先保存 t0？为什么只在指定断点上将 sepc 前移 4？
- **动手**　用交叉 objdump -d 找到 trap_probe_fault，核对其编码和下一条指令地址。

## 04 · ae073f3 · 周期时钟

- **目的**　让硬件独立产生周期中断，复用 Trap 返回通路。
- **阅读顺序**　sbi.h 的 TIME → timer.c 的 arm_timer、timer_init → trap.c 的 scause 分支 → timer_interrupt 和 timer_check。
- **验证**　scause=0x8000000000000005，ticks 至少增长到 3，之后内核继续运行。
- **教材**　§3.6，第 104–118 页。另参照 [SBI TIME](https://github.com/riscv-non-isa/riscv-sbi-doc/blob/master/src/ext-time.adoc)。
- **答辩题**　ticks 与硬件 time 的单位有何区别？为什么收到每一次中断后都要预约下一次？
- **动手**　把 TICK_INTERVAL 暂改为 2000000，比较等齐三个 tick 的耗时。

## 05 · d47c200 · PCB 与用户镜像

- **目的**　装入独立的用户程序，构造其初始 CPU 现场。
- **阅读顺序**　Makefile → user/user.ld → user.bin → kernel/user_image.S → proc.c 的 load_user、proc_create → proc.h 的 PCB 和 frame。
- **验证**　用户 ELF 入口与实际 PC 为 0x80400000，sp 与栈基址相差 4096，空闲块变为 3055，PCB 进入 READY。
- **教材**　§6.7.1–6.7.2，第 180–184 页。镜像嵌入可对照 §2.1.3，第 53–54 页。
- **答辩题**　链接地址和实际拷贝地址为什么要匹配？拷贝后为何执行 fence.i？
- **动手**　将 wc -c build/user.bin 的大小与串口的 image_bytes 对照。

## 06 · 2eb69f0 · U-mode 往返

- **目的**　由 CPU 真正执行用户指令，进入 S-mode 处理后恢复用户程序。
- **阅读顺序**　proc_run 设置 frame 与 sstatus → trap_enter/return → user/entry.S 与 user.c → trap_entry 交换 sp/sscratch → trap_handle 的两次 ecall。
- **验证**　观察 scause=8、SPP=0。第一次 ecall 产生 42，恢复 U-mode 后由第二次 ecall 带回。
- **教材**　§3.6.2，第 108–117 页。§6.7.2–6.7.3，第 181–187 页。
- **答辩题**　首条用户指令的 PC 和 sp 从哪里来？S-mode Trap 为什么要沿用原内核栈？
- **动手**　在 make -n run 输出的 QEMU 命令末尾加 -S -gdb tcp:127.0.0.1:26000，用 gdb-multiarch 连接。停在 trap_handle 核对帧中的 sepc、sstatus 与 x[2]。

## 07 · 095297d · 系统调用与用户计算

- **目的**　提供字符输出和取时钟，验证参数与返回值的数据流。
- **阅读顺序**　include/syscall.h → user/syscall.S → trap_handle → kernel/syscall.c 的分发和 a0 槽 → user.c 的批次求和。
- **验证**　首次 ecall 的 a7=1、a0=91，用户完整打印 Hello 和 sum=55，内核与用户起止 ticks 相同。此版本的 exit 编号用于结束演示。
- **教材**　§3.6，第 104–118 页的 ecall 处理。
- **答辩题**　a0 如何同时用于入参和返回值？S-mode 的 SBI ecall 为什么不会走 U-mode 分发路径？
- **动手**　临时修改求和上限与期望值，观察初始化数据和结果如何改变。

## 08 · e186e14 · 退出与资源回收

- **目的**　结束进程生命周期，核对内存归还以及 U-mode 中断证据。
- **阅读顺序**　user_exit → SYS_EXIT → proc_exit 的 EXITED、退出码及 kfree → timer_user_report → halt。
- **验证**　PID 1 退出码为 0，释放地址等于用户栈基址，free 从 3055 回到 3056，U-mode 中断的 SPP 为 0。
- **教材**　§6.7.4，第 187–188 页。
- **答辩题**　哪些资源是动态分配的，哪些常驻？为什么释放用户栈之后不能再次 sret？
- **动手**　将正常分支改为 user_exit(7)，观察退出码与资源回收是否同时生效。

## 09 · 文档与自动验收提交

- **目的**　从干净构建重复启动，以串口字段与运行数值检查完整生命周期。
- **阅读顺序**　Makefile 的 test → tests/test.sh 的 timeout、解析和数值比较 → design.md 的布局与 Trap 数据流。每台虚拟机有独立日志。
- **验证**　make test 输出三组 T01–T13 PASS 和 T14 PASS，日志位于 build/test/。
- **教材**　第二章的构建与调试、§3.6.3 的测试、§5.5.2 与 §6.7 的代码。
- **答辩题**　哪些数字直接来自 CPU 的 CSR？为什么 QEMU 状态码为零后还要检查串口与资源计数？
- **动手**　运行 bash tests/test.sh false，观察失败状态，再运行 make test 生成成功日志。
