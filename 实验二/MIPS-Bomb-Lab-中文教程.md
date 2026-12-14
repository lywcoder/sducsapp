# MIPS Bomb Lab：针对实际附件和学号 202500130002 的教学

本文对应用户上传的 PDF 手册、Markdown 环境指南、MIPS ELF 和 bomb.dump。所有答案针对实际 ELF 推导；完整程序已在 QEMU 中运行，并用 GDB 读取关键状态。未修改二进制、寄存器或分支来制造通关。

## 1. 已验证结果与验证范围

学号：`202500130002`。

六关的一组正确输入，每关独占一行：

```text
Let's begin now!
1 2 0 0 0 0
3 k 0
6
opekmq
5 1 3 6 2 4
```

第一行使用 ASCII 单引号 `'`，不要换成排版引号 `’`。

验证结果：六关完整运行退出码 0；隐藏关完整运行退出码 0；“答案文件参数 + 标准输入学号”运行退出码 0。第 3 关的 `1 b 107`、`4 o 114`、`7 b 412` 也分别完整通关。GDB 验证时在 explode_bomb 入口设置了断点，整个正确流程没有命中它。

配套文件：

- `answers-202500130002.txt`：仅六关答案，适合作为 bomb 的文件参数。
- `stdin-202500130002.txt`：学号 + 六关答案，适合重定向到标准输入。
- `stdin-secret-202500130002.txt`：学号 + 触发隐藏关的六关答案 + 隐藏关答案。
- `qemu-verification.txt`：实际完整运行输出与退出码。
- `gdb-verification.txt`：实际断点数据。
- `debug-bomb.gdb`：在当前任务目录内使用的交互调试启动文件。

## 2. 手册要求和材料之间的关系

PDF 共 4 页，正文标题为“实验二 二进制炸弹拆除”；文本提取可能把标题误识别成“实验三”，应以实际页面为准。实验要求通过 MIPS 反汇编分析输入，依次通过 6 个 phase，以通关数量评判得分。学习目标是 MIPS 指令、程序控制流和 GDB。手册示范了 phase_1，其他关卡要求结合反汇编与调试自行分析。手册没有给出各关的具体分值、报告模板或提交文件格式，不能据此编造这些要求。

PDF 的教学环境是原生 MIPS 龙芯平台，因此演示使用 `gdb bomb` 和 `run`。在 x86 Windows/Ubuntu 上使用 QEMU 远程调试时，启动步骤需要调整。

Markdown 指南只有两个外部教程链接，没有独立的本机配置清单。应当根据实际 ELF 的大小端、ABI 和解释器选择工具。

文件核对结果：

```text
bomb 大小：18731 字节
SHA-256：8ea8e47f1178353116e3db764ab8ec21a7e44f8ecedf44880750b3fc85552302
ELF32、little endian、ET_EXEC、MIPS o32
ELF flags：0x20001107，包含 mips3
入口：0x004007d0
动态解释器：/lib/ld.so.1
保留函数符号；没有源码级调试信息
dump 中 1948 条指令机器码与 ELF 全部一致
```

本程序还包含一个 `secret_phase`，是正式六关以外的额外内容。手册没有要求必须完成隐藏关。

## 3. 正确环境配置

### 3.1 本次实际测试环境

Windows 的 WSL Ubuntu 26.04.1 LTS，已有 QEMU 10.2.1、GDB multiarch 17.1、MIPS binutils。系统缺少 MIPS libc，并且当前软件源查询不到 `libc6-mipsel-cross`。本次将 Debian 的 MIPS 交叉运行库下载后解压到工作目录，未安装到系统目录。

在当前电脑的 Ubuntu 终端中，直接运行以下命令即可重现六关通关：

```bash
cd /mnt/c/Users/LYW/Documents/Codex/2026-10-25/referenced-chatgpt-conversation-this-is-an
qemu-mipsel -L work/mips-root/usr/mipsel-linux-gnu work/bomb < outputs/stdin-202500130002.txt
```

隐藏关验证：

```bash
qemu-mipsel -L work/mips-root/usr/mipsel-linux-gnu work/bomb < outputs/stdin-secret-202500130002.txt
```

### 3.2 从空目录配置的通用方法

在 Ubuntu/WSL 的 Linux 终端执行：

