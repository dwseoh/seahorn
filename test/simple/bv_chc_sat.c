// RUN: %sea pf --bv-chc "%s" 2>&1 | filecheck %s
// CHECK: {{^sat$}}

// Regression: `sea pf --bv-chc` used to segfault on the new-PM CHC route.
// tools/seahorn/seahorn.cpp builds a stand-alone HornifyModule, and
// HornifyModule::processModule constructed BvOpSem with the legacy
// (Pass &) constructor, which calls Pass::getAnalysisIfAvailable on a pass
// that has no AnalysisResolver.

extern void __VERIFIER_error(void);
extern int nd_int(void);

int main(void) {
  int x = nd_int();
  if (x == 42)
    __VERIFIER_error();
  return 0;
}
