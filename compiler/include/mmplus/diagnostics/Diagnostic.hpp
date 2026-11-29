#pragma once

#include "mmplus/lexer/Token.hpp"

#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <string>
#include <string_view>
#include <vector>

namespace mmplus {

enum class Severity : std::uint8_t { Note, Warning, Error };

struct Diagnostic {
    Severity severity = Severity::Error;
    std::string message;
    SourceLocation location;  // start of the offending range
    // Width of the offending range in code points (0 = single point).
    std::size_t length = 0;
    std::string code;  // stable machine-readable code, e.g. "MM-LEX-0001"
};

// Collects diagnostics and renders them with source context.
class DiagnosticEngine {
public:
    void report(Severity severity, SourceLocation location, std::string message,
                std::size_t length = 0, std::string code = {});

    void error(SourceLocation location, std::string message, std::size_t length = 0,
               std::string code = {});
    void warning(SourceLocation location, std::string message, std::size_t length = 0,
                 std::string code = {});

    const std::vector<Diagnostic>& diagnostics() const { return diags_; }
    bool hasErrors() const;
    std::size_t errorCount() const;
    std::size_t warningCount() const;
    void clear();

    // Render one diagnostic to `os` with the offending source line and caret.
    void renderOne(std::ostream& os, const Diagnostic& d, std::string_view source,
                   std::string_view fileName) const;

    // Render every collected diagnostic against a UTF-8 source buffer.
    void render(std::ostream& os, std::string_view source, std::string_view fileName = {}) const;

private:
    std::vector<Diagnostic> diags_;
};

}  // namespace mmplus