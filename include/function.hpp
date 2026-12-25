#pragma once

#include <optional>
#include <string>
#include <vector>

#include "ast_node.hpp"
#include "file.hpp"

namespace analyser::function {

struct Function {
    std::string filename;
    std::optional<std::string> class_name;
    std::string name;
    std::vector<AstNode> ast;
    std::vector<std::string> source_lines;
};

struct FunctionExtractor {
    std::vector<Function> Get(const analyser::file::File &file);
};

}  // namespace analyser::function