```bash
sudo apt update
sudo apt install qemu-user gdb-multiarch binutils-mipsel-linux-gnu file
```

将附件复制到一个实验目录，并把可执行文件改名为 `bomb`、反汇编改名为 `bomb.dump`：

```bash
chmod +x bomb
file bomb
mipsel-linux-gnu-readelf -h bomb
mipsel-linux-gnu-readelf -l bomb
mipsel-linux-gnu-objdump -d bomb > bomb.actual.dump
```

本文件为小端，应选 `qemu-mipsel`。`readelf -l` 显示需要 `/lib/ld.so.1`，因此还要提供 MIPS 运行库。

若软件源提供交叉运行库，可以安装：

```bash
sudo apt install libc6-mipsel-cross
test -f /usr/mipsel-linux-gnu/lib/ld.so.1
qemu-mipsel -L /usr/mipsel-linux-gnu ./bomb
```

若系统软件源没有该包，可使用本次实际验证过的局部解压方式：

```bash
curl -fL https://deb.debian.org/debian/pool/main/c/cross-toolchain-base-mipsen/libc6-mipsel-cross_2.36-8cross2_all.deb -o libc6-mipsel-cross_2.36-8cross2_all.deb
sha256sum libc6-mipsel-cross_2.36-8cross2_all.deb
dpkg-deb -x libc6-mipsel-cross_2.36-8cross2_all.deb mips-root
export MIPS_SYSROOT="$PWD/mips-root/usr/mipsel-linux-gnu"
test -f "$MIPS_SYSROOT/lib/ld.so.1"
qemu-mipsel -L "$MIPS_SYSROOT" ./bomb
```

本次下载文件的 SHA-256 为：

```text
3d122fdb4c759f2ac31feefac76c2a0d957917568c0f7177e57f7ae627bb1c82
```

`-L` 指向目标程序的库目录前缀，其中应存在 `lib/ld.so.1`；不能用宿主 x86 的 libc 替代。显式调用 QEMU 即可运行本实验，不需要自动识别可执行文件的 binfmt 设置，也不需要编译源代码的交叉 GCC。

## 4. GDB 与 QEMU 双终端调试

下面的通用命令假定当前目录内有 `bomb`，并且已按上一节设置好 MIPS_SYSROOT。

终端 A：

```bash
qemu-mipsel -L "$MIPS_SYSROOT" -g 12345 ./bomb
```

QEMU 此时等待调试器连接。终端 B 也进入同一个目录：

```bash
gdb-multiarch -q ./bomb
```

GDB 内执行：

```gdb
set pagination off
set architecture mips
set endian little
set sysroot /你的实验目录/mips-root/usr/mipsel-linux-gnu
target remote 127.0.0.1:12345
display/i $pc
break *0x4021f0
break *0x400d8c
continue
```

`set sysroot` 的路径要替换成实际绝对路径；GDB 内不能直接假设会展开 Linux shell 的 `$MIPS_SYSROOT`。当前任务也可使用已经准备好的启动文件，见本节末。

本次曾实际遇到 `Truncated register 36 in remote 'g' packet`：ELF 带有 mips3 标志，GDB 的自动架构选择与 qemu-mipsel 暴露的寄存器宽度不匹配；连接前明确 `set architecture mips` 后解决。

连接后使用 `continue`，不要执行 `run`。`target remote` 模式不支持用 `run` 创建这个远程进程，进程已经由终端 A 的 QEMU 建立。要重新开始，终止旧的被调试进程，重新执行终端 A 的 QEMU 命令，再重新连接 GDB。

交互输入填在终端 A；反汇编、断点和寄存器命令填在终端 B。命中 `explode_bomb` 入口时，说明当前输入会失败；断点只是阻止继续进入函数，不能算作通过。修正答案后从头重跑。

当前任务目录内可直接重现调试：

终端 A：

```bash
cd /mnt/c/Users/LYW/Documents/Codex/2026-10-25/referenced-chatgpt-conversation-this-is-an
qemu-mipsel -L work/mips-root/usr/mipsel-linux-gnu -g 12345 work/bomb < outputs/stdin-202500130002.txt
```

终端 B：

```bash
cd /mnt/c/Users/LYW/Documents/Codex/2026-10-25/referenced-chatgpt-conversation-this-is-an
gdb-multiarch -q -x outputs/debug-bomb.gdb
```

