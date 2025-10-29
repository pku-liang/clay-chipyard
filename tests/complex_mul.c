#include <stdio.h>
#include <stdint.h>


__attribute__((noinline))
extern uint32_t sw_cplx_mult(uint32_t a, uint32_t b) {
    asm volatile("fence" ::: "memory");
    uint16_t a_re = a >> 16;
    uint16_t a_im = a & 0xffff;
    uint16_t b_re = b >> 16;
    uint16_t b_im = b & 0xffff;
    uint16_t z_re = a_re * b_re - a_im * b_im;
    uint16_t z_im = a_re * b_im + a_im * b_re;
    volatile uint32_t x = (z_re << 16) | z_im;
    asm volatile("fence" ::: "memory");
    return x;
}

__attribute__((noinline))
uint32_t hw_cplx_mult(uint32_t a, uint32_t b) {
  uint32_t r;
    asm volatile("fence" ::: "memory");
    asm volatile(
    ".insn r 0xb, 0x7, 0x0, %0, %1, %2"
    : "=r"(r) : "r"(a), "r"(b));
    asm volatile("fence" ::: "memory");
  return r;
}

int main(void) {
  for (int i = 0; i < 5; i++) {
    uint32_t a = 0x00120034;
    uint32_t b = 0x00560078;

    volatile uint32_t sw_res = sw_cplx_mult(a, b);
    printf("sw_res %lx\n", sw_res);

    volatile uint32_t hw_res = hw_cplx_mult(a, b);
    printf("hw_res %lx\n", hw_res);
  }
  
  return 0;
}
