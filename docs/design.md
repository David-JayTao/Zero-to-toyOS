# ToyOS 设计说明

## 启动与构建

~~~text
QEMU virt → OpenSBI（M-mode）→ _start（S-mode）
  → kernel_main → UART / 物理块 / Trap / 定时器
  → proc_create → proc_run → sret → user_start（U-mode）
  → ecall 或时钟中断 → trap_entry → trap_handle
  → 返回 U-mode，或执行 proc_exit 并由 OpenSBI 关机
~~~

QEMU 用内核 ELF 的 LOAD 段加载镜像，OpenSBI 交接到 0x80200000。内核入口关闭中断、清 satp 和 BSS，设置 16 字节对齐的静态内核栈，再调用 C 入口。UART 位于 0x10000000。console_putc 轮询线路状态寄存器 bit 5，随后把字节写到发送寄存器。

GNU Make 以相同 RV64 整数 ABI 分别编译内核和用户程序，再通过各自的链接脚本生成两个 ELF。编译使用 medany 且禁用小数据寻址和链接松弛，启动和切换过程中无需初始化 gp。user.ld 将入口放在镜像第一个字节。objcopy 导出 user.bin，user_image.S 使用 .incbin 将其嵌入内核只读段。load_user 清零用户预留区，再逐字节拷贝镜像，确保 .data 得到初值、.bss 保持为零。拷贝后执行 fence.i，使本 hart 的后续取指看到新内容。

## 物理内存与两种栈

地址范围均为左闭右开。下列内核内段地址是本次构建通过 readelf 和 nm 核对的结果。

| 地址范围 | 用途 |
| --- | --- |
| 0x80000000–0x80200000 | OpenSBI 及其后方保留空间 |
| 0x80200000–0x802051b0 | 当前内核 ELF 的布局范围，包含内核静态栈 |
| 0x802031b0–0x802051b0 | 当前内核的 8 KiB 静态栈 |
| 0x802051b0–0x80400000 | 内核余量，链接器检查内核末尾不跨过用户区 |
| 0x80400000–0x80410000 | 64 KiB 用户镜像预留区，包含 BSS 和段间填充 |
| 0x80410000–0x81000000 | 3056 个 4096 字节的物理块 |
| 0x81000000–0x88000000 | 其余 RAM，含本次位于 0x87e00000 的 QEMU 设备树 |

空闲块用自身首字保存 next。memory_init 按地址从高到低入链，kalloc 弹出表头，表空时返回空指针。kfree 检查范围和对齐，然后压回表头。启动自检分配两块、释放并复用第一块，再核对空闲总数。分配和释放由单 hart 内核串行完成，定时器不访问空闲链表。调用者保证只归还自己持有的块且只归还一次。

PCB 状态依次为 UNUSED、READY、RUNNING、EXITED。PID 1 的镜像位于固定预留区，唯一动态资源是一块用户栈。PCB 保存块基址，首次用户 sp 等于基址加 4096，栈向低地址生长。PCB 中的 TrapFrame 保存首次 sret 所需的现场，后续每次 Trap 的活动帧均位于静态内核栈上。

## Trap 与两次特权切换

stvec 指向直接模式入口。帧的 x0 到 x31 按架构编号排列，随后是 sepc、sstatus、scause 和 stval，共 288 字节。汇编和 C 共享头文件的常量，静态断言检查偏移和对齐。

- 首次进入 U-mode 前，proc_run 关闭当前 SIE，将帧的 SPP 清零、SPIE 置位，令 sepc 指向 user_start。trap_enter 将 PCB 的帧交给公共恢复代码，sret 切换到 U-mode。
- 在 U-mode 期间，sscratch 存有内核栈顶。Trap 入口用 csrrw 交换 sp 和 sscratch 获得内核栈，将原用户 sp 保存到帧中，再把 sscratch 清零。
- 在 S-mode 期间，sscratch 为零。入口识别交换后的零值，换回原内核 sp，在原栈上分配同样的帧。处理中 SIE 为零，定时器不会嵌套打断。
- C 分发器根据 scause 判断类型，以保存的 SPP 确认来源。返回路径恢复 sepc、sstatus 和通用寄存器。返回 U-mode 时先在 sscratch 写回内核栈顶，最后恢复 sp 并执行 sret。
- 启动自检确认指定四字节 ebreak 的 SPP=1、scause=3、原 a0=40，将 sepc 增加 4，返回后的加法得到 42。其他未预期 Trap 会打印原因、PC、stval 和来源并结束运行。

## 系统调用、时钟和退出

| a7 | a0 传入 | 内核动作与返回 |
| --- | --- | --- |
| 1 | 无符号字符值 | 发送到 UART，a0 返回该字节 |
| 2 | 无参数 | a0 返回当前 ticks |
| 3 | 退出码 | 转到 proc_exit，终止本次运行 |
| 其他 | 由调用者决定 | a0 返回 -38（ENOSYS） |

用户封装执行 ecall，CPU 保存 scause=8 和 SPP=0。分发器从帧中读取 a7 和 a0，将 ecall 的 sepc 增加 4，并写回 a0 槽。汇编恢复该槽后，用户封装的 ret 将结果交还调用点。首次字符输出的 a0=91 对应左方括号，用户逐字符核对返回值。

QEMU 的 time 基准为 10 MHz。timer_init 通过 rdtime 与 SBI TIME 配置下一次绝对到期值，并开放 STIE 和 SIE。只有 scause=0x8000000000000005 才会触发 ticks 自增和重新定时。中断保留原 sepc。退出前报告实际捕获的 U-mode 中断 PC、SPP 和计数。用户每批累计 2048 轮求和并查询 ticks，跨过至少两个 tick 后核对总和。测试将用户打印的起止读数与内核实际写入 a0 的读数比较。

exit 在内核栈上更新 PCB、释放用户栈、核对空闲总数，并调用 SBI SRST 关机。路径不会再次 sret。镜像预留区、PCB 和静态内核栈全程驻留。

## 课程边界

单个程序可在固定物理地址启动。固件设置了平台访问约束，但本项目没有为用户程序建立与内核分离的内存保护域，因此只运行自编写的可信程序。实现沿用教材 §3.6 的 Trap 思路和 §5.5.2 的空闲链表，在 §6.7 的进程结构基础上省去了页表、trampoline 与调度。
