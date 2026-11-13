// RUN: %fpfsea -O3 --inline --enable-loop-idiom --enable-indvar --no-lower-gv-init-struct --externalize-addr-taken-functions --no-kill-vaarg --with-arith-overflow=true --horn-unify-assumes=true --horn-gsa --dsa=sea-cs-t --devirt-functions=sea-dsa --horn-vcgen-use-ite --horn-vcgen-only-dataflow=true --horn-bmc-coi=true --sea-opsem-allocator=static --horn-explicit-sp0=true --horn-bv2-lambdas --horn-bv2-simplify=true --horn-bv2-extra-widemem --ignore-define-verifier-fns=false -m64 "%s" 2>&1 | filecheck %s
// RUN: %fpfsea -O3 --inline --enable-loop-idiom --enable-indvar --no-lower-gv-init-struct --externalize-addr-taken-functions --no-kill-vaarg --with-arith-overflow=true --horn-unify-assumes=true --horn-gsa --dsa=sea-cs-t --devirt-functions=sea-dsa --horn-vcgen-use-ite --horn-vcgen-only-dataflow=false --horn-bmc-coi=false --sea-opsem-allocator=static --horn-explicit-sp0=true --horn-bv2-lambdas --horn-bv2-simplify=true --horn-bv2-extra-widemem --ignore-define-verifier-fns=false -m64 "%s" 2>&1 | filecheck %s
// CHECK-NOT: {{^unsat$}}
// CHECK: Warning: the formula is unsat only because of rely assumption
// CHECK: {{^unknown$}}

// At word size 8 a memcpy with a symbolic length n is modelled only for
// n % 8 == 0. Here n is 1..4, so every execution that reaches the error
// violates that rely. The verdict used to be unsat; the BMC rely check now
// reports unknown. (At word size 1 the verdict is sat.)

#include "seahorn/seahorn.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

extern size_t nd_usize(void);
extern uint8_t nd_u8(void);

int main(void) {
  uint8_t *src = malloc(8), *dst = malloc(8);
  if (!src || !dst)
    return 0;
  src[0] = nd_u8();
  size_t n = nd_usize();
  assume(n >= 1 && n <= 4);
  memcpy(dst, src, n);
  if (*(volatile uint8_t *)dst == 7)
    __VERIFIER_error();
  return 0;
}