进入 GDB 后执行 `continue`，程序将停在第 1 关字符串比较前。重定向输入适合反复复现；想练习手工输入时去掉终端 A 命令末尾的重定向。

常用命令：

| 命令 | 用途 |
|---|---|
| `disassemble phase_2` | 查看整关汇编 |
| `x/8i $pc` | 查看当前及接下来的指令 |
| `info registers a0 a1 v0 sp s8 ra pc` | 查看关键寄存器 |
| `x/s $a0` | 把 a0 指向的内存解释为字符串 |
| `x/6dw $s8+28` | 读取六个十进制 32 位整数 |
| `x/3xw 0x413130` | 读取三个十六进制 32 位字 |
| `p/d $v0` | 按十进制打印寄存器 |
| `si` | 单步执行，进入调用 |
| `ni` | 按机器指令步进，遇到调用时跨过函数 |
| `finish` | 执行到当前函数返回 |
| `tbreak *0x401374` | 设置一次性地址断点 |
| `continue` | 执行到下一断点或退出 |
| `info breakpoints` | 查看断点编号 |
| `disable 2` / `delete 2` | 禁用或删除指定断点 |

断点停住时，PC 指向的那条指令尚未执行。`x/s $a0` 读取字符串，而 `p/x $a0` 只显示地址。`x/6dw` 中 6 是数量、d 是十进制、w 是 4 字节。

## 5. 读汇编前先掌握的 MIPS 规则

本程序使用 o32 调用约定：`a0`～`a3` 传前四个参数，更多参数在栈上；`v0` 通常保存返回值；`sp` 指向栈，`s8` 在本程序中作为帧指针（常见别名 fp）；`ra` 保存返回位置。`t9` 常用于间接函数调用，`gp` 配合 GOT 访问全局对象和动态函数。

| 指令 | 在本实验中的含义 |
|---|---|
| `lui v0,0x40` | 令 v0=0x00400000 |
| `addiu a1,v0,10092` | a1=v0+10092；立即数符号扩展，不触发有符号溢出异常 |
| `lw v0,24(s8)` | 从 s8+24 读 4 字节 |
| `sw a0,32(s8)` | 把 a0 中的 4 字节值存到指定位置 |
| `lb` / `lbu` | 读一个字节，分别符号扩展/零扩展 |
| `sb` | 存一个字节 |
| `sll v0,v0,2` | 左移 2 位，常用于计算 4 字节数组元素偏移 |
| `slt` / `slti` | 有符号小于比较，结果为 0 或 1 |
| `sltu` / `sltiu` | 无符号小于比较 |
| `andi v0,v0,0xf` | 取低 4 位 |
| `mult a0,v0; mflo a0` | 相乘并取乘积低 32 位 |
| `beq` / `bne` | 相等/不等时跳转 |
| `beqz` / `bnez` | 为 0/不为 0 时跳转 |
| `bgtz` | 按有符号数比较，大于 0 时跳转 |
| `jal 地址` | 直接调用；返回地址通常为该指令地址+8 |
| `jalr t9` | 调用 t9 指向的函数 |
| `jr ra` | 返回调用者 |

本程序这些普通分支、调用、返回后都有分支延迟槽，紧跟的一条指令也要纳入分析。常见延迟槽是 `nop`，但不能认为所有分支后面的指令都可以忽略。GDB 的一次步进可能同时处理分支和延迟槽，随时用 `x/i $pc` 确认停止位置。特别不推荐把断点设在 `jal` 后的延迟槽上来推断“调用是否已经完成”。

手册问为什么 `sw a0` 后又 `lw a0`：本函数把传入的字符串指针保存到栈上的参数保存区，再加载使用；这是编译器生成的保存/重载操作。这里保存的是地址，字符串本身没有被复制。不能把所有这类保存重载都理解成算法要求。

推荐每关固定做五件事：找输入解析调用、记录栈偏移、找 explode_bomb 的前驱条件、写成等价逻辑、最后读取运行时值验证。

## 6. 学号如何参与计算

`main` 先用 `scanf("%s", ID_num_Raw)` 从标准输入读学号，然后将最后 12 个字符转成整数，写入 `ID_num[0..11]`。对你的 12 位学号，最终顺序就是从左到右：

