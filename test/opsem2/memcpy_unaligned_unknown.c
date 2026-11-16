// RUN: %fpfsea -O3 --inline --enable-loop-idiom --enable-indvar --no-lower-gv-init-struct --externalize-addr-taken-functions --no-kill-vaarg --with-arith-overflow=true --horn-unify-assumes=true --horn-gsa --dsa=sea-cs-t --devirt-functions=sea-dsa --horn-vcgen-use-ite --horn-vcgen-only-dataflow=true --horn-bmc-coi=true --sea-opsem-allocator=static --horn-explicit-sp0=true --horn-bv2-lambdas --horn-bv2-simplify=true --horn-bv2-extra-widemem --ignore-define-verifier-fns=false -m64 "%s" 2>&1 | filecheck %s
// RUN: %fpfsea -O3 --inline --enable-loop-idiom --enable-indvar --no-lower-gv-init-struct --externalize-addr-taken-functions --no-kill-vaarg --with-arith-overflow=true --horn-unify-assumes=true --horn-gsa --dsa=sea-cs-t --devirt-functions=sea-dsa --horn-vcgen-use-ite --horn-vcgen-only-dataflow=false --horn-bmc-coi=false --sea-opsem-allocator=static --horn-explicit-sp0=true --horn-bv2-lambdas --horn-bv2-simplify=true --horn-bv2-extra-widemem --ignore-define-verifier-fns=false -m64 "%s" 2>&1 | filecheck %s
// CHECK-NOT: {{^unsat$}}
// CHECK: Warning: {{[0-9]+}} memcpy/memset operation(s) were modelled by an under-approximation
// CHECK: {{^unknown$}}

// At word size 8 the lambda memory model cannot express a memcpy whose
// alignment is below 4 (here the destination is d + 1), and treats it as a
// no-op, so d[1] keeps its old value 0 and the verdict used to be unsat. The
// no-op is now recorded as an under-approximation and an unsat answer is
// reported as unknown. (At word size 1 the verdict is sat.)

#include "seahorn/seahorn.h"
#include <stdint.h>
#include <string.h>

extern size_t nd_usize(void);
extern uint8_t nd_u8(void);

uint8_t s[16], d[16];

int main(void) {
  s[0] = nd_u8();
  size_t n = nd_usize();
  assume(n == 8);
  memcpy(d + 1, s, n);
  if (*(volatile uint8_t *)(d + 1) == 7)
    __VERIFIER_error();
  return 0;
}
