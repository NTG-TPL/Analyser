#pragma once

#include <iosfwd>
#include <string>
#include <vector>

namespace analyser::file {

struct File {
    File(const std::string &filename);
    std::string name;
    std::string ast;
    std::vector<std::string> source_lines;

private:
    std::vector<std::string> ReadSourceFile(std::ifstream &file);
    std::string GetAst(const std::string &filename);
};

}  // namespace analyser::file
