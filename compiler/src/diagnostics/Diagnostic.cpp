#include "mmplus/diagnostics/Diagnostic.hpp"

#include "mmplus/lexer/Utf8.hpp"

#include <iomanip>
#include <ostream>
#include <sstream>
#include <string>

namespace mmplus {
namespace {

constexpr std::uint32_t kTabStop = 8;

std::string severityName(Severity s) {
    switch (s) {
        case Severity::Note: return "note";
        case Severity::Warning: return "warning";
        case Severity::Error: return "error";
    }
    return "unknown";
}

// Expands tabs (and masks control characters) in `line` for display and returns
// the 0-based display column of the character at byte `caretByte` within it.
struct RenderedLine {
    std::string text;
    std::size_t caretColumn = 0;
};

RenderedLine renderLine(std::string_view line, std::size_t caretByte) {
    RenderedLine out;
    std::uint32_t col = 1;
    std::size_t byte = 0;
    while (byte < line.size()) {
        const auto d = utf8::decodeAt(line.data(), line.size(), byte);
        if (d.len == 0) break;
        if (byte == caretByte) out.caretColumn = col - 1;
        if (!d.valid) {
            out.text += "\xEF\xBF\xBD";  // U+FFFD replacement character
            col += 1;
        } else if (d.cp == U'\t') {
            const std::uint32_t after = col + (kTabStop - ((col - 1) % kTabStop));
            out.text.append(static_cast<std::size_t>(after - col), ' ');
            col = after;
        } else if (d.cp == U'\r') {
            col += 1;  // drop CR from the display
        } else if (d.cp < 0x20) {
            out.text += "\xEF\xBF\xBD";
            col += 1;
        } else {
            out.text.append(line.data() + byte, d.len);
            col += 1;
        }
        byte += d.len;
    }
    if (caretByte >= line.size()) out.caretColumn = col - 1;
    return out;
}

}  // namespace

void DiagnosticEngine::report(Severity severity, SourceLocation location, std::string message,
                              std::size_t length, std::string code) {
    diags_.push_back(Diagnostic{severity, std::move(message), location, length, std::move(code)});
}

void DiagnosticEngine::error(SourceLocation location, std::string message, std::size_t length,
                             std::string code) {
    report(Severity::Error, location, std::move(message), length, std::move(code));
}

void DiagnosticEngine::warning(SourceLocation location, std::string message, std::size_t length,
                               std::string code) {
    report(Severity::Warning, location, std::move(message), length, std::move(code));
}

bool DiagnosticEngine::hasErrors() const {
    for (const Diagnostic& d : diags_)
        if (d.severity == Severity::Error) return true;
    return false;
}

std::size_t DiagnosticEngine::errorCount() const {
    std::size_t n = 0;
    for (const Diagnostic& d : diags_)
        if (d.severity == Severity::Error) ++n;
    return n;
}

std::size_t DiagnosticEngine::warningCount() const {
    std::size_t n = 0;
    for (const Diagnostic& d : diags_)
        if (d.severity == Severity::Warning) ++n;
    return n;
}

void DiagnosticEngine::clear() { diags_.clear(); }

void DiagnosticEngine::renderOne(std::ostream& os, const Diagnostic& d, std::string_view source,
                                 std::string_view fileName) const {
    const std::size_t off = d.location.offset;

    std::size_t lineStart = source.rfind('\n', off);
    lineStart = (lineStart == std::string_view::npos) ? 0 : lineStart + 1;
    std::size_t lineEnd = source.find('\n', off);
    if (lineEnd == std::string_view::npos) lineEnd = source.size();
    if (lineEnd > lineStart && source[lineEnd - 1] == '\r') --lineEnd;

    std::string_view line = source.substr(lineStart, lineEnd - lineStart);
    const RenderedLine rl = renderLine(line, off - lineStart);

    os << fileName << ':' << d.location.line << ':' << d.location.column << ": "
       << severityName(d.severity) << ":";
    if (!d.code.empty()) os << " [" << d.code << ']';
    os << ' ' << d.message << '\n';

    const std::string gutter = std::to_string(d.location.line);
    os << "  " << gutter << " | " << rl.text << '\n';
    os << "  " << std::string(gutter.size(), ' ') << " | ";
    os << std::string(rl.caretColumn, ' ');

    std::size_t underline = (d.length == 0) ? 1 : d.length;
    std::size_t remaining = rl.text.size() > rl.caretColumn ? rl.text.size() - rl.caretColumn : 1;
    if (underline > remaining) underline = remaining;
    if (underline > 80) underline = 80;
    os << std::string(underline, '^');
    if (d.length > remaining) os << "...";
    os << '\n';
}

void DiagnosticEngine::render(std::ostream& os, std::string_view source,
                              std::string_view fileName) const {
    for (const Diagnostic& d : diags_) renderOne(os, d, source, fileName);
}

}  // namespace mmplus