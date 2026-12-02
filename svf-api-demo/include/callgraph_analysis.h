#ifndef CALLGRAPH_ANALYSIS_H
#define CALLGRAPH_ANALYSIS_H

#include <llvm/IR/Module.h>

#include <cstdint>
#include <string>
#include <vector>

/// Configuration for the pointer analysis.
/// Defaults are tuned for the most complete + precise call graphs:
/// flow-sensitive + context-sensitive SVFG; heap-object model is opt-in;
/// C++ standard-library functions are excluded from the output.
struct AnalysisConfig {
    bool useFlowSensitive = true;
    bool useVersionedFS = false;
    /// Demand-driven (DFA) mode: instead of a full points-to solve, only the
    /// function-pointer / vtable-pointer variables feeding indirect callsites
    /// are queried on SVF's value-flow graph (ContextDDA / FlowDDA). Far
    /// cheaper than FlowSensitive + SVFG for call-graph construction.
    bool useDDA = false;
    /// With useDDA: use flow-sensitive DDA (FlowDDA) instead of the default
    /// context-sensitive DDA (ContextDDA).
    bool ddaFlowSensitive = false;
    /// With useDDA: build the optimised pointer-only SVFG (SVFGOPT — merges
    /// context-insensitive regions, eliminates formal-in/actual-out). A
    /// smaller graph speeds up the on-demand traversal at some precision
    /// cost. Opt-in because of that trade-off.
    bool ddaOptSvfg = false;
    /// With useDDA: maximum calling-context length for the on-demand
    /// traversal (SVF MaxContextLen, default 3). Larger values are more
    /// precise but slower; queries hitting the limit fall back to the
    /// Andersen pre-analysis result.
    unsigned ddaContextLen = 3;
    bool contextSensitive = true;
    bool heapModel = false;
    /// Hide library code from the output call graph so only the analyzed
    /// application's own call chains are reported. A function is library code
    /// when the file it is *defined* in is outside the application's source
    /// tree (explicitly supplied with --app-source-root, or inferred from the
    /// compile-unit directories as a best-effort fallback) — this covers the C
    /// library (strrchr, memcpy, ...), libstdc++/glibc headers (std::,
    /// __gthread_mutex_lock, ...) and any other linked-in library source,
    /// without enumerating function names. In addition:
    ///  - symbols with no definition in the module are imported code;
    ///  - the std::/__gnu_cxx:: namespaces and the C++ runtime ABI (__cxa_*,
    ///    __gxx_*, _Unwind_*, operator new/delete) are matched by symbol;
    ///  - calls made from inside a system header are dropped.
    /// The symbol and body checks also work on release builds without -g, where
    /// the definition file is unavailable. User callbacks invoked from inside
    /// library functions (comparators, lambdas, functors) are still shown,
    /// grafted onto the caller that reached them.
    bool excludeStd = true;

    /// Directories containing application source/header definitions. Repeat
    /// --app-source-root for multiple roots. Relative paths are resolved from
    /// the process working directory. Empty uses compile-unit directories as a
    /// best-effort fallback; specify roots to distinguish application code
    /// from third-party bitcode linked into the same program.
    std::vector<std::string> appSourceRoots;

    /// Call-graph entry functions (demangled or mangled names).
    /// Empty => default entry "main".
    std::vector<std::string> entries;

    /// User name filters, one ECMAScript regular expression per line of the
    /// file given with --filter-file (blank lines and '#' comments are skipped).
    /// A function whose demangled name, param-stripped name, or mangled symbol
    /// matches any expression emits no span, exactly like library code: the
    /// user functions it calls are still reported (grafted onto the nearest
    /// visible ancestor), while calls between two hidden functions are not
    /// traversed. Applied whether or not excludeStd is on.
    std::vector<std::string> nameFilters;

    /// Path of the filter file (for the report header); empty when unused.
    std::string filterFile;

    /// Report rendering. Tree (default) renders each entry's call chain as an
    /// indented ASCII tree (├──/└── connectors, [indirect]/[cycle] markers,
    /// call-site locations) for human reading; Ptree streams one line per
    /// span with a leading depth column and fixed TAB-separated fields, so a
    /// program only needs splitlines + split('\t') (no JSON, no paren stack);
    /// Tsv streams one tab-separated span per line. `Sexp` is a deprecated
    /// alias of Ptree. All three carry exactly the same spans; only the human
    /// tree buffers an entry's spans to place connectors.
    enum class ReportFormat : std::uint8_t { Tsv, Tree, Ptree, Sexp = Ptree };
    ReportFormat format = ReportFormat::Tree;

    /// Output file path; empty => "<bitcode-stem>.callgraph.tree" (Tree),
    /// "<bitcode-stem>.callgraph.ptree" (Ptree) or
    /// "<bitcode-stem>.callgraph.tsv" (Tsv).
    std::string outputFile;
};

/// Human-readable name of the selected pointer analysis engine (used in the
/// report's "#analysis pta=..." header line and the stderr config log).
std::string analysisPtaName(const AnalysisConfig& config);

/// Load all bitcode files in \p bcFiles as one SVF program and run call graph
/// analysis on them, writing the per-entry call graphs (spans) to a file.
/// Returns 0 on success, non-zero if any bitcode file cannot be loaded.
int analyzeCallGraph(const std::vector<std::string>& bcFiles,
                     const AnalysisConfig& config);

#endif // CALLGRAPH_ANALYSIS_H
