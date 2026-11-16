// RUN: %fpfsea -O3 --inline --enable-loop-idiom --enable-indvar --no-lower-gv-init-struct --externalize-addr-taken-functions --no-kill-vaarg --with-arith-overflow=true --horn-unify-assumes=true --horn-gsa --dsa=sea-cs-t --devirt-functions=sea-dsa --horn-vcgen-use-ite --horn-vcgen-only-dataflow=true --horn-bmc-coi=true --sea-opsem-allocator=static --horn-explicit-sp0=true --horn-bv2-lambdas --horn-bv2-simplify=true --horn-bv2-extra-widemem --ignore-define-verifier-fns=false -m64 --horn-bv2-lvi-rng --horn-bmc-check-rely=false "%s" 2>&1 | filecheck %s
// RUN: %fpfsea -O3 --inline --enable-loop-idiom --enable-indvar --no-lower-gv-init-struct --externalize-addr-taken-functions --no-kill-vaarg --with-arith-overflow=true --horn-unify-assumes=true --horn-gsa --dsa=sea-cs-t --devirt-functions=sea-dsa --horn-vcgen-use-ite --horn-vcgen-only-dataflow=true --horn-bmc-coi=true --sea-opsem-allocator=static --horn-explicit-sp0=true --horn-bv2-lambdas --horn-bv2-simplify=true --horn-bv2-extra-widemem --ignore-define-verifier-fns=false -m64 --horn-bv2-lvi-rng "%s" 2>&1 | filecheck %s
// CHECK: {{^sat$}}

// The error needs n > 0, e.g. n = 1. n is a zero-extended 32-bit value, so
// LVI bounds malloc's size by the range [0, 2^32). Its exclusive upper bound
// used to be truncated to 32 bits (0), so the static allocator reserved an
// empty region. Using that size in the rely would assume size <= 0, which
// removes every execution that reaches the error (unsat). A bound that does
// not fit in the stack segment now falls back to --horn-opsem-max-symb-alloc
// for both the region and the rely. The first RUN line checks this without
// the BMC rely check, which would otherwise turn such an unsat into unknown.
// Other flags are those of verify-rust/src/sea.yaml.

#include "seahorn/seahorn.h"
#include <stdint.h>
#include <stdlib.h>

extern uint32_t nd_u32(void);

int main(void) {
  uint32_t n = nd_u32();
  char *p = (char *)malloc((size_t)n);
  if (n > 0) {
    p[0] = 1;
    if (p[0] == 1)
      __VERIFIER_error();
  }
  return 0;
}
