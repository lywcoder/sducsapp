/*
 * problem4_example.c —— 供参考的示例源码（不需要编译）
 *
 * ★注意：本文件里的 cookie 种子（下面的 COOKIE_SEED）与 problem4.exe 中所用的
 *   不是同一个值，所以照着本文件算出来的金丝雀数不能直接拿去攻击 problem4.exe。
 *   本文件只是让你看清函数的逻辑：cookie 是怎么生成的、金丝雀怎么存栈又怎么比较、
 *   栈为什么可以被执行。
 *
 * 除此之外，本文件与 problem4.c 的逻辑完全一致。
 */
#include <stdio.h>
#include <stdlib.h>
#include <windows.h>

#define BUFLEN 64

// 栈 cookie 的种子（测试版换了一个，与 problem4.c 不同）
#define COOKIE_SEED 0x1122334455667788ULL

unsigned long long g_cookie = 0;

void* g_buffer_addr = NULL;

void hex2bytes(const char *hex_str, unsigned char *out_buf) {
    unsigned char high_nibble = 0;
    int is_high = 1;
    while (*hex_str != '\0') {
        char c = *hex_str;
        unsigned char value = 0;

        if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
            hex_str++;
            continue;
        }
        if (c >= '0' && c <= '9') value = c - '0';
        else if (c >= 'A' && c <= 'F') value = c - 'A' + 10;
        else if (c >= 'a' && c <= 'f') value = c - 'a' + 10;
        else {
            hex_str++;
            continue;
        }

        if (is_high) {
            high_nibble = value << 4;
            is_high = 0;
        } else {
            *out_buf = high_nibble | value;
            out_buf++;
            is_high = 1;
        }
        hex_str++;
    }
}

static void init_cookie(void) {
    g_cookie = COOKIE_SEED ^ (unsigned long long)(ULONG_PTR)&g_cookie;
}

/*
 * 绕过 DEP：把 p 所在的那一页内存改成"可读可写可执行"。
 * VirtualProtect 要求以页为单位，所以先把地址向下对齐到页边界，长度给一整页。
 */
static void make_page_executable(void *p) {
    SYSTEM_INFO si;
    DWORD old_protect = 0;
    ULONG_PTR page;

    GetSystemInfo(&si);
    page = (ULONG_PTR)p & ~(ULONG_PTR)(si.dwPageSize - 1);

    if (!VirtualProtect((LPVOID)page, si.dwPageSize, PAGE_EXECUTE_READWRITE, &old_protect)) {
        printf("[-] VirtualProtect 失败，错误码 %lu\n", GetLastError());
    }
}

//异常处理函数：测试版里它只是"兜底诊断"——
//如果把栈页改成可执行失败了，跳转仍然会被 DEP 拦住，就能靠它把情况打印出来
LONG WINAPI CheckJumpHandler(EXCEPTION_POINTERS* ExceptionInfo) {
    PEXCEPTION_RECORD er = ExceptionInfo->ExceptionRecord;

    // 只处理“访问违规”异常（也就是 DEP 引发的 0xC0000005）
    if (er->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && er->NumberParameters >= 2) {
        ULONG_PTR type = er->ExceptionInformation[0];   // 0=读, 1=写, 8=执行
        ULONG_PTR addr = er->ExceptionInformation[1];   // 出错的地址

        //如果是“执行违规”，且地址正好是本次buffer的首地址
        if (type == 8 && addr == (ULONG_PTR)g_buffer_addr) {
            printf("跳转成功，但无权限执行 (目标地址: %p)\n", (void*)addr);
            ExitProcess(0);
        }
    }
    //如果不是我们要抓的异常，继续交给系统处理
    return EXCEPTION_CONTINUE_SEARCH;
}

int attack(const char *user_input) {
    unsigned char buffer[BUFLEN];
    unsigned long long canary = g_cookie ^ (unsigned long long)(ULONG_PTR)__builtin_frame_address(0);

    //将本函数栈上 buffer 的地址存入全局变量，供异常处理函数使用
    g_buffer_addr = buffer;

    //★ 测试版的关键一步：把 buffer 所在的栈页改成可执行，绕过 DEP
    make_page_executable(buffer);

    hex2bytes(user_input, buffer);

    if (canary != (g_cookie ^ (unsigned long long)(ULONG_PTR)__builtin_frame_address(0))) {
        printf("[-] 金丝雀被破坏！攻击终止。\n");
        exit(1);
    }
    return 0;
}

void show_message(int result) {
    if (result == 1)
        printf("实验成功\n");
    else
        printf("实验失败\n");
}

int phase(const char *input) {
    int result = 0;
    result = attack(input);
    show_message(result);
    return result;
}

int main(int argc, char *argv[]) {
    SetConsoleOutputCP(65001);

    init_cookie();
    AddVectoredExceptionHandler(1, CheckJumpHandler);

    char input_buffer[4096] = {0};
    printf("=== Windows缓冲区溢出实验4 绕过金丝雀数+代码注入 ===\n");

    if (argc > 1) {
        FILE *fp = fopen(argv[1], "r");
        if (fp == NULL) { printf("文件打开失败\n"); return 1; }
        fgets(input_buffer, sizeof(input_buffer), fp);
        fclose(fp);
    } else {
        printf("请输入攻击字符串：\n");
        fgets(input_buffer, sizeof(input_buffer), stdin);
    }

    phase(input_buffer);
    return 0;
}
