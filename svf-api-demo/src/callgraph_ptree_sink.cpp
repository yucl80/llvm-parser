#include "callgraph_ptree_sink.h"

#include <charconv>
#include <ostream>
#include <string>
#include <string_view>

template <typename T>
static inline void appendNum(std::string& out, T v) {
    char tmp[24];
    std::to_chars_result r = std::to_chars(tmp, tmp + sizeof(tmp), v);
    out.append(tmp, static_cast<size_t>(r.ptr - tmp));
}

/// Escape the separators (and the escape character) so every field stays on
/// one line and a single split('\t') recovers it. Same rules as the TSV sink.
static inline void appendEscaped(std::string& out, std::string_view in) {
    static constexpr std::string_view kEscapes = "\\\t\n\r";
    if (in.find_first_of(kEscapes) == std::string_view::npos) {
        out.append(in.data(), in.size());
        return;
    }
    for (char c : in) {
        switch (c) {
            case '\\': out += "\\\\"; break;
            case '\t': out += "\\t";  break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            default:   out.push_back(c);
        }
    }
}

PtreeSink::PtreeSink(std::ostream& os) : os_(os) {}

void PtreeSink::beginEntry(const std::string& name) {
    thread_local std::string buf;
    buf.clear();
    buf += "#entry\t";
    appendEscaped(buf, name);
    buf.push_back('\n');
    os_.write(buf.data(), static_cast<std::streamsize>(buf.size()));
}

void PtreeSink::span(const FuncInfo& info, unsigned id,
                     const std::optional<unsigned>& parent, bool indirect,
                     unsigned depth, bool cycle,
                     const std::optional<CallSiteLoc>& callLoc) {
    thread_local std::string buf;
    buf.clear();
    buf.append(static_cast<size_t>(depth) * 2, ' ');
    appendNum(buf, depth);
    buf.push_back('\t');
    appendNum(buf, id);
    buf.push_back('\t');
    buf += parent.has_value() ? (indirect ? "indirect" : "direct") : "root";
    buf.push_back('\t');
    buf.push_back(cycle ? '1' : '0');
    buf.push_back('\t');
    appendEscaped(buf, info.fullFunction);
    buf.push_back('\t');
    appendEscaped(buf, info.mangled);
    buf.push_back('\t');
    appendEscaped(buf, info.file);
    buf.push_back('\t');
    appendNum(buf, info.hasLines ? info.start : 0u);
    buf.push_back('\t');
    appendNum(buf, info.hasLines ? info.end : 0u);
    buf.push_back('\t');
    if (callLoc) appendEscaped(buf, callLoc->file);
    buf.push_back('\t');
    appendNum(buf, callLoc ? callLoc->line : 0u);
    buf.push_back('\n');
    os_.write(buf.data(), static_cast<std::streamsize>(buf.size()));
}

void PtreeSink::endEntry(const std::string& name, unsigned spans,
                         size_t reachable) {
    thread_local std::string buf;
    buf.clear();
    buf += "#end\t";
    appendEscaped(buf, name);
    buf.push_back('\t');
    appendNum(buf, spans);
    buf.push_back('\t');
    appendNum(buf, reachable);
    buf.push_back('\n');
    os_.write(buf.data(), static_cast<std::streamsize>(buf.size()));
}
