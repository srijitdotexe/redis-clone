
#include "resp_parser.h"

#include <charconv>

using namespace std;

ParseResult parse_resp_command(
    const string& input,
    vector<string>& args,
    size_t& consumed
) {
    args.clear();
    consumed = 0;

    // Step 1: Read the array header
    size_t line_end = input.find("\r\n");

    if (line_end == string::npos) {
        return ParseResult::Incomplete;
    }

    if (input.empty() || input[0] != '*') {
        return ParseResult::Invalid;
    }

    int count = 0;

    auto result = from_chars(
        input.data() + 1,
        input.data() + line_end,
        count
    );

    if (result.ec != errc{} ||
        result.ptr != input.data() + line_end ||
        count < 1 || count > 16) {
        return ParseResult::Invalid;
    }

    size_t pos = line_end + 2;

    // Step 2: Read each bulk string
    for (int i = 0; i < count; i++) {

        if (pos >= input.size()) {
            return ParseResult::Incomplete;
        }

        if (input[pos] != '$') {
            return ParseResult::Invalid;
        }

        line_end = input.find("\r\n", pos);

        if (line_end == string::npos) {
            return ParseResult::Incomplete;
        }

        int length = 0;

        result = from_chars(
            input.data() + pos + 1,
            input.data() + line_end,
            length
        );

        if (result.ec != errc{} ||
            result.ptr != input.data() + line_end ||
            length < 0 || length > 4096) {
            return ParseResult::Invalid;
        }

        pos = line_end + 2;

        // Have we received the complete payload and terminator?
        if (input.size() - pos < static_cast<size_t>(length) + 2) {
            return ParseResult::Incomplete;
        }

        args.emplace_back(
            input.data() + pos,
            static_cast<size_t>(length)
        );

        pos += static_cast<size_t>(length);

        if (input.compare(pos, 2, "\r\n") != 0) {
            return ParseResult::Invalid;
        }

        pos += 2;
    }

    consumed = pos;
    return ParseResult::Complete;
}
