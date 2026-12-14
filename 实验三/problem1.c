#include <stdio.h>
#include <windows.h>

#define BUFLEN 64

// 结构体保证 student_id 紧跟在buffer之后
typedef struct {
    unsigned char buf[BUFLEN];
    long long student_id;      // 8 字节，紧接在 buf 后
} data_t;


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
        }
        else {
            *out_buf = high_nibble | value;
            out_buf++;
            is_high = 1;
        }
        hex_str++;
    }
}

//核心漏洞函数，写入数据到buffer时，会覆盖紧邻的student_id
int attack(const char *user_input) {
    data_t data;
    data.student_id = 0;
    hex2bytes(user_input, data.buf);
    printf("Student ID: %lld\n", data.student_id);
    if (data.student_id != 0) {
        return 1;
    } else {
        return 0;
    }
}

void show_message(int result) {
    if (result == 1)
        printf("实验成功\n");
    else
        printf("实验失败\n");
}

int phase(const char *input) {
    int result = attack(input);
    show_message(result);
    return result;
}

int main(int argc, char *argv[]) {
    SetConsoleOutputCP(65001);
    char input_buffer[2048] = {0};

    printf("=== Windows缓冲区溢出实验1 覆盖变量 ===\n");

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