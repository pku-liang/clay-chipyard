#include <stdint.h>
#include <stdio.h>

__attribute__((noinline))
uint32_t sw_crc8(uint32_t x) {
    asm volatile("fence" ::: "memory");
    for (int i = 0; i < 8; i++)
      x = (x >> 1) ^ (0xEDB88320 & ~((x&1)-1));
    asm volatile("fence" ::: "memory");
    return x;
}


__attribute__((noinline))
uint32_t hw_crc8(uint32_t x) {
  uint32_t r;
    asm volatile("fence" ::: "memory");
    asm volatile(
    ".insn r 0xb, 0x7, 0x0, %0, %1, x0"
    : "=r"(r) : "r"(x));
    asm volatile("fence" ::: "memory");
  return r;
}

int main(void) {
  for (int i = 0; i < 10; i++) {
    volatile uint32_t x = 0x10;
    volatile uint32_t sw_result = sw_crc8(x);

    printf("sw_result %08lx\n", sw_result);

    volatile uint32_t hw_result = hw_crc8(x);

    printf("hw_result %08lx\n", hw_result);
  }
  
  return 0;
}
