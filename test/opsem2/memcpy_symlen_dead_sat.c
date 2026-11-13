// RUN: %fpfsea -O3 --inline --enable-loop-idiom --enable-indvar --no-lower-gv-init-struct --externalize-addr-taken-functions --no-kill-vaarg --with-arith-overflow=true --horn-unify-assumes=true --horn-gsa --dsa=sea-cs-t --devirt-functions=sea-dsa --horn-vcgen-use-ite --horn-vcgen-only-dataflow=false --horn-bmc-coi=false --sea-opsem-allocator=static --horn-explicit-sp0=true --horn-bv2-lambdas --horn-bv2-simplify=true --horn-bv2-extra-widemem --ignore-define-verifier-fns=false -m64 "%s" 2>&1 | filecheck %s --check-prefix=PATH
// RUN: %fpfsea -O3 --inline --enable-loop-idiom --enable-indvar --no-lower-gv-init-struct --externalize-addr-taken-functions --no-kill-vaarg --with-arith-overflow=true --horn-unify-assumes=true --horn-gsa --dsa=sea-cs-t --devirt-functions=sea-dsa --horn-vcgen-use-ite --horn-vcgen-only-dataflow=true --horn-bmc-coi=true --sea-opsem-allocator=static --horn-explicit-sp0=true --horn-bv2-lambdas --horn-bv2-simplify=true --horn-bv2-extra-widemem --ignore-define-verifier-fns=false -m64 "%s" 2>&1 | filecheck %s --check-prefix=DATAFLOW
// PATH: {{^sat$}}
// DATAFLOW-NOT: {{^unsat$}}
// DATAFLOW: {{^(sat|unknown)$}}

// At word size 8 a memcpy with a symbolic length is modelled word by word, so
// the length is assumed to be a multiple of 8. That assumption used to be an
// unconditional definition, so it also removed executions that never run the
// memcpy: here cap is 1..4 and the memcpy is dead, and the verdict was unsat.
// It is now a rely under the memcpy's path condition. With control flow
// encoded (PATH) the rely is guarded and the verdict is sat. With
// --horn-vcgen-only-dataflow=true (verify-rust's default) path conditions are
// not encoded, so the rely is unconditional; the BMC rely check then reports
// unknown instead of unsat.

#include "seahorn/seahorn.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

extern size_t nd_usize(void);
extern uint8_t nd_u8(void);

int main(void) {
  size_t cap = nd_usize();
  assume(cap >= 1 && cap <= 4);
  uint8_t *p = malloc(cap);
  if (!p)
    return 0;
  p[0] = nd_u8();
  uint8_t c = nd_u8();
  assume(c == 0);
  if (c == 1) {
    uint8_t *r = malloc(8);
    memcpy(r, p, cap);
    p = r;
  }
  if (*(volatile uint8_t *)p == 7)
    __VERIFIER_error();
  return 0;
}
