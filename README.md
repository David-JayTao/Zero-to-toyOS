# Zero-to-toyOS

在 QEMU RV64 上从 OpenSBI 启动的最小教学操作系统。内核在 S-mode 运行，通过 UART 输出，管理 4 KiB 物理块，并启动一个独立编译的 U-mode 程序。程序通过 ecall 输出字符、读取时钟和退出。退出时内核回收用户栈并关机。

## 构建、运行和验收

在 Windows 中先用 wsl.exe -d Ubuntu 进入 Ubuntu，再切换到本仓库。

~~~bash
sudo apt-get update
sudo apt-get install -y build-essential gcc-riscv64-linux-gnu binutils-riscv64-linux-gnu qemu-system-riscv
# 阅读中文教材和调试时需要这些工具
sudo apt-get install -y poppler-utils poppler-data gdb-multiarch

make        # 生成内核 ELF、用户 ELF 和用户裸镜像
make run    # 启动 QEMU 并显示串口输出，演示结束后自动退出
make test   # 清理、重建、启动独立虚拟机三次并逐次验收
make clean  # 删除 build/ 及其中的日志
~~~

测试日志保存在 **build/test/run-1.log** 到 **build/test/run-3.log**。验收检查硬件记录的 Trap 原因、内核与用户时钟读数、算术结果、退出码和内存计数。QEMU 超时或异常退出时，测试返回非零状态。

实测环境为 Windows WSL2 Ubuntu 26.04 LTS（x86_64），交叉 GCC 15.2.0（目标 riscv64-linux-gnu）、Binutils 2.46、GNU Make 4.4.1、Git 2.53.0 和 QEMU 10.2.1。QEMU 默认固件串口显示 OpenSBI v1.8，Ubuntu 固件包版本为 1.8.1。辅助工具为 GDB 17.1 和 Poppler 26.01.0。

## 实际运行摘要

- 内核断点往返观察到 scause=3、SPP=1，恢复后的结果是 42。
- 用户 ecall 观察到 scause=8、SPP=0。用户求和结果为 55，读取的时钟值从 3 到 5，观测到两次来自 U-mode 的定时器中断。
- PID 1 退出码为 0。空闲块从 3056 降到 3055，释放用户栈后回到 3056。

## 源码导航

| 位置 | 阅读内容 |
| --- | --- |
| kernel/ | 启动、UART、内存、Trap、时钟、系统调用与 PCB |
| user/ | 用户入口、演示程序、ecall 封装及用户链接脚本 |
| include/syscall.h | 两侧共享的系统调用编号 |
| tests/test.sh | QEMU 日志与数值验收 |
| [设计说明](docs/design.md) | 内存布局、寄存器和调用流程 |
| [学习索引](docs/learning.md) | 按实际 Git 提交逐步学习 |
| [main.pdf](main.pdf) | 教师提供的参考教材 |

## 范围与限制

项目固定使用 QEMU virt、单 hart、128 MiB RAM、单个可信用户程序和物理地址。关闭分页时，S/U 权限切换并不能提供完整的内核与用户内存隔离。镜像、栈和空闲池的地址是本实验的约定。物理块分配器仅管理预留池，依赖调用方每块只释放一次。

分页、调度、多进程、多核、通用 ELF 加载、文件系统、Shell 和网络均未实现。

## 参考资料

- 《操作系统概念与实现：系统化视角》，[仓库教材](main.pdf) 的 §1.6.2、第二章、§3.6、§5.5.2 和 §6.7。
- [QEMU virt 设备与 OpenSBI 启动](https://www.qemu.org/docs/master/system/riscv/virt.html)
- [RISC-V S-mode 特权规范](https://docs.riscv.org/reference/isa/priv/supervisor.html)
- [SBI TIME 定时器](https://github.com/riscv-non-isa/riscv-sbi-doc/blob/master/src/ext-time.adoc) 和 [SBI SRST 系统复位](https://github.com/riscv-non-isa/riscv-sbi-doc/blob/master/src/ext-sys-reset.adoc)