```text
下标： 0 1 2 3 4 5 6 7 8 9 10 11
数字： 2 0 2 5 0 0 1 3 0 0  0  2
```

GDB 实测命令及结果：

```gdb
x/12dw 0x413264
```

```text
2 0 2 5 0 0 1 3 0 0 0 2
```

`gp=0x41b190` 时，`lw v0,-32660(gp)` 从 GOT 中读出的值是 `0x413264`，即 ID_num 的地址；之后 `lw v0,44(v0)` 才读取 `ID_num[11]`，因为 44=11×4。要区分“先取全局指针”和“再取数组元素”。

第 2 关使用末尾五个数字；第 3 关乘数使用末位 2；第 4、6 关按末位奇偶选择条件。因此手册示范的学号不能用于推导你的全部答案。

## 7. phase_1：字符串比较

入口：`0x400d6c`。关键代码：

```asm
0x400d84: lui   v0,0x40
0x400d88: addiu a1,v0,10092
0x400d8c: jal   0x401cf8 <strings_not_equal>
0x400d90: nop
0x400d94: beqz  v0,0x400da4
0x400d9c: jal   0x4021f0 <explode_bomb>
```

10092=0x276c，故 a1=0x0040276c。a0 是输入字符串地址。`strings_not_equal` 相同返回 0，`beqz` 正好跳过爆炸调用。等价逻辑：

```c
if (strings_not_equal(input, "Let's begin now!"))
    explode_bomb();
```

调试：在启动时设置 `break *0x400d8c`，继续执行，并在 QEMU 终端输入学号和第 1 关字符串。停住后：

```gdb
x/s $a0
x/s $a1
x/s 0x40276c
tbreak *0x400d94
continue
p/d $v0
```

正确输入时两个字符串都为 `Let's begin now!`，调用后 v0=0。手册中的这个字符串恰好与实际文件一致；结论是从 ELF 和运行状态确认的，不能仅凭示例文字照抄。

手册建议 `b *0x400d90`，这个地址实际是调用的延迟槽。为了明确观察调用前参数，建议使用 `0x400d8c`；为了观察调用后返回值，用 `0x400d94`。

## 8. phase_2：学号决定的递推

入口 `0x400dbc`；`read_six_numbers` 把六个整数写到 `s8+28` 开始的连续空间。`0x400dfc` 要求第一个数等于 1。

`0x400e20`～`0x400e84` 的循环先取前一个输入，再计算 `12-i`，读取相应学号数字，相乘，与当前输入比较。等价逻辑（无溢出的小数情形）：

```c
if (a[0] != 1) explode_bomb();
for (int i = 1; i < 6; ++i)
    if (a[i] != a[i-1] * ID_num[12-i]) explode_bomb();
```

你的乘数依次是：

| i | 学号元素 | 乘数 | 计算出的 a[i] |
|---|---|---:|---:|
| 0 | 首项直接要求 | — | 1 |
| 1 | ID_num[11] | 2 | 1×2=2 |
| 2 | ID_num[10] | 0 | 2×0=0 |
| 3 | ID_num[9] | 0 | 0×0=0 |
| 4 | ID_num[8] | 0 | 0×0=0 |
| 5 | ID_num[7] | 3 | 0×3=0 |

答案为 `1 2 0 0 0 0`。这不是固定的阶乘或倍增数列。

运行前设置下列断点，按实际流程继续：

```gdb
break *0x400df4
break *0x400e84
continue
```

在 0x400df4 停住时执行 `x/6dw $s8+28`。在 0x400e84 停住时：

```gdb
p/d *(int*)($s8+24)
p/d $a0
p/d $v0
```

三者分别为循环下标、计算出的期望值、当前输入值。连续五次停住，后两项都应相等，实测为 2、0、0、0、0。

## 9. phase_3：sscanf、跳转表与分支贯穿

入口 `0x400ed4`。0x402780 的格式字符串为 `%d %c %d`，顺序是“整数编号、字符、整数值”。不是两个整数。

解析结果位置：

```text
s8+44：编号 selector
s8+40：字符 ch（只读一个字节）
s8+36：整数 x
s8+32：该分支要求的字符
```

sscanf 的五个参数为输入串、格式串、编号地址、字符地址、整数地址。前四个在 a0～a3，第五个放在 sp+16；理解这一点就能正确判断解析出的字段顺序。

