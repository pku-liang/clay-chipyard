#include <stdint.h>
#include <stdio.h>

uint32_t src[16] = {0x1, 0x2, 0x3, 0x4, 0x5, 0x6, 0x7, 0x8,
                   0x9, 0xA, 0xB, 0xC, 0xD, 0xE, 0xF, 0x10};
uint32_t hw_dst[8];
uint32_t sw_dst[8];

__attribute__((noinline))
void sw_stream(uint32_t *src, uint32_t *dst) {
  asm volatile("fence" ::: "memory");
  for (int i = 0; i < 8; i++) {
    dst[i] = src[i*2] + src[i*2 + 1];
  }
  asm volatile("fence" ::: "memory");
}

void hw_do_stream(void* src, void* dst) {
    asm volatile(
    ".insn r 0xb, 0x7, 0x8, x0, %0, %1"
    :
    : "r"(src), "r"(dst));
}

__attribute__((noinline))
void hw_stream(uint32_t *src, uint32_t *dst) {
  asm volatile("fence" ::: "memory");
  hw_do_stream(src, dst);
  asm volatile("fence" ::: "memory");
}

int main(void) {
  for (int i = 0; i < 10; i++) {
    sw_stream(src, sw_dst);

    for (int t = 0; t < 8; t++) {
      printf("%d, ", sw_dst[t]);
    }
    puts("");

    hw_stream(src, hw_dst);

    for (int t = 0; t < 8; t++) {
      printf("%d, ", hw_dst[t]);
    }
    puts("");
  }
  
  return 0;
}
