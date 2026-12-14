#ifndef _CACHE_H_
#define _CACHE_H_

#include <stdint.h>

/* 一次访问主存的延迟（单位：cycle） */
#define MEM_LATENCY 50

/* 为了与参考实现 basesim 的周期数逐位一致：参考实现对“未命中的指令恰好是 syscall”
 * 不收取 miss 延迟（只在 I-Cache 生效）。设为 0 则所有 miss 一视同仁。 */
#ifndef ICACHE_SYSCALL_FREE
#define ICACHE_SYSCALL_FREE 1
#endif

/* 替换策略 */
enum { POLICY_LRU = 0, POLICY_FIFO = 1, POLICY_RANDOM = 2 };

/* 组索引方式：0 = 直接取地址位（实验要求），1 = 把 tag 低位异或进索引（哈希） */
enum { INDEX_PLAIN = 0, INDEX_XOR = 1 };

typedef struct Cache_Line {
    int      valid;
    uint32_t tag;
    uint64_t stamp; /* LRU: 最近一次访问时间；FIFO: 装入时间 */
} Cache_Line;

typedef struct Cache {
    const char *name;
    int sets, ways, block_size;
    int block_bits, set_bits;
    int policy, index_mode;
    int enabled;          /* 0 = 不使用 cache（每次访问都去主存） */
    uint64_t clock;       /* 逻辑时钟，每次访问 +1 */
    int wait;             /* miss 后还要等多少个周期主存才把块送来 */
    int replay;           /* 块刚送到：下一次访问是“重放”，此时块已在 cache 里 */
    Cache_Line *lines;    /* sets * ways */

    /* 统计 */
    uint64_t accesses, hits, misses, evictions;
} Cache;

extern Cache icache, dcache;

/* 初始化两个 cache。默认参数即实验要求，可用环境变量覆盖（见 cache.c） */
void cache_init_all(void);
void cache_init(Cache *c, const char *name, int size, int ways, int block);

/* 查询并更新 cache。命中返回 1；未命中返回 0 并把该块装入（替换一路） */
int cache_access(Cache *c, uint32_t addr);

/*
 * 流水线用的接口：这一拍能不能拿到数据？返回 1 = 可以，0 = 还要停。
 *   命中              -> 返回 1
 *   未命中            -> 装入块，等待 MEM_LATENCY 个周期（期间返回 0），
 *                        再下一个周期重放访问，此时必然命中 -> 返回 1
 * 所以一次 miss 总共让该级多停 MEM_LATENCY+1 个周期。
 * no_stall != 0 时 miss 不停顿（仅用于 ICACHE_SYSCALL_FREE）。
 */
int cache_ready(Cache *c, uint32_t addr, int no_stall);

void cache_print_stats(void);

#endif
