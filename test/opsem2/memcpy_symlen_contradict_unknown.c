// RUN: %fpfsea -O3 --inline --enable-loop-idiom --enable-indvar --no-lower-gv-init-struct --externalize-addr-taken-functions --no-kill-vaarg --with-arith-overflow=true --horn-unify-assumes=true --horn-gsa --dsa=sea-cs-t --devirt-functions=sea-dsa --horn-vcgen-use-ite --horn-vcgen-only-dataflow=false --horn-bmc-coi=false --sea-opsem-allocator=static --horn-explicit-sp0=true --horn-bv2-lambdas --horn-bv2-simplify=true --horn-bv2-extra-widemem --ignore-define-verifier-fns=false -m64 "%s" 2>&1 | filecheck %s
// CHECK-NOT: {{^unsat$}}
// CHECK: Warning: the formula is unsat only because of rely assumption
// CHECK: {{^unknown$}}

// Two symbolic-length memcpys of 4*n and 4*(n-1) bytes. At word size 8 each
// length must be a multiple of 8, i.e. n even and n odd. The second copy only
// runs for n > 1, but on n = 2..4 both run, and n = 1 violates the first, so
// no execution is left and the verdict used to be unsat (the correct verdict
// is sat for every n). The lengths are now relies, so the BMC rely check
// reports unknown. Shape of verify-rust custom-vec-raw_vec test_pop
// (RawVec::grow's realloc, then the copy in drop).

#include "seahorn/seahorn.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

extern size_t nd_usize(void);

volatile uint32_t sink;

int main(void) {
  size_t n = nd_usize();
  assume(n >= 1 && n <= 4);
  uint32_t *a = malloc(4 * n), *b = malloc(4 * n);
  if (!a || !b)
    return 0;
  a[0] = 7;
  memcpy(b, a, 4 * n);
  sink = b[n - 1];
  if (n - 1 != 0) {
    uint32_t *c = malloc(4 * (n - 1));
    if (!c)
      return 0;
    memcpy(c, b, 4 * (n - 1));
    sink = c[n - 2];
  }
  if (n <= 4)
    __VERIFIER_error();
  return 0;
}
