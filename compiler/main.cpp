#include "mmplus/diagnostics/Diagnostic.hpp"
#include "mmplus/lexer/Lexer.hpp"
#include "mmplus/parser/AST.hpp"
#include "mmplus/parser/Parser.hpp"

#include <cstdio>
#include <fstream>
#include <iostream>
#include <iterator>
#include <memory>
#include <string>
#include <vector>

namespace {

constexpr const char* kVersion = "0.1.0";

void printUsage(std::ostream& os, const char* prog) {
    os << kVersion << '\n'
       << "mm-plus compiler (Phase 02: lexer + parser)\n"
       << "Usage:\n"
       << "  " << prog << " <file.m>      Tokenize a source file ('-' reads stdin)\n"
       << "  " << prog << " lex <file.m>  Tokenize a source file\n"
       << "  " << prog << " parse <file.m> Parse and print the AST\n"
       << "  " << prog << " --version      Print the compiler version\n"
       << "  " << prog << " --help         Show this help\n"
       << "\n"
       << "check/codegen actions are reserved for later phases.\n";
}

bool readSource(const std::string& path, std::string& out) {
    if (path == "-") {
        out.assign(std::istreambuf_iterator<char>(std::cin), std::istreambuf_iterator<char>());
        return true;
    }
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        std::cerr << "error: cannot open file '" << path << "'\n";
        return false;
    }
    out.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    return true;
}

int runLex(const std::string& file) {
    std::string source;
    if (!readSource(file, source)) return 2;

    mmplus::DiagnosticEngine diags;
    std::vector<mmplus::Token> tokens = mmplus::lex(source, diags);

    for (const mmplus::Token& t : tokens) std::cout << t.describe() << '\n';

    if (!diags.diagnostics().empty()) {
        std::cerr << '\n';
        diags.render(std::cerr, source, file);
    }
    if (diags.hasErrors()) {
        std::cerr << "error: " << diags.errorCount() << " error(s) tokenizing '" << file << "'\n";
        return 1;
    }
    return 0;
}

int runParse(const std::string& file) {
    std::string source;
    if (!readSource(file, source)) return 2;

    mmplus::DiagnosticEngine diags;
    std::vector<mmplus::Token> tokens = mmplus::lex(source, diags);

    if (!diags.hasErrors()) {
        std::unique_ptr<mmplus::ProgramNode> program = mmplus::parse(tokens, diags);
        if (program) mmplus::dumpAst(*program, std::cout);
    }

    if (!diags.diagnostics().empty()) {
        std::cerr << '\n';
        diags.render(std::cerr, source, file);
    }
    if (diags.hasErrors()) {
        std::cerr << "error: " << diags.errorCount() << " error(s) parsing '" << file << "'\n";
        return 1;
    }
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    std::string action = "lex";
    std::string file;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            printUsage(std::cout, argv[0]);
            return 0;
        }
        if (arg == "-V" || arg == "--version") {
            std::cout << "mm-plus " << kVersion << '\n';
            return 0;
        }
        if (arg == "lex" || arg == "parse" || arg == "check" || arg == "codegen") {
            action = arg;
            continue;
        }
        if (arg.size() > 1 && arg[0] == '-') {  // a bare '-' means stdin
            std::cerr << "error: unknown option '" << arg << "'\n";
            printUsage(std::cerr, argv[0]);
            return 2;
        }
        if (file.empty()) {
            file = arg;
        } else {
            std::cerr << "error: too many arguments\n";
            printUsage(std::cerr, argv[0]);
            return 2;
        }
    }

    if (file.empty()) {
        printUsage(std::cerr, argv[0]);
        return 2;
    }

    if (action == "lex") return runLex(file);
    if (action == "parse") return runParse(file);

    std::cerr << "error: the '" << action
              << "' phase is not implemented yet (lexer and parser are implemented; "
                 "check/codegen come later)\n";
    return 2;
}