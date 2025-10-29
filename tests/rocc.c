#include <stdio.h>
#include <stdint.h>

uint32_t s[16];
uint32_t d[16];


uint32_t test(uint32_t* src, uint32_t* dst) {
    uint32_t r;
    asm volatile("fence" ::: "memory");
    asm volatile(
        ".insn r 0xb, 0x7, 0x08, %0, %1, %2"
        : "=r" (r)
        : "r"(src), "r"(dst)
    );
    asm volatile("fence" ::: "memory");
    return r;
}

int main() {
    for (int i=0;i<16;i++) {
        s[i] = i+1;
    }
    printf("s: %p d: %p\n", s, d);
    printf("got %lu\n", test(s, d));
    for (int i=0;i<16;i++) {
        printf("%d ", d[i]);
    }
    puts("");

}
