// RUN: %fpfsea -O3 --inline --enable-loop-idiom --enable-indvar --no-lower-gv-init-struct --externalize-addr-taken-functions --no-kill-vaarg --with-arith-overflow=true --horn-unify-assumes=true --horn-gsa --dsa=sea-cs-t --devirt-functions=sea-dsa --horn-vcgen-use-ite --horn-vcgen-only-dataflow=true --horn-bmc-coi=true --sea-opsem-allocator=static --horn-explicit-sp0=true --horn-bv2-lambdas --horn-bv2-simplify=true --horn-bv2-extra-widemem --ignore-define-verifier-fns=false -m64 --horn-bv2-word-size=1 "%s" 2>&1 | filecheck %s
// CHECK-NOT: under-approximation
// CHECK: {{^unsat$}}

// memset(b, 0, 12) is exact at word size 1, so the program is safe. With
// --horn-bv2-extra-widemem the memset is also applied to the pointer-offset
// shadow memory, whose words are pointer sized (8 bytes) whatever the word
// size. That shadow's dropped 4-byte tail used to be counted as an
// under-approximation, so the verdict was unknown. Only the main memory
// counts now. Other flags are those of verify-rust/src/sea.yaml.

#include "seahorn/seahorn.h"
#include <stdint.h>
#include <string.h>

extern size_t nd_usize(void);
extern int nd_int(void);

uint8_t g1[16];
uint8_t g2[16];

int main(void) {
  uint8_t *b = nd_int() ? g1 : g2;
  size_t k = nd_usize();
  assume(k < 12);
  b[k] = 1;
  memset(b, 0, 12);
  if (*(volatile uint8_t *)(b + k) != 0)
    __VERIFIER_error();
  return 0;
}
