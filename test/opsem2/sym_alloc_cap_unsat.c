// RUN: %fpfsea -O3 --inline --enable-loop-idiom --enable-indvar --no-lower-gv-init-struct --externalize-addr-taken-functions --no-kill-vaarg --with-arith-overflow=true --horn-unify-assumes=true --horn-gsa --dsa=sea-cs-t --devirt-functions=sea-dsa --horn-vcgen-use-ite --horn-vcgen-only-dataflow=true --horn-bmc-coi=true --sea-opsem-allocator=static --horn-explicit-sp0=true --horn-bv2-lambdas --horn-bv2-simplify=true --horn-bv2-extra-widemem --ignore-define-verifier-fns=false "%s" 2>&1 | filecheck %s
// CHECK: {{^unsat$}}

// Control for sym_alloc_cap_unknown.c: the same rely n <= 4096 is added, but
// no path to the error violates it (the error is unreachable for every n), so
// the rely check keeps the unsat answer.

#include "seahorn/seahorn.h"
#include <stdlib.h>

extern int nd_int(void);

int main(void) {
  unsigned n = nd_int();
  assume(n > 0 && n < 100000);
  char *p = (char *)malloc(n);
  p[0] = 1;
  if (n > 5000 && *(volatile char *)p != 1)
    __VERIFIER_error();
  return 0;
}