解析后要求转换项数至少 3。之后使用 `sltiu ...,8` 检查编号，以无符号数解释，因此负编号也会失败。合法范围为 0～7。

跳转表在 `0x40278c`，每项 4 字节：

```gdb
x/s 0x402780
x/8xw 0x40278c
```

程序通过 `table[selector]` 取分支地址，再执行 `jr v0`。这时的 jr 是间接跳转，不是函数返回。

各分支约束如下，乘积均取低 32 位：

| selector | 分支地址 | 字符要求 | 数值约束 |
|---:|---|---|---|
| 0 | 0x400f7c | q | 2×x=777 |
| 1 | 0x400fc0 | b | 2×x=214 |
| 2 | 0x401004 | b | 2×x=755 |
| 3 | 0x401048 | k | 2×x=0 |
| 4 | 0x401088 | o | 2×x=228 |
| 5 | 0x4010cc | t | 2×x=513 |
| 6 | 0x401110 | 先 v，随后被改成 b | 先要求 2×x=780，又要求同一乘积=824 |
| 7 | 0x40114c | b | 2×x=824 |

表中的 2 来自你的学号末位。0、2、5 分支要求偶数乘积等于奇数，不可能；分支 6 成功通过第一处比较后会进入分支 7 的检查，两个不同常数无法同时满足，所以也不可用。这是本二进制真实存在的分支贯穿，不能按模板替它补一个 break。

推荐答案 `3 k 0`，因为 x=0 明确满足零乘积。已验证的其他简单答案为 `1 b 107`、`4 o 114`、`7 b 412`。

调试时，在运行前设断点：

```gdb
break *0x400f30
break *0x4011f8
continue
```

在 0x400f30 处，尚未执行 slti，v0 仍是 sscanf 的返回值：

```gdb
p/d $v0
x/wd $s8+44
x/c $s8+40
x/wd $s8+36
```

输入 `3 k 0` 时依次可见 3 项转换、编号 3、字符 k、整数 0。在 0x4011f8 处用 `x/c $s8+32` 和 `x/c $s8+40` 比较要求的字符与输入字符。二者均为 k。

不要先执行 `slti` 再把 v0 当 sscanf 的原始返回值，它已经被覆盖成布尔结果了。

## 10. phase_4：递归数列，不要套用其他版本的 func4

入口 `0x4012bc`，输入格式 `%d`，要求成功读入一个正整数。

实际 `func4` 位于 `0x401230`：小于 2 时返回 1；否则递归计算 n-1 和 n-2，将两个结果相加：

```c
int func4(int n) {
    if (n < 2) return 1;
    return func4(n-1) + func4(n-2);
}
```

对应值：

```text
n        0  1  2  3  4  5   6   7
func4(n) 1  1  2  3  5  8  13  21
```

phase_4 从 `ID_num[11]` 取低 1 位，末位奇数要求结果 8，末位偶数要求结果 13。你的末位是 2，因此使用后一个分支，取 n=6，答案为 `6`。这里给出的是已验证的小整数解，不把它扩展成对所有 32 位溢出行为的唯一性断言。

GDB 可在 `0x4013b4` 停下，这是偶数分支调用 func4 返回后、尚未覆盖返回值的位置：

```gdb
break *0x4013b4
continue
p/d *(int*)($s8+24)
p/d $v0
```

实际看到输入 6，返回值 13。若想跟进递归，可在 0x4013a8 调用处使用 `si`；只想看返回结果，则使用 `ni` 或返回地址断点。

## 11. phase_5：字符低四位映射

入口 `0x4013e8`。首先要求输入长度恰好 6，然后每个输入字节取低 4 位作为索引，在查找表里取字符；生成的字符串必须是 `giants`。

```c
if (string_length(input) != 6) explode_bomb();
for (int i=0; i<6; ++i)
    out[i] = table[(unsigned char)input[i] & 0x0f];
out[6] = '\0';
if (strings_not_equal(out, "giants")) explode_bomb();
```

查找表起始地址 `0x4130ec`，有效 16 个字符为：

```text
索引： 0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15
字符： i s r v e a w h o b  p  n  u  t  f  g
```

