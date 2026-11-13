// RUN: %fpfsea -O3 --inline --enable-loop-idiom --enable-indvar --no-lower-gv-init-struct --externalize-addr-taken-functions --no-kill-vaarg --with-arith-overflow=true --horn-unify-assumes=true --horn-gsa --dsa=sea-cs-t --devirt-functions=sea-dsa --horn-vcgen-use-ite --horn-vcgen-only-dataflow=true --horn-bmc-coi=true --sea-opsem-allocator=static --horn-explicit-sp0=true --horn-bv2-lambdas --horn-bv2-simplify=true --horn-bv2-extra-widemem --ignore-define-verifier-fns=false --horn-bv2-lvi-rng "%s" 2>&1 | filecheck %s
// RUN: %fpfsea -O3 --inline --enable-loop-idiom --enable-indvar --no-lower-gv-init-struct --externalize-addr-taken-functions --no-kill-vaarg --with-arith-overflow=true --horn-unify-assumes=true --horn-gsa --dsa=sea-cs-t --devirt-functions=sea-dsa --horn-vcgen-use-ite --horn-vcgen-only-dataflow=true --horn-bmc-coi=true --sea-opsem-allocator=static --horn-explicit-sp0=true --horn-bv2-lambdas --horn-bv2-simplify=true --horn-bv2-extra-widemem --ignore-define-verifier-fns=false --horn-bv2-word-size=1 --horn-bv2-lvi-rng "%s" 2>&1 | filecheck %s
// CHECK: {{^sat$}}

// The error needs malloc(n) with n > 5000. With --horn-bv2-lvi-rng, LVI
// bounds n by 0x20001, so the static allocator reserves a region of that
// size, but its rely used to be n <= --horn-opsem-max-symb-alloc (default
// 4096) anyway, which pruned every path to the error and gave unsat. The rely
// now uses the size of the reserved region. Other flags are those of
// verify-rust/src/sea.yaml.

#include "seahorn/seahorn.h"
#include <stdlib.h>

extern int nd_int(void);

int main(void) {
  unsigned n = ((unsigned)nd_int() & 0x1ffff) + 1;
  char *p = (char *)malloc(n);
  p[0] = 1;
  if (n > 5000 && p[0] == 1)
    __VERIFIER_error();
  return 0;
}
