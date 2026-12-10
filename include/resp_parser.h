
#ifndef RESP_PARSER_H
#define RESP_PARSER_H

#include <cstddef>
#include <string>
#include <vector>

enum class ParseResult {
    Incomplete,
    Complete,
    Invalid
};

ParseResult parse_resp_command(
    const std::string& input,
    std::vector<std::string>& args,
    std::size_t& consumed
);

#endif