GDB 建议执行 `x/16cb 0x4130ec`，准确读取 16 个字节。目标字符串在 0x4027b0，可用 `x/s 0x4027b0`。

要生成 `g i a n t s`，需要低四位为：

```text
15 0 5 11 13 1
```

可选字符及计算：

| 输入字符 | ASCII 十六进制 | 与 0x0f 相与 | 输出 |
|---|---|---:|---|
| o | 0x6f | 15 | g |
| p | 0x70 | 0 | i |
| e | 0x65 | 5 | a |
| k | 0x6b | 11 | n |
| m | 0x6d | 13 | t |
| q | 0x71 | 1 | s |

所以 `opekmq` 是一组正确答案。由于只检查低四位，答案不唯一。

在 0x4014d0 的比较调用前停住：

```gdb
break *0x4014d0
continue
x/s $a0
x/s $a1
```

实际两者均为 `giants`。此时 a0 已是转换后的栈上字符串，不再是原始输入地址。

## 12. phase_6：按学号奇偶重排链表

入口 `0x401500`。这关可拆为四个独立条件：

1. 读入六个整数，每个在 1～6 之间。
2. 检查六个整数互不相同，因此它们构成 1～6 的排列。
3. 每个数表示“从原链表头走到第几个结点”，选出结点后按输入顺序重连。
4. 按学号末位奇偶检查结点 value 的顺序。

从 `lw ...,8(结点地址)` 可知 next 指针在 +8；从 `lw ...,0(结点地址)` 可知用于比较的值在 +0。本文件每个结点有三个 4 字节字段：

```c
struct Node {
    int value;
    int index;
    struct Node *next;
};
```

实际结点：

| 原链表位置/编号 | 地址 | value | 初始 next |
|---:|---|---:|---|
| 1 | 0x413130 | 253 | 0x413124 |
| 2 | 0x413124 | 725 | 0x413118 |
| 3 | 0x413118 | 301 | 0x41310c |
| 4 | 0x41310c | 997 | 0x413100 |
| 5 | 0x413100 | 212 | 0x413080 |
| 6 | 0x413080 | 432 | 0 |

注意内存地址不是按编号递增，node6 也不与 node5 紧邻，因此不要直接连续读取 18 个字当作完整链表。

在重连之前停住，比如 `0x401540`，沿 next 验证原始链表：

```gdb
break *0x401540
continue
set $node = 0x413130
set $i = 0
while $i < 6
  x/3xw $node
  set $node = *(unsigned int*)($node+8)
  set $i = $i+1
end
```

编号取决于原链表位置，这里恰好与 index 字段一致。输入后没有“7 减输入数字”这一变换；要以本文件实际循环为准。

末位奇数时，0x4017f8 计算 `current.value < next.value`，若为真则失败，因此要求不增；末位偶数时，0x40183c 计算 `next.value < current.value`，若为真则失败，因此要求不减。

你的末位是偶数 2，需升序：

```text
212 < 253 < 301 < 432 < 725 < 997
 5     1     3     6     2     4
```

答案 `5 1 3 6 2 4`。若换成末位奇数的学号，这个文件的相应降序答案为 `4 2 6 3 1 5`。

在 `0x40179c` 停住时重连已经完成，可从 `*(unsigned int*)($s8+60)` 取得新链表头，再按 +8 逐个访问。实际观察到新链表编号 5→1→3→6→2→4，最后 next=0，各值依次递增。再次调试本关应从新进程开始，以恢复原链表。

## 13. 隐藏关：触发条件与树搜索编码

`phase_defused` 位于 `0x402264`。当读入的阶段行数为 6 时，它取 `input_strings+240`，其中每行槽位为 80 字节，240=3×80，恰好是第 4 关那一行（从 0 编号为 3）。它用 `%d %s` 再解析该行，检查第二项是否为 `austinpowers`。

因此将第 4 关从：

```text
6
```

换成：

```text
6 austinpowers
```

phase_4 的 `%d` 仍只读一个整数，后面的单词保留在原输入行中；六关通过后 phase_defused 的重新解析可以看到这个单词，从而调用 secret_phase。单词放在第 4 关同一行，不是第 6 关之后单独输入。

secret_phase 读取一个十进制数 x，检查 `(unsigned)(x-1)<1001`，对通常整数输入等价于 1≤x≤1001；调用 `fun7(根结点,x)` 后要求返回值 7。

