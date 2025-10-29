#include <stdint.h>
#include <stdio.h>

__attribute__((noinline))
void hw_gemm2x2(volatile void * src, volatile void* dst) {
    asm volatile("fence" ::: "memory");
    asm volatile(
    ".insn r 0xb, 0x7, 0x0, x0, %0, %1"
    :
    : "r"(src), "r"(dst));
    asm volatile("fence" ::: "memory");
}

__attribute__((noinline))
void sw_gemm2x2(volatile uint32_t * src, volatile uint32_t* dst) {
    asm volatile("fence" ::: "memory");
    uint32_t a0 = src[0];
    uint32_t a1 = src[1];
    uint32_t a2 = src[2];
    uint32_t a3 = src[3];
    uint32_t b0 = src[4];
    uint32_t b1 = src[5];
    uint32_t b2 = src[6];
    uint32_t b3 = src[7];
    register uint32_t a = a0 * b0 + a1 * b2;
    register uint32_t b = a0 * b1 + a1 * b3;
    register uint32_t c = a2 * b0 + a3 * b2;
    register uint32_t d = a2 * b1 + a3 * b3;
    dst[0] = a;
    dst[1] = b;
    dst[2] = c;
    dst[3] = d;
    asm volatile("fence" ::: "memory");
}

volatile uint32_t mat1[8] __attribute__((aligned(16))) = {1, 2, 3, 4, 5, 6, 7, 8};
volatile uint32_t hw_mat2[4] __attribute__((aligned(16)));
volatile uint32_t sw_mat2[4] __attribute__((aligned(16)));
int main(void) {
  for (int i = 0; i < 10; i++) {
    hw_gemm2x2(mat1, hw_mat2);

    for (int i = 0; i < 4; i++) {
      printf("%ld, ", hw_mat2[i]);
    }
    puts("");

    
    sw_gemm2x2(mat1, sw_mat2);

    for (int i = 0; i < 4; i++) {
      printf("%ld, ", sw_mat2[i]);
    }
    puts("");

  }
  
  exit(0);
}
