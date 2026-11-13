// RUN: %fpfsea -O3 --inline --enable-loop-idiom --enable-indvar --no-lower-gv-init-struct --externalize-addr-taken-functions --no-kill-vaarg --with-arith-overflow=true --horn-unify-assumes=true --horn-gsa --dsa=sea-cs-t --devirt-functions=sea-dsa --horn-vcgen-use-ite --horn-vcgen-only-dataflow=true --horn-bmc-coi=true --sea-opsem-allocator=static --horn-explicit-sp0=true --horn-bv2-lambdas --horn-bv2-simplify=true --horn-bv2-extra-widemem --ignore-define-verifier-fns=false "%s" 2>&1 | filecheck %s
// RUN: %fpfsea -O3 --inline --enable-loop-idiom --enable-indvar --no-lower-gv-init-struct --externalize-addr-taken-functions --no-kill-vaarg --with-arith-overflow=true --horn-unify-assumes=true --horn-gsa --dsa=sea-cs-t --devirt-functions=sea-dsa --horn-vcgen-use-ite --horn-vcgen-only-dataflow=true --horn-bmc-coi=true --sea-opsem-allocator=static --horn-explicit-sp0=true --horn-bv2-lambdas --horn-bv2-simplify=true --horn-bv2-extra-widemem --ignore-define-verifier-fns=false --horn-bv2-word-size=1 "%s" 2>&1 | filecheck %s
// CHECK: {{^sat$}}

// BvOpSem2's executeStoreInst used to treat every float/double store as a
// no-op (memory out = memory in), so after *p = 1.0f the bytes of *p were
// still 0 and the verdict was unsat. Floats are not tracked, so the store now
// writes unknown bytes. The bytes are read through unsigned char, which may
// alias any type, so the read is well defined (and TBAA cannot move it above
// the store). The flags are those of verify-rust/src/sea.yaml.

#include "seahorn/seahorn.h"

extern int nd_int(void);

float g1, g2;

int main(void) {
  float *p = nd_int() ? &g1 : &g2;
  float *q = nd_int() ? &g1 : &g2;
  *p = 1.0f;
  if (p == q && ((volatile unsigned char *)q)[3] != 0)
    __VERIFIER_error();
  return 0;
}
