#include "puzzle/parser.hpp"

#include <cstddef>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace puzzle
{
    namespace
    {
        [[nodiscard]] constexpr std::string_view trim_line(std::string_view line) noexcept
        {
            constexpr std::string_view spaces = " \t\n\r\f\v";
            const std::size_t first = line.find_first_not_of(spaces);
            if (first == std::string_view::npos)
            {
                return {};
            }
            const std::size_t last = line.find_last_not_of(spaces);
            return line.substr(first, last - first + 1);
        }

        [[nodiscard]] constexpr bool is_digit_only(std::string_view text) noexcept
        {
            if (text.empty())
            {
                return false;
            }
            for (const char ch : text)
            {
                if (ch < '0' || ch > '9')
                {
                    return false;
                }
            }
            return true;
        }

        void append_fragment(std::vector<Fragment> &out,
                             std::string_view line,
                             int &next_id,
                             std::size_t overlap_len,
                             std::size_t line_number)
        {
            if (line.size() < overlap_len)
            {
                throw std::runtime_error("Fragment shorter than overlap_len at line " +
                                         std::to_string(line_number));
            }
            out.emplace_back(next_id++, std::string(line), overlap_len);
        }
    } // namespace

    // Один фрагмент на рядок. Все, крім цифр і пробілів по краях, вважаємо помилкою.
    std::vector<Fragment> parse_fragments_file(
        const std::filesystem::path &path,
        const ParseOptions &options)
    {
        std::ifstream input(path);
        if (!input.is_open())
        {
            throw std::runtime_error("Failed to open fragments file: " + path.string());
        }
        std::vector<Fragment> fragments;
        std::string line;
        int next_id = 0;
        std::size_t line_number = 0;
        while (std::getline(input, line))
        {
            line_number++;
            std::string_view content = line;
            // Windows-редактори можуть додавати UTF-8 BOM на початку файлу
            if (line_number == 1 && content.starts_with("\xEF\xBB\xBF"))
            {
                content.remove_prefix(3);
            }
            const std::string_view trimmed = trim_line(content);
            if (trimmed.empty())
            {
                if (options.skip_empty)
                {
                    continue;
                }
                throw std::runtime_error("Empty line at " + std::to_string(line_number));
            }
            if (!is_digit_only(trimmed))
            {
                throw std::runtime_error("Non-digit characters at line " +
                                         std::to_string(line_number));
            }
            append_fragment(fragments, trimmed, next_id, options.overlap_len, line_number);
        }
        if (input.bad())
        {
            throw std::runtime_error("I/O error while reading fragments file: " + path.string());
        }
        return fragments;
    }
} // namespace puzzle