树结点布局为 value、left、right，各占 4 字节。fun7 的实际逻辑：

```c
int fun7(Node *p, int x) {
    if (p == NULL) return -1;
    if (x < p->value) return 2 * fun7(p->left, x);
    if (x > p->value) return 2 * fun7(p->right, x) + 1;
    return 0;
}
```

实际根结点 `0x413184` 的值为 36，右孩子为 50，再右为 107，再右为 1001：

```text
36 --右--> 50 --右--> 107 --右--> 1001
```

到 1001 时返回 0，逐层回溯得到 1、3、7，且 1001 在范围内，因此隐藏关输入 `1001`。

GDB 可用 `x/3xw 0x413184` 读取根，再按照 +8 逐个追踪右孩子。在 0x401a28 停住可看到 v0=7。本次实际隐藏关日志出现：

```text
Curses, you've found the secret phase!
But finding it and solving it are quite different...
Wow! You've defused the secret stage!
Congratulations! You've defused the bomb!
```

## 14. 两种输入文件方式一定分清

方式 A：把“学号 + 六关”全部作为标准输入：

```bash
qemu-mipsel -L "$MIPS_SYSROOT" ./bomb < stdin-202500130002.txt
```

文件应为：

```text
202500130002
Let's begin now!
1 2 0 0 0 0
3 k 0
6
opekmq
5 1 3 6 2 4
```

方式 B：将“仅六关答案文件”作为程序参数：

```bash
qemu-mipsel -L "$MIPS_SYSROOT" ./bomb answers-202500130002.txt
```

此时仍需在终端输入学号 `202500130002`。因为 main 的学号读取直接来自标准输入，而 phase 的读取使用 infile。也可以：

```bash
printf '202500130002\n' | qemu-mipsel -L "$MIPS_SYSROOT" ./bomb answers-202500130002.txt
```

不要把含学号的完整输入文件作为 bomb 的参数，否则第 1 关会把学号当成字符串答案读取。

使用 LF 换行，文件最后也保留换行。本程序 read_line 去掉输入行最后一个字节的方式，默认末尾就是换行符；没有末尾换行会损失最后一个有效字符，CRLF 可能残留回车影响精确字符串比较。配套文本均已按 ASCII、LF 写入并实际运行验证。

## 15. 常见错误与实验记录建议

| 现象 | 原因与处理 |
|---|---|
| `Could not open '/lib/ld.so.1'` | 缺 MIPS 动态运行库或 -L 指错路径；确认前缀下有 lib/ld.so.1 |
| `Exec format error` | 使用 qemu-mipsel 显式运行 ELF |
| `Truncated register ... remote 'g' packet` | 本文件连接前执行 set architecture mips、set endian little |
| `The target does not support run` | target remote 模式执行 continue；重跑需重新启动 QEMU |
| `No debugging symbols found` | 没有源码级调试信息；本文件仍保留 phase 等函数符号，可用 disassemble 和地址断点 |
| 第 2、4、6 关照抄别人的答案失败 | 检查本次输入学号与 ID_num 数组 |
| 第 3 关按 6 v 390 失败 | 分支 6 后续贯穿到要求乘积 824 的检查 |
| 第一关字符串看起来相同却失败 | 核对 ASCII 单引号、空格、标点和残留回车 |
| 修改寄存器后看到“通关” | 只能证明调试器改动后的路径，不是原程序正确输入验证 |

每关实验记录建议保留：解析格式、变量偏移、关键分支及地址、等价逻辑、输入推导、实际比较值、正常通关输出。这里是帮助说明推导的记录方式；课程正式提交要求仍以老师发布内容为准。

资料：

- QEMU 官方用户态模拟器说明：https://www.qemu.org/docs/master/user/main.html
- GDB 官方远程连接说明：https://sourceware.org/gdb/current/onlinedocs/gdb.html/Connecting.html
- GDB 官方内存查看说明：https://sourceware.org/gdb/current/onlinedocs/gdb.html/Memory.html
- Debian 交叉运行库目录：https://deb.debian.org/debian/pool/main/c/cross-toolchain-base-mipsen/

以上软件用法参考官方文档；关卡常量、地址、答案和通关判断来自用户实际二进制及本次运行记录。
