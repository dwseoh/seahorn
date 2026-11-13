// RUN: %sea pf --bv-chc "%s" 2>&1 | filecheck %s
// CHECK: {{^unsat$}}

// Companion of bv_chc_sat.c: the error is unreachable, so `sea pf --bv-chc`
// must prove it (the sat test alone would also pass on a trivially sat
// encoding).

extern void __VERIFIER_error(void);
extern int nd_int(void);

int main(void) {
  int x = nd_int();
  int y = nd_int();
  if (x > 5 && y > 0 && y < 10 && x + y == 3)
    __VERIFIER_error();
  return 0;
}
