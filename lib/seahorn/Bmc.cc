// SPDX-FileCopyrightText: 2026 The SeaHorn Authors
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include "seahorn/Bmc.hh"
#include "seahorn/Transforms/Instrumentation/ShadowMemDsa.hh"
#include "seahorn/UfoOpSem.hh"

#include "llvm/IR/DebugInfo.h"
#include "llvm/IR/DebugLoc.h"
#include "llvm/Support/CommandLine.h"

#include "seahorn/Expr/ExprLlvm.hh"
#include "seahorn/Expr/HexDump.hh"
#include "seahorn/Support/SeaDebug.h"
#include "seahorn/Support/SeaLog.hh"
#include "seahorn/Support/Stats.hh"

namespace seahorn {
std::string BmcSmtLogic;
std::string BmcSmtTactic;
bool DumpHex;
} // namespace seahorn

static llvm::cl::opt<bool, true>
    XDumpHex("horn-bmc-hexdump",
             llvm::cl::desc("Dump memory state using hexdump"),
             llvm::cl::location(seahorn::DumpHex), cl::init(false));
static llvm::cl::opt<std::string, true>
    XBmcSmtTactic("horn-bmc-tactic", llvm::cl::desc("Z3 tactic to use for BMC"),
                  llvm::cl::location(seahorn::BmcSmtTactic),
                  cl::init("default"));
static llvm::cl::opt<bool> BmcCheckRely(
    "horn-bmc-check-rely",
    llvm::cl::desc(
        "When BMC answers unsat, check whether the answer depends on "
        "a rely assumption of the operational semantics, and if so "
        "report unknown"),
    cl::init(true));
static llvm::cl::opt<bool> BmcUnderApproxUnknown(
    "horn-bmc-underapprox-unknown",
    llvm::cl::desc("Report unknown instead of unsat when the operational "
                   "semantics under-approximated some operation"),
    cl::init(true));
static llvm::cl::opt<std::string, true>
    XBmcSmtLogic("horn-bmc-logic",
                 llvm::cl::desc("SMT-LIB logic to pass to smt solver"),
                 llvm::cl::location(seahorn::BmcSmtLogic), cl::init("ALL"));

