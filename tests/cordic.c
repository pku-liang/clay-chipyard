#include <stdio.h>
#include <stdint.h>

__attribute__((noinline))
uint32_t sw_cordic(uint32_t in) {
    asm volatile("fence" ::: "memory");
    int32_t z = in;
    int32_t x = 19898;
    int32_t y = 0;
    int32_t thetas[8] = {1474560, 870484, 459940, 233473, 117189, 58652, 29333, 14667};
    for (int it = 0; it < 8; it++){
        int32_t x_ = x;
        int32_t y_ = y;
        x = z < 0 ? (x_ + (y_ >> it)) : (x_ - (y_ >> it));
        y = z < 0 ? (y_ - (x_ >> it)) : (y_ + (x_ >> it));
        z = z < 0 ? (z + thetas[it]) : (z - thetas[it]);
    }
    asm volatile("fence" ::: "memory");
    return y;
}

__attribute__((noinline))
uint32_t hw_cordic(uint32_t x) {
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
    volatile int x = 200;
    uint32_t hw_result = hw_cordic(x);
    printf("hw_result %lx\n", hw_result);

    volatile uint32_t sw_result = sw_cordic(x);
    printf("sw_result %lx\n", sw_result);

  }
  
  return 0;
}
