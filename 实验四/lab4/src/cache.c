#include "cache.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Cache icache, dcache;

static int env_int(const char *name, int def)
{
    const char *s = getenv(name);
    return (s && *s) ? atoi(s) : def;
}

static int log2i(int x)
{
    int n = 0;
    while ((1 << n) < x) n++;
    return n;
}

void cache_init(Cache *c, const char *name, int size, int ways, int block)
{
    memset(c, 0, sizeof(*c));
    c->name = name;
    c->ways = ways;
    c->block_size = block;
    c->sets = size / (ways * block);
    c->block_bits = log2i(block);
    c->set_bits = log2i(c->sets);
    c->enabled = 1;
    c->lines = calloc((size_t)c->sets * c->ways, sizeof(Cache_Line)); /* calloc: 全部 valid = 0，即初始为空 */
}

/*
 * 默认值就是实验要求：
 *   I-Cache 8KB  4 路 32B 块 64 组  LRU  索引 = PC[10:5]
 *   D-Cache 64KB 8 路 32B 块 256 组 LRU  索引 = Addr[12:5]
 * 下面的环境变量只用于拓展实验（改参数、换策略），不设置时行为就是实验要求。
 *   LAB4_NOCACHE=1        关闭 cache
 *   LAB4_ISIZE/IWAYS/IBLOCK, LAB4_DSIZE/DWAYS/DBLOCK
 *   LAB4_POLICY=0/1/2     LRU / FIFO / RANDOM
 *   LAB4_INDEX=0/1        直接索引 / 异或哈希索引
 */
void cache_init_all(void)
{
    int policy = env_int("LAB4_POLICY", POLICY_LRU);
    int index = env_int("LAB4_INDEX", INDEX_PLAIN);
    int nocache = env_int("LAB4_NOCACHE", 0);

    cache_init(&icache, "I-CACHE", env_int("LAB4_ISIZE", 8 * 1024),
               env_int("LAB4_IWAYS", 4), env_int("LAB4_IBLOCK", 32));
    cache_init(&dcache, "D-CACHE", env_int("LAB4_DSIZE", 64 * 1024),
               env_int("LAB4_DWAYS", 8), env_int("LAB4_DBLOCK", 32));

    icache.policy = dcache.policy = policy;
    icache.index_mode = dcache.index_mode = index;
    icache.enabled = dcache.enabled = !nocache;
}

int cache_access(Cache *c, uint32_t addr)
{
    c->accesses++;
    c->clock++;

    if (!c->enabled) {
        c->misses++;
        return 0;
    }

    uint32_t block = addr >> c->block_bits;
    uint32_t set = block & (c->sets - 1);
    uint32_t tag = block >> c->set_bits;
    if (c->index_mode == INDEX_XOR)
        set = (set ^ tag) & (c->sets - 1); /* tag 不变，所以 (set,tag) 仍能唯一确定一个块 */

    Cache_Line *line = &c->lines[set * c->ways];

    /* 1. 在本组的所有路里找 tag 相同且 valid 的行 */
    for (int w = 0; w < c->ways; w++) {
        if (line[w].valid && line[w].tag == tag) {
            c->hits++;
            if (c->policy == POLICY_LRU)
                line[w].stamp = c->clock;
            return 1;
        }
    }

    /* 2. 未命中：优先用空行，否则按策略选牺牲者 */
    c->misses++;
    int victim = -1;
    for (int w = 0; w < c->ways; w++) {
        if (!line[w].valid) { victim = w; break; }
    }
    if (victim < 0) {
        c->evictions++;
        if (c->policy == POLICY_RANDOM) {
            victim = rand() % c->ways;
        } else { /* LRU 与 FIFO 都淘汰 stamp 最小的，区别只在命中时是否刷新 stamp */
            victim = 0;
            for (int w = 1; w < c->ways; w++)
                if (line[w].stamp < line[victim].stamp) victim = w;
        }
    }
    line[victim].valid = 1;
    line[victim].tag = tag;
    line[victim].stamp = c->clock;
    return 0;
}

int cache_ready(Cache *c, uint32_t addr, int no_stall)
{
    if (c->wait > 0) {              /* 还在等主存 */
        if (--c->wait == 0)
            c->replay = 1;
        return 0;
    }
    if (c->replay) {                /* 块已送到，重放这次访问 */
        c->replay = 0;
        if (!c->enabled)            /* 无 cache 时重放不查表，直接放行，否则会永远 miss */
            return 1;
    }
    if (cache_access(c, addr) || no_stall)
        return 1;
    c->wait = MEM_LATENCY;
    return 0;
}

static void print_one(const Cache *c)
{
    printf("\n%s\n", c->name);
    printf("  accesses = %llu\n", (unsigned long long)c->accesses);
    printf("  hit      = %llu\n", (unsigned long long)c->hits);
    printf("  miss     = %llu\n", (unsigned long long)c->misses);
    printf("  ratio    = %.4f\n", c->accesses ? (double)c->hits / c->accesses : 0.0);
}

void cache_print_stats(void)
{
    print_one(&icache);
    print_one(&dcache);
}
