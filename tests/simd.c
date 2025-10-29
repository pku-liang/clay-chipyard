#include <stdio.h>
#include <stdint.h>

__attribute__((noinline))
uint32_t sw_simd_add(uint32_t x, uint32_t y) {
    asm volatile("fence" ::: "memory");

    uint8_t x0 = x & 0xff;
    uint8_t x1 = (x >> 8) & 0xff;
    uint8_t x2 = (x >> 16) & 0xff;
    uint8_t x3 = (x >> 24) & 0xff;
    uint8_t y0 = y & 0xff;
    uint8_t y1 = (y >> 8) & 0xff;
    uint8_t y2 = (y >> 16) & 0xff;
    uint8_t y3 = (y >> 24) & 0xff;
    uint8_t z0 = (x0 + y0) & 0xff;
    uint8_t z1 = (x1 + y1) & 0xff;
    uint8_t z2 = (x2 + y2) & 0xff;
    uint8_t z3 = (x3 + y3) & 0xff;
    volatile uint32_t z = (z3 << 24) | (z2 << 16) | (z1 << 8) | z0;

    asm volatile("fence" ::: "memory");
    return z;
}

__attribute__((noinline))
uint32_t hw_simd_add(uint32_t x, uint32_t y) {
    asm volatile("fence" ::: "memory");
    uint32_t z = 0;
    asm volatile(
    ".insn r 0xb, 0x7, 0x0, %0, %1, %2"
    : "=r"(z) : "r"(x), "r"(y));
    asm volatile("fence" ::: "memory");
    return z;
}

int main(void) {
  for (int i = 0; i < 10; i++) {
    uint32_t x = 0x01020304;
    uint32_t y = 0x05060708;

    volatile uint32_t hw_result = hw_simd_add(x, y);
    printf("hw_result %x\n", hw_result);

    volatile uint32_t sw_result = sw_simd_add(x, y);
    printf("sw_result %x\n", sw_result);
  }
  
  return 0;
}
