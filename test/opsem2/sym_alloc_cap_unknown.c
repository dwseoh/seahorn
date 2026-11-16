// RUN: %fpfsea -O3 --inline --enable-loop-idiom --enable-indvar --no-lower-gv-init-struct --externalize-addr-taken-functions --no-kill-vaarg --with-arith-overflow=true --horn-unify-assumes=true --horn-gsa --dsa=sea-cs-t --devirt-functions=sea-dsa --horn-vcgen-use-ite --horn-vcgen-only-dataflow=true --horn-bmc-coi=true --sea-opsem-allocator=static --horn-explicit-sp0=true --horn-bv2-lambdas --horn-bv2-simplify=true --horn-bv2-extra-widemem --ignore-define-verifier-fns=false "%s" 2>&1 | filecheck %s
// RUN: %fpfsea -O3 --inline --enable-loop-idiom --enable-indvar --no-lower-gv-init-struct --externalize-addr-taken-functions --no-kill-vaarg --with-arith-overflow=true --horn-unify-assumes=true --horn-gsa --dsa=sea-cs-t --devirt-functions=sea-dsa --horn-vcgen-use-ite --horn-vcgen-only-dataflow=true --horn-bmc-coi=true --sea-opsem-allocator=static --horn-explicit-sp0=true --horn-bv2-lambdas --horn-bv2-simplify=true --horn-bv2-extra-widemem --ignore-define-verifier-fns=false --horn-bv2-word-size=1 "%s" 2>&1 | filecheck %s
// CHECK-NOT: {{^unsat$}}
// CHECK: Warning: the formula is unsat only because of rely assumption
// CHECK-NEXT: {{^  bvule\(.*, 4096:bv\(32\)\), .* = }}
// CHECK: {{^unknown$}}

// The error needs malloc(n) with n > 5000. LVI does not see the assume, so n
// has no known bound and the static allocator reserves a region of
// --horn-opsem-max-symb-alloc (default 4096) bytes and adds the rely
// n <= 4096. Every path to the error violates it. This used to be reported as
// unsat with no warning; BMC now checks the relies and reports unknown,
// naming the rely that a model without the relies violates.
// The flags are those of verify-rust/src/sea.yaml. See also
// test/opsem/alloca.09.ll (XFAIL).

#include "seahorn/seahorn.h"
#include <stdlib.h>

extern int nd_int(void);

int main(void) {
  unsigned n = nd_int();
  assume(n > 0 && n < 100000);
  char *p = (char *)malloc(n);
  p[0] = 1;
  if (n > 5000 && p[0] == 1)
    __VERIFIER_error();
  return 0;
}