namespace seahorn {
BmcEngine::BmcEngine(OperationalSemantics &sem, EZ3 &zctx)
    : m_sem(sem), m_efac(sem.efac()), m_result(boost::indeterminate),
      m_cpg(nullptr), m_fn(nullptr), m_smt_solver(zctx, BmcSmtLogic.c_str()),
      m_ctxState(m_efac) {

  z3n_set_param(":model.compact", false);
  if (BmcSmtTactic != "default") {
    z3n_set_param(":tactic.default_tactic", BmcSmtTactic.c_str());
    if (BmcSmtTactic == "sat" ||
        llvm::StringRef(BmcSmtTactic).ends_with("sat)"))
      z3n_set_param(":sat.euf", true);
  }
}

void BmcEngine::addCutPoint(const CutPoint &cp) {
  if (m_cps.empty()) {
    m_cpg = &cp.parent();
    m_fn = cp.bb().getParent();
  }

  assert(m_cpg == &cp.parent());
  m_cps.push_back(&cp);
}

boost::tribool BmcEngine::solve() {
  encode();
  m_noRelySolver.reset();

  const bool underApprox =
      BmcUnderApproxUnknown && m_semCtx->getUnderApprox() > 0;
  if (BmcCheckRely && !underApprox && !m_semCtx->getRely().empty()) {
    m_result = solveRelyLast();
    return m_result;
  }

  m_result = m_smt_solver.solve();
  if (!m_result && underApprox) {
    WARN << m_semCtx->getUnderApprox()
         << " memcpy/memset operation(s) were modelled by an "
            "under-approximation (the memory model cannot express them at "
            "this word size or alignment, so part of the operation was "
            "dropped). Reporting unknown instead of unsat. The count is not "
            "path-sensitive: the operation may be on a path that cannot reach "
            "the error.";
    m_result = boost::indeterminate;
  }
  return m_result;
}

/// Decides the formula F = m_side when it contains rely assumptions R.
///
/// A rely is an assumption that the operational semantics adds so that its
/// memory model stays exact (for example, that a symbolic allocation fits in
/// its pre-allocated region). An execution that violates a rely is not
/// infeasible, it is only outside of what the model can represent. If F is
/// unsat but F without R is sat, every model of F without R violates some
/// rely, so the unsat answer may be an artifact of the relies: report unknown
/// instead.
///
/// F without R is solved first, in its own solver:
///  - unsat: F is unsat too, and the answer does not depend on R. One solve.
///  - sat, and the model satisfies every rely: it is a model of F. One solve.
///  - otherwise: solve F. sat stays sat, unsat (and unknown) become unknown.
/// This gives the same answers as solving F and then, only if it is unsat,
/// solving F without R; but an unsat answer that does not depend on the
/// relies (the common case) costs one solve instead of two.
///
/// This is not a completeness guarantee: once a rely is violated the model
/// is no longer exact, so "F without R is unsat" does not prove the program
/// safe beyond what the relies allow.
boost::tribool BmcEngine::solveRelyLast() {
  const ExprVector &rely = m_semCtx->getRely();
  // -- a rely that is hash-consed to an ordinary side condition drops both.
  // -- That only makes the check more conservative.
  ExprSet relySet(rely.begin(), rely.end());

  m_noRelySolver = std::make_unique<ZSolver<EZ3>>(zctx(), BmcSmtLogic.c_str());
  for (Expr v : m_side)
    if (!relySet.count(v))
      m_noRelySolver->assertExpr(v);

  Stats::resume("BMC.solveNoRely");
  boost::tribool noRely = m_noRelySolver->solve();
  Stats::stop("BMC.solveNoRely");

  if (!noRely) {
    m_noRelySolver.reset();
    return false;
  }

  // -- describes the relies that the model of F without R violates
  std::string violatedStr;
  llvm::raw_string_ostream violated(violatedStr);
  if (noRely) {
    auto model = m_noRelySolver->getModel();
    unsigned numViolated = 0;
    for (Expr r : rely) {
      if (isOpX<TRUE>(model.eval(r, true)))
        continue;
      if (numViolated++ >= 3)
        continue;
      Expr body = isOpX<IMPL>(r) ? r->right() : r;
      violated << "\n  ";
      if (dagSize(body) >= DAG_PRINT_LIMIT) {
        violated << "(large expression)";
        continue;
      }
      violated << *body;
      for (auto it = body->args_begin(), end = body->args_end(); it != end;
           ++it)
        if (!isOpX<MPZ>(*it) && !bv::is_bvnum(*it))
          violated << ", " << **it << " = " << *model.eval(*it, true);
    }
    // -- a model of F without R that satisfies R is a model of F
    if (numViolated == 0)
      return true;
    if (numViolated > 3)
      violated << "\n  ... (" << numViolated << " violated in total)";
    LOG("bmc.rely", {
      errs() << "Trace of a model of the formula without the relies:\n";
      ZBmcTraceTy trace(*this, model);
      trace.print(errs());
    });
  }

  // -- free the first solver before the second solve
  m_noRelySolver.reset();
  Stats::resume("BMC.checkRely");
  boost::tribool res = m_smt_solver.solve();
  Stats::stop("BMC.checkRely");
  if (res || boost::indeterminate(res))
    return res;

  if (noRely)
    WARN << "the formula is unsat only because of rely assumption(s) of the "
            "operational semantics ("
         << rely.size()
         << " in total), e.g., a "
            "symbolic allocation larger than its region "
            "(--horn-opsem-max-symb-alloc) or a symbolic memcpy/memset length "
            "that is not a multiple of the word size. Reporting unknown. "
            "Use --log=opsem to see the assumptions and --log=bmc.rely for a "
            "trace. A model without them violates:"
         << violated.str();
  else
    WARN << "could not decide whether the unsat answer depends on the "
         << rely.size()
         << " rely assumption(s) of the operational semantics (the check "
            "without them returned unknown). Reporting unknown.";
  return boost::indeterminate;
}

void BmcEngine::encode(bool assert_formula) {

  // -- only run the encoding once
  if (m_semCtx)
    return;

  assert(m_cpg);
  assert(m_fn);

  m_semCtx = m_sem.mkContext(m_ctxState, m_side);
  VCGen vcgen(m_sem);

  // first state is the state in which execution starts
  m_states.push_back(m_semCtx->values());

  // -- for every pair of cut-points
  const CutPoint *prev = nullptr;
  for (const CutPoint *cp : m_cps) {
    if (prev) {
      const CpEdge *edg = m_cpg->getEdge(*prev, *cp);
      assert(edg);
      m_edges.push_back(edg);

      // generate vc for current edge
      vcgen.genVcForCpEdge(*m_semCtx, *edg);
      // store a copy of the state at the end of execution
      m_states.push_back(m_semCtx->values());
    }
    prev = cp;
  }

  if (assert_formula) {
    for (Expr v : m_side)
      m_smt_solver.assertExpr(v);
  }
}

void BmcEngine::reset() {
  m_cps.clear();
  m_cpg = nullptr;
  m_fn = nullptr;
  m_smt_solver.reset();
  m_noRelySolver.reset();

  m_side.clear();
  m_states.clear();
  m_edges.clear();
}

void BmcEngine::unsatCore(ExprVector &out) {
  const bool simplify = true;
  bmc_impl::unsat_core(m_smt_solver, m_side, simplify, out);
}

/// output current path condition in SMT-LIB2 format
raw_ostream &BmcEngine::toSmtLib(raw_ostream &out) {
  if (BmcSmtLogic != "ALL") {
    out << "(set-logic " << BmcSmtLogic << ")\n";
    if (BmcSmtLogic == "QF_AUFBV") {
      // -- provide definition of mul with overflow
      // XXX 64 bit definition because we don't know the current register size
      out << "(define-fun bvumul_noovfl ((x (_ BitVec 64)) (y (_ BitVec 64))) "
             "Bool\n"
          << "(ite (= x #x0000000000000000) true (= (bvudiv (bvmul x y) x) y)) "
             ")\n";
    }
  }
  encode();
  return m_smt_solver.toSmtLib(out);
}

ZBmcTraceTy BmcEngine::getTrace() {
  assert((bool)m_result);
  auto model = modelSolver().getModel();
  return ZBmcTraceTy(*this, model);
}

namespace bmc_impl {

bool isCallToVoidFn(const llvm::Instruction &I) {
  if (const CallInst *ci = dyn_cast<const CallInst>(&I))
    if (const Function *fn = ci->getCalledFunction())
      return fn->getReturnType()->isVoidTy();

  return false;
}

void unsat_core(ZSolver<EZ3> &solver, const ExprVector &f, bool simplify,
                ExprVector &out) {
  solver.reset();
  ExprVector assumptions;
  assumptions.reserve(f.size());
  for (Expr v : f) {
    Expr a = bind::boolConst(mk<ASM>(v));
    assumptions.push_back(a);
    solver.assertExpr(mk<IMPL>(a, v));
  }

  ExprVector core;
  solver.push();
  boost::tribool res = solver.solveAssuming(assumptions);
  if (!res)
    solver.unsatCore(std::back_inserter(core));
  solver.pop();
  if (res)
    return;

  if (simplify) {
    // simplify core
    while (core.size() < assumptions.size()) {
      assumptions.assign(core.begin(), core.end());
      core.clear();
      solver.push();
      res = solver.solveAssuming(assumptions);
      assert(!res ? 1 : 0);
      solver.unsatCore(std::back_inserter(core));
      solver.pop();
    }

    // minimize simplified core
    for (unsigned i = 0; i < core.size();) {
      Expr saved = core[i];
      core[i] = core.back();
      res = solver.solveAssuming(
          boost::make_iterator_range(core.begin(), core.end() - 1));
      if (res)
        core[i++] = saved;
      else if (!res)
        core.pop_back();
      else
        assert(0);
    }
  }

  // unwrap the core from ASM to corresponding expressions
  for (Expr c : core)
    out.push_back(bind::fname(bind::fname(c))->arg(0));
}

/* specialization for llvm::raw_fd_ostream */
template <>
void dump_evaluated_inst(const Instruction &inst, Expr v, raw_fd_ostream &out,
                         bool shadow_mem) {
  if (out.has_colors())
    out.changeColor(raw_ostream::RED);
  if (DumpHex && shadow_mem) {
    using HD = expr::hexDump::HexDump;
    using SHD = expr::hexDump::StructHexDump;
    out << "  %" << inst.getName() << "\n";

    if (isOp<MK_STRUCT>(v)) {
      out << SHD(v);
    } else {
      out << HD(v);
    }

  } else
    out << "  %" << inst.getName() << " " << *v;

  const DebugLoc &dloc = inst.getDebugLoc();
  if (dloc) {
    if (out.has_colors())
      out.changeColor(raw_ostream::CYAN);
    out << " [" << (*dloc).getFilename() << ":" << dloc.getLine() << "]";
  }
  out << "\n";
  out.resetColor();
}

} // end namespace bmc_impl

} // namespace seahorn
