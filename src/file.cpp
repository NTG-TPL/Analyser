#include "file.hpp"

#include <sys/wait.h>

#include <array>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <format>
#include <fstream>
#include <functional>
#include <memory>
#include <ranges>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

#include <range/v3/algorithm/for_each.hpp>
#include <range/v3/range/conversion.hpp>
#include <range/v3/view/generate.hpp>
#include <range/v3/view/getlines.hpp>
#include <range/v3/view/take_while.hpp>

namespace analyser::file {

namespace rs3 = ranges;
namespace rv3 = ranges::views;

namespace rv = std::ranges::views;
namespace rs = std::ranges;

namespace {

std::string QuoteShellArgument(std::string_view path) {
    constexpr std::string_view escaped_quote = "'\\''";
    return "'" + (path | rv::split('\'') | rv::join_with(escaped_quote) | rs::to<std::string>()) + "'";
}

std::string BuildParseCommand(std::string_view filename) {
    constexpr std::string_view default_config = "/root/.config/tree-sitter/config.json";
    std::string command = "tree-sitter parse ";
    std::error_code config_error;
    if (const auto *config = std::getenv("ANALYSER_TREE_SITTER_CONFIG")) {
        if (*config) {
            if (!std::filesystem::is_regular_file(config, config_error)) {
                throw std::runtime_error(std::format("Cannot open tree-sitter configuration: {}", config));
            }
            command += "--config-path " + QuoteShellArgument(config) + " ";
        }
    } else if (std::filesystem::exists(default_config, config_error)) {
        command += "--config-path " + QuoteShellArgument(default_config) + " ";
    }
    return command + "-- " + QuoteShellArgument(filename) + " 2>&1";
}

}  // namespace

File::File(const std::string &filename) : name{filename} {
    std::ifstream file(name);

    if (!file.is_open() || !std::filesystem::is_regular_file(name)) {
        throw std::runtime_error(std::format("Cannot open file: {}", filename));
    }
    ast = GetAst(filename);
    source_lines = ReadSourceFile(file);
    if (file.bad()) {
        throw std::runtime_error(std::format("Cannot read source file: {}", filename));
    }
}

std::vector<std::string> File::ReadSourceFile(std::ifstream &file) {
    return rs3::getlines(file) | rs3::to<std::vector<std::string>>();
}

std::string File::GetAst(const std::string &filename) {
    const auto command = BuildParseCommand(filename);
    const auto close_pipe = [](FILE *stream) noexcept { pclose(stream); };
    std::unique_ptr<FILE, decltype(close_pipe)> pipe(popen(command.c_str(), "r"), close_pipe);
    if (!pipe) {
        throw std::runtime_error(std::format("Cannot start tree-sitter for {}: {}", filename, std::strerror(errno)));
    }

    std::string result;
    std::array<char, 256> buffer;
    const auto read_chunk = [&] { return fgets(buffer.data(), buffer.size(), pipe.get()); };
    auto chunks = rv3::generate(read_chunk) | rv3::take_while([](const char *chunk) { return chunk != nullptr; });
    rs3::for_each(chunks, [&result](const char *chunk) { result += chunk; });
    if (ferror(pipe.get())) {
        throw std::runtime_error(std::format("Cannot read tree-sitter output for {}", filename));
    }
    constexpr int pclose_error = -1;
    const int status = pclose(pipe.release());
    if (status == pclose_error) {
        throw std::runtime_error(std::format("Cannot wait for tree-sitter for {}: {}", filename, std::strerror(errno)));
    }
    if (result.empty()) {
        throw std::runtime_error(std::format("No tree-sitter output for {}", filename));
    }
    if (!WIFEXITED(status) || WEXITSTATUS(status) != EXIT_SUCCESS) {
        const auto is_line_break = [](char ch) { return ch == '\r' || ch == '\n'; };
        const auto diagnostic = result |
                                rv::reverse |
                                rv::drop_while(is_line_break) |
                                rv::take_while(std::not_fn(is_line_break)) |
                                rv::reverse |
                                rs::to<std::string>();
        const auto details = diagnostic.contains(filename) ? diagnostic : std::format("{}: {}", filename, diagnostic);
        throw std::runtime_error(std::format("tree-sitter failed to parse {}", details));
    }
    return result;
}

}  // namespace analyser::file
