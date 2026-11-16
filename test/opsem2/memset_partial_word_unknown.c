// RUN: %fpfsea -O3 --inline --enable-loop-idiom --enable-indvar --no-lower-gv-init-struct --externalize-addr-taken-functions --no-kill-vaarg --with-arith-overflow=true --horn-unify-assumes=true --horn-gsa --dsa=sea-cs-t --devirt-functions=sea-dsa --horn-vcgen-use-ite --horn-vcgen-only-dataflow=true --horn-bmc-coi=true --sea-opsem-allocator=static --horn-explicit-sp0=true --horn-bv2-lambdas --horn-bv2-simplify=true --horn-bv2-extra-widemem --ignore-define-verifier-fns=false -m64 "%s" 2>&1 | filecheck %s
// RUN: %fpfsea -O3 --inline --enable-loop-idiom --enable-indvar --no-lower-gv-init-struct --externalize-addr-taken-functions --no-kill-vaarg --with-arith-overflow=true --horn-unify-assumes=true --horn-gsa --dsa=sea-cs-t --devirt-functions=sea-dsa --horn-vcgen-use-ite --horn-vcgen-only-dataflow=true --horn-bmc-coi=true --sea-opsem-allocator=static --horn-explicit-sp0=true --horn-bv2-lambdas --horn-bv2-simplify=true --horn-bv2-extra-widemem --ignore-define-verifier-fns=false -m64 --horn-bv2-allow-partial-word-memset "%s" 2>&1 | filecheck %s --check-prefix=PARTIAL
// CHECK-NOT: {{^unsat$}}
// CHECK: Warning: 1 memcpy/memset operation(s) were modelled by an under-approximation
// CHECK: {{^unknown$}}
// PARTIAL: {{^sat$}}

// At word size 8 the default (legacy) memset only writes whole words, so
// memset(b, 0, 3) writes nothing and b[k] stays 1 for k < 3. The verdict used
// to be unsat. The dropped tail is now recorded as an under-approximation and
// an unsat answer is reported as unknown. With
// --horn-bv2-allow-partial-word-memset the memset is exact and the verdict is
// sat.

#include "seahorn/seahorn.h"
#include <stdint.h>
#include <string.h>

extern size_t nd_usize(void);

uint8_t b[8];

int main(void) {
  size_t k = nd_usize();
  assume(k < 8);
  b[k] = 1;
  memset(b, 0, 3);
  if (k < 3 && *(volatile uint8_t *)(b + k) == 0)
    __VERIFIER_error();
  return 0;
}
