#!/usr/bin/env python3
"""
迷你 MIPS 汇编器 + benchmark 生成器（实验四 拓展 4.3）。

生成的 .x 文件格式与 inputs/*/*.x 相同：每行一个 32 位十六进制指令字。
只实现了写 benchmark 需要的那几条指令，寄存器直接用数字。
用法:  python mkbench.py          # 在本目录生成所有 benchmark
"""
import os

MASK = 0xFFFFFFFF


def R(op, rs, rt, rd, shamt, funct):
    return (op << 26) | (rs << 21) | (rt << 16) | (rd << 11) | (shamt << 6) | funct


def I(op, rs, rt, imm):
    return (op << 26) | (rs << 21) | (rt << 16) | (imm & 0xFFFF)


class Asm:
    def __init__(self):
        self.items = []   # ("w", 指令字) 或 ("b", (op, rs, rt, 目标标签))
        self.labels = {}

    def label(self, name):
        self.labels[name] = len(self.items)

    def emit(self, word):
        self.items.append(("w", word & MASK))

    # ---- 指令 ----
    def addu(self, rd, rs, rt): self.emit(R(0, rs, rt, rd, 0, 0x21))
    def xor(self, rd, rs, rt):  self.emit(R(0, rs, rt, rd, 0, 0x26))
    def sll(self, rd, rt, sa):  self.emit(R(0, 0, rt, rd, sa, 0x00))
    def srl(self, rd, rt, sa):  self.emit(R(0, 0, rt, rd, sa, 0x02))
    def addiu(self, rt, rs, imm): self.emit(I(0x09, rs, rt, imm))
    def andi(self, rt, rs, imm):  self.emit(I(0x0C, rs, rt, imm))
    def ori(self, rt, rs, imm):   self.emit(I(0x0D, rs, rt, imm))
    def lui(self, rt, imm):       self.emit(I(0x0F, 0, rt, imm))
    def lw(self, rt, off, rs):    self.emit(I(0x23, rs, rt, off))
    def sw(self, rt, off, rs):    self.emit(I(0x2B, rs, rt, off))
    def syscall(self): self.emit(0x0C)

    def li(self, rt, value):
        value &= MASK
        self.lui(rt, value >> 16)
        if value & 0xFFFF:
            self.ori(rt, rt, value & 0xFFFF)

    def bne(self, rs, rt, target): self.items.append(("b", (0x05, rs, rt, target)))

    def exit(self):
        self.addiu(2, 0, 10)
        self.syscall()

    def words(self):
        out = []
        for pc, (kind, p) in enumerate(self.items):
            if kind == "w":
                out.append(p)
            else:
                op, rs, rt, target = p
                out.append(I(op, rs, rt, self.labels[target] - (pc + 1)))  # 相对 PC+4 的字偏移
        return out

    def save(self, path):
        with open(path, "w") as f:
            for w in self.words():
                f.write("%08x\n" % w)


BASE = 0x10000000


def stream(words, stride_words, passes, store=False):
    """按固定步长访问 words 个字，重复 passes 遍。步长 1 个字 = 连续访问。"""
    a = Asm()
    a.li(8, BASE)
    a.li(10, passes)
    a.label("outer")
    a.addu(9, 8, 0)
    a.li(11, words // stride_words)
    a.label("inner")
    a.lw(12, 0, 9)
    a.addu(13, 13, 12)
    if store:
        a.sw(13, 0, 9)
    a.addiu(9, 9, 4 * stride_words)
    a.addiu(11, 11, -1)
    a.bne(11, 0, "inner")
    a.addiu(10, 10, -1)
    a.bne(10, 0, "outer")
    a.exit()
    return a


def rand_access(words, iters):
    """xorshift32 产生伪随机下标，随机读写 words 个字（words 为 2 的幂且 <= 65536）。"""
    assert words & (words - 1) == 0 and words <= 65536
    a = Asm()
    a.li(8, BASE)
    a.li(14, 2463534242)          # xorshift 状态
    a.li(11, iters)
    a.label("loop")
    a.sll(15, 14, 13); a.xor(14, 14, 15)
    a.srl(15, 14, 17); a.xor(14, 14, 15)
    a.sll(15, 14, 5);  a.xor(14, 14, 15)
    a.andi(16, 14, words - 1)
    a.sll(16, 16, 2)
    a.addu(16, 16, 8)
    a.lw(12, 0, 16)
    a.addu(13, 13, 12)
    a.sw(13, 0, 16)
    a.addiu(11, 11, -1)
    a.bne(11, 0, "loop")
    a.exit()
    return a


def conflict(nblocks, stride_bytes, rounds):
    """轮流访问 nblocks 个相隔 stride_bytes 的地址：stride 取 8KB 时它们全落在 D-Cache 的同一组。"""
    assert stride_bytes < 32768
    a = Asm()
    a.li(8, BASE)
    a.li(10, rounds)
    a.label("outer")
    a.addu(9, 8, 0)
    a.li(11, nblocks)
    a.label("inner")
    a.lw(12, 0, 9)
    a.addu(13, 13, 12)
    a.addiu(9, 9, stride_bytes)
    a.addiu(11, 11, -1)
    a.bne(11, 0, "inner")
    a.addiu(10, 10, -1)
    a.bne(10, 0, "outer")
    a.exit()
    return a


def bigloop(body_insts, rounds):
    """一个 body_insts 条指令的循环体（纯 ALU），测试 I-Cache 容量。"""
    a = Asm()
    a.li(10, rounds)
    a.label("loop")
    for _ in range(body_insts):
        a.addu(13, 13, 10)
    a.addiu(10, 10, -1)
    a.bne(10, 0, "loop")
    a.exit()
    return a


BENCHES = {
    # 数据 cache：工作集 小于 / 等于 / 大于 64KB
    "seq_16k":      lambda: stream(4096, 1, 16),
    "seq_64k":      lambda: stream(16384, 1, 8),
    "seq_256k":     lambda: stream(65536, 1, 4),
    "seq_st_64k":   lambda: stream(16384, 1, 8, store=True),
    # 步长 = 一个块（32B）：每次访问换一个新块，没有空间局部性
    "stride32_64k": lambda: stream(16384, 8, 16),
    "rand_16k":     lambda: rand_access(4096, 40000),
    "rand_64k":     lambda: rand_access(16384, 40000),
    "rand_256k":    lambda: rand_access(65536, 40000),
    # 组冲突：16 个块都映射到同一组（8 路放不下）
    "conflict16":   lambda: conflict(16, 8192, 2000),
    "conflict8":    lambda: conflict(8, 8192, 2000),
    # 指令 cache：循环体 6KB（放得下）/ 12KB（放不下）
    "iloop_6k":     lambda: bigloop(1500, 40),
    "iloop_12k":    lambda: bigloop(3000, 40),
}

if __name__ == "__main__":
    here = os.path.dirname(os.path.abspath(__file__))
    for name, fn in BENCHES.items():
        fn().save(os.path.join(here, name + ".x"))
        print("generated", name + ".x")
