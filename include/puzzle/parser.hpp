#pragma once

#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

#include "puzzle/fragment.hpp"

namespace puzzle
{
    struct ParseOptions
    {
        std::size_t overlap_len = 2;
        bool skip_empty = true;
    };

    // кидає std::runtime_error, якщо файл не відкривається або має зайві символи
    [[nodiscard]] std::vector<Fragment> parse_fragments_file(
        const std::filesystem::path &path,
        const ParseOptions &options = {});
}