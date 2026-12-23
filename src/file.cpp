#include "file.hpp"

#include <sys/wait.h>

#include <array>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <ranges>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace analyser::file {

namespace rv = std::ranges::views;
namespace rs = std::ranges;

File::File(const std::string &filename) : name{filename} {
    std::ifstream file(name);

    if (!file.is_open() || !std::filesystem::is_regular_file(name)) {
        throw std::invalid_argument("Can't open file " + filename);
    }
    ast = GetAst(filename);
    source_lines = ReadSourceFile(file);
    if (file.bad()) {
        throw std::runtime_error("Cannot read source file: " + filename);
    }
}

std::vector<std::string> File::ReadSourceFile(std::ifstream &file) {
    std::vector<std::string> lines;
    std::string line;
    while (std::getline(file, line)) {
        lines.push_back(line);
    }
    return lines;
}

std::string File::GetAst(const std::string &filename) {
    constexpr std::string_view escaped_quote = "'\\''";
    const auto escaped_path = filename | rv::split('\'') | rv::join_with(escaped_quote) | rs::to<std::string>();
    const auto command = command_prefix + "-- '" + escaped_path + "' 2>&1";
    std::unique_ptr<FILE, decltype(&pclose)> pipe(popen(command.c_str(), "r"), pclose);
    if (!pipe) {
        throw std::runtime_error("Cannot start tree-sitter for " + filename + ": " + std::strerror(errno));
    }

    std::string result;
    std::array<char, 256> buffer;
    while (fgets(buffer.data(), buffer.size(), pipe.get())) {
        result += buffer.data();
    }
    if (ferror(pipe.get())) {
        throw std::runtime_error("Cannot read tree-sitter output for " + filename);
    }
    constexpr int pclose_error = -1;
    const int status = pclose(pipe.release());
    if (status == pclose_error) {
        throw std::runtime_error("Cannot wait for tree-sitter for " + filename + ": " + std::strerror(errno));
    }
    if (result.empty()) {
        throw std::runtime_error("No tree-sitter output for " + filename);
    }
    if (!WIFEXITED(status) || WEXITSTATUS(status) != EXIT_SUCCESS) {
        const auto is_line_break = [](char ch) { return ch == '\r' || ch == '\n'; };
        const auto diagnostic = result | rv::reverse | rv::drop_while(is_line_break) |
                                rv::take_while(std::not_fn(is_line_break)) | rv::reverse | rs::to<std::string>();
        throw std::runtime_error("tree-sitter failed to parse " + filename + ": " + diagnostic);
    }
    return result;
}

}  // namespace analyser::file
