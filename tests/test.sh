#!/usr/bin/env bash
# 启动三次独立虚拟机，按结构化串口字段核对状态和数值。
set -euo pipefail

fail() {
    printf 'FAIL run %s %s. Log: %s\n' "$run" "$1" "$file" >&2
    exit 1
}

match() {
    [[ $log =~ $2 ]] || fail "$1"
}

check() {
    # 算式来自下方固定用例，操作数取自刚解析的串口记录。
    (( $2 )) || fail "$1"
}

mkdir -p build/test
for run in 1 2 3; do
    file=build/test/run-$run.log
    if timeout --kill-after=2s 12s "$@" </dev/null >"$file" 2>&1; then
        log=$(tr -d '\r' <"$file")
    else
        status=$?
        fail "QEMU exit $status"
    fi
    if [[ $log == *"[panic]"* || $log == *"[trap] unexpected"* ]]; then
        fail "guest reported an error"
    fi

    match T01 'OpenSBI v[0-9]+'
    match T01 '\[kernel\] Kernel started hart=0'
    match T02 'Welcome to ToyOS'

    match T03 '\[memory\] initialized free=([0-9]+)'
    initial=${BASH_REMATCH[1]}
    check T03 'initial == (0x81000000 - 0x80410000) / 4096'
    match T03 '\[memory\] blocks=(0x[0-9a-f]+),(0x[0-9a-f]+) reused=(0x[0-9a-f]+) free=([0-9]+)'
    first=${BASH_REMATCH[1]}
    second=${BASH_REMATCH[2]}
    reused=${BASH_REMATCH[3]}
    recovered=${BASH_REMATCH[4]}
    check T03 'first >= 0x80410000 && first < 0x81000000 &&
               second >= 0x80410000 && second < 0x81000000 &&
               first % 4096 == 0 && second % 4096 == 0 && first != second'
    check T04 'reused == first && recovered == initial'

    match T05 '\[trap\] breakpoint scause=3 SPP=1 result=42'
    match T06 '\[timer\] scause=0x8000000000000005 ticks=([0-9]+)'
    kernel_ticks=${BASH_REMATCH[1]}
    check T06 'kernel_ticks >= 3'

    match T07 '\[proc\] ready pid=1 pc=(0x[0-9a-f]+) stack=(0x[0-9a-f]+) sp=(0x[0-9a-f]+) image_bytes=([0-9]+) free=([0-9]+)'
    pc=${BASH_REMATCH[1]}
    stack=${BASH_REMATCH[2]}
    user_sp=${BASH_REMATCH[3]}
    img_size=${BASH_REMATCH[4]}
    active=${BASH_REMATCH[5]}
    check T07 'pc == 0x80400000 && img_size > 0 && pc + img_size <= 0x80410000 &&
               stack >= 0x80410000 && stack < 0x81000000 && stack % 4096 == 0 &&
               user_sp == stack + 4096 && user_sp % 16 == 0 && active == initial - 1'

    match T08 '\[trap\] ecall scause=8 SPP=0'
    match T09 '\[trap\] ecall scause=8 SPP=0 a7=1 a0=91'
    match T09 '\[user\] Hello from user process!'
    match T10 '\[user\] sum=([0-9]+) rounds=([0-9]+) total=([0-9]+) ticks_before=([0-9]+) ticks_after=([0-9]+)'
    sum=${BASH_REMATCH[1]}
    rounds=${BASH_REMATCH[2]}
    total=${BASH_REMATCH[3]}
    before=${BASH_REMATCH[4]}
    after=${BASH_REMATCH[5]}
    match T10 '\[syscall\] tick_queries=([0-9]+) first=([0-9]+) last=([0-9]+)'
    queries=${BASH_REMATCH[1]}
    first_reply=${BASH_REMATCH[2]}
    last_reply=${BASH_REMATCH[3]}
    check T10 'queries >= 2 && first_reply == before && last_reply == after &&
               before >= kernel_ticks && after - before >= 2'

    match T11 '\[timer\] user scause=0x8000000000000005 SPP=0 pc=(0x[0-9a-f]+) count=([0-9]+)'
    interrupted_pc=${BASH_REMATCH[1]}
    user_irqs=${BASH_REMATCH[2]}
    check T11 'interrupted_pc >= pc && interrupted_pc < pc + img_size &&
               user_irqs >= 1 && rounds > 0 && sum == 55 && total == 55 * rounds'

    match T12 '\[user\] Goodbye!'
    match T12 '\[proc\] exited pid=1 code=0'
    match T12 '\[kernel\] System halted$'
    after_exit=${log#*'[proc] exited pid=1 code=0'}
    [[ $after_exit != *"[user]"* ]] || fail T12

    match T13 '\[proc\] released stack=(0x[0-9a-f]+) free=([0-9]+)'
    freed=${BASH_REMATCH[1]}
    final=${BASH_REMATCH[2]}
    check T13 'freed == stack && final == initial && final == active + 1'
    printf 'Run %s: T01–T13 PASS (ticks %s→%s, U-mode IRQ %s, free %s→%s→%s)\n' \
           "$run" "$before" "$after" "$user_irqs" "$initial" "$active" "$final"
done
printf 'T14 PASS. Three runs succeeded. Logs: build/test/run-{1,2,3}.log\n'
