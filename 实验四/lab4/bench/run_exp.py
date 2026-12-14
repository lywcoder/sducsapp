#!/usr/bin/env python3
"""
拓展实验 4.1 / 4.2 / 4.3：改变 cache 参数、替换策略、索引哈希，统计总周期数。
先 python mkbench.py 生成 benchmark，再在 lab4 目录下 make 出 sim，然后
    python bench/run_exp.py            # 输出 Markdown 表格
参数通过环境变量传给 sim（见 src/cache.c 的注释）。
"""
import glob, os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

LAB = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SIM = os.path.join(LAB, "sim.exe" if os.name == "nt" else "sim")


def run(prog, **env):
    e = dict(os.environ)
    e.update({k: str(v) for k, v in env.items()})
    out = subprocess.run([SIM, prog], input=b"go\nrdump\nquit\n", capture_output=True, env=e, cwd=LAB).stdout.decode()
    cyc = int(re.search(r"^Cycles:\s*(\d+)", out, re.M).group(1))
    caches = re.findall(r"(I-CACHE|D-CACHE)\s+accesses = (\d+)\s+hit\s+= (\d+)\s+miss\s+= (\d+)", out)
    st = {n: (int(a), int(h), int(m)) for n, a, h, m in caches}
    return cyc, st


def table(title, header, rows):
    print("\n### " + title + "\n")
    print("| " + " | ".join(header) + " |")
    print("|" + "---|" * len(header))
    for r in rows:
        print("| " + " | ".join(str(x) for x in r) + " |")


def sweep(title, progs, param_name, values, make_env, show="cycles"):
    jobs = [(p, v) for p in progs for v in values]
    with ThreadPoolExecutor(8) as ex:
        res = list(ex.map(lambda j: run(os.path.join("bench", j[0] + ".x"), **make_env(j[1])), jobs))
    rows = []
    for pi, p in enumerate(progs):
        row = [p]
        for vi, v in enumerate(values):
            cyc, st = res[pi * len(values) + vi]
            row.append(cyc)
        rows.append(row)
    table(title, ["benchmark \\ " + param_name] + [str(v) for v in values], rows)


if __name__ == "__main__":
    benches = sorted(os.path.basename(p)[:-2] for p in glob.glob(os.path.join(LAB, "bench", "*.x")))
    official = ["inputs/cache/test1", "inputs/long/fibonacci", "inputs/long/primes", "inputs/long/repmovs"]

    # 1. 有 / 无 cache
    progs = [os.path.join("bench", b) for b in benches] + official
    with ThreadPoolExecutor(8) as ex:
        with_c = list(ex.map(lambda p: run(p + ".x"), progs))
        without = list(ex.map(lambda p: run(p + ".x", LAB4_NOCACHE=1), progs))
    rows = []
    for p, (c1, s1), (c0, _) in zip(progs, with_c, without):
        di = s1.get("D-CACHE", (0, 0, 0))
        ii = s1.get("I-CACHE", (0, 0, 0))
        rows.append([p.replace("\\", "/"), c0, c1, "%.2fx" % (c0 / c1),
                     "%.2f%%" % (100.0 * ii[2] / max(ii[1], 1)),
                     "%.2f%%" % (100.0 * di[2] / max(di[1], 1))])
    table("有 / 无 Cache（无 cache = 每次取指/访存都等 50 周期）",
          ["程序", "无 Cache 周期", "有 Cache 周期", "加速比", "I-Cache miss率", "D-Cache miss率"], rows)

    # 2. D-Cache 容量
    sweep("D-Cache 容量（8 路, 32B 块, LRU）", ["seq_64k", "rand_64k", "rand_256k", "seq_256k"], "容量(KB)",
          [8, 16, 32, 64, 128, 256], lambda v: {"LAB4_DSIZE": v * 1024})

    # 3. 块大小
    sweep("D-Cache 块大小（64KB, 8 路, LRU）", ["seq_64k", "stride32_64k", "rand_64k", "rand_256k"], "块(B)",
          [16, 32, 64, 128], lambda v: {"LAB4_DBLOCK": v})

    # 4. 相联度
    sweep("D-Cache 路数（64KB, 32B 块, LRU）", ["conflict8", "conflict16", "rand_64k", "seq_st_64k"], "路数",
          [1, 2, 4, 8, 16], lambda v: {"LAB4_DWAYS": v})

    # 5. 替换策略
    sweep("替换策略（D 8KB/8 路, I 默认；0=LRU 1=FIFO 2=RANDOM）", ["conflict16", "rand_16k", "seq_16k"], "策略",
          [0, 1, 2], lambda v: {"LAB4_POLICY": v, "LAB4_DSIZE": 8 * 1024})
    sweep("替换策略（I-Cache 8KB/4 路）", ["iloop_6k", "iloop_12k"], "策略",
          [0, 1, 2], lambda v: {"LAB4_POLICY": v})

    # 6. 索引哈希
    sweep("索引函数（0=直接取 Addr[12:5]；1=索引 xor tag 低位）", ["conflict16", "conflict8", "rand_64k", "seq_64k", "stride32_64k"], "索引",
          [0, 1], lambda v: {"LAB4_INDEX": v})
    sweep("I-Cache 索引函数", ["iloop_6k", "iloop_12k"], "索引", [0, 1], lambda v: {"LAB4_INDEX": v})
