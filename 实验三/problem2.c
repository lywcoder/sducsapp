#include <stdio.h>
#include <stdlib.h>
#include <windows.h>

#define BUFLEN 64 // 缓冲区大小

void hex2bytes(const char *hex_str, unsigned char *out_buf) {
    unsigned char high_nibble = 0;
    int is_high = 1; // 标记当前是否为高4位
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

int attack(const char *user_input) {
    unsigned char buffer[BUFLEN];
    hex2bytes(user_input, buffer);
    return 0;
}


__attribute__((naked)) int win_function() {
    __asm__(
        "sub  $8, %rsp\n\t"
        "jmp  win_body\n\t"
    );
}

int win_body() {
    printf("实验成功\n");
    //这里可以写入劫持代码，本实验仅作教学未实际给出
    exit(0);
}

void show_message(int result) {
    if (result==1)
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
    char input_buffer[2048] = {0};

    printf("=== Windows缓冲区溢出实验2 劫持函数 ===\n");

    if (argc > 1) {
        FILE *fp = fopen(argv[1], "r");
        if (fp == NULL) {
            printf("错误：无法打开文件 %s\n", argv[1]);
            return 1;
        }
        fgets(input_buffer, sizeof(input_buffer), fp);
        fclose(fp);
    } else {
        printf("请输入攻击字符串（十六进制，空格分隔）：\n");
        fgets(input_buffer, sizeof(input_buffer), stdin);
    }

    phase(input_buffer);
    return 0;
}