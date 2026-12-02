#ifndef CALLGRAPH_PTREE_SINK_H
#define CALLGRAPH_PTREE_SINK_H

#include "callgraph_sink.h"

#include <iosfwd>
#include <string>

/// Machine-readable tree layout: one line per span, no parentheses, no
/// multi-line records. A reader only needs `splitlines()` and `split('\t')`;
/// the tree is rebuilt from the leading `depth` column. The 2*depth leading
/// spaces are purely visual and can be ignored by a parser (`int()` accepts
/// them).
///
/// Metadata/#entry/#end lines are the same '#'-prefixed lines used by the TSV
/// layout. A span line has eleven fixed TAB-separated fields:
///
///   depth  id  kind  cycle  function  mangled  file  start  end  call_file  call_line
///
/// `function` is the complete demangled signature (parameter list included);
/// `mangled` is the raw symbol. `kind` is `root`, `direct` or `indirect`;
/// `cycle` is 0/1. An empty `file` / `call_file` and 0 line numbers mean
/// "absent". Strings escape backslash, tab, newline and CR exactly like the
/// TSV layout.
///
/// Unlike the buffered tree renderers, this sink streams each span as it is
/// generated: no node layout depends on later siblings.
class PtreeSink final : public SpanSink {
public:
    explicit PtreeSink(std::ostream& os);

    void beginEntry(const std::string& name) override;
    void span(const FuncInfo& info,
              unsigned id,
              const std::optional<unsigned>& parent,
              bool indirect,
              unsigned depth,
              bool cycle,
              const std::optional<CallSiteLoc>& callLoc) override;
    void endEntry(const std::string& name,
                  unsigned spans,
                  size_t reachable) override;

private:
    std::ostream& os_;
};

#endif // CALLGRAPH_PTREE_SINK_H
