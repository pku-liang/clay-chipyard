#include <stdint.h>

volatile uint32_t x[10] = {0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19};


__attribute__((noinline))
uint32_t sw_autoinc() {
    uint32_t r = 0;
    asm volatile("fence" ::: "memory");
    for (int i = 0; i < 10; i++) {
      r = x[i];
    }
    asm volatile("fence" ::: "memory");
    return r;
}

uint32_t hw_inc(volatile uint32_t* src, uint32_t en) {
    uint32_t r;
    asm volatile(
    ".insn r 0xb, 0x7, 0x0, %0, %1, %2"
    : "=r"(r) : "r"(src), "r"(en));
}

__attribute__((noinline))
uint32_t hw_autoinc() {
    register uint32_t r = 0;
    asm volatile("fence" ::: "memory");
    r = hw_inc(x, 1);
    r = hw_inc(x, 0);
    r = hw_inc(x, 0);
    r = hw_inc(x, 0);
    r = hw_inc(x, 0);
    r = hw_inc(x, 0);
    r = hw_inc(x, 0);
    r = hw_inc(x, 0);
    r = hw_inc(x, 0);
    r = hw_inc(x, 0);
    asm volatile("fence" ::: "memory");
    return r;
}



int main(void) {
  for (int i = 0; i < 10; i++) {
    sw_autoinc();

    hw_autoinc();
  }
  
  return 0;
}
