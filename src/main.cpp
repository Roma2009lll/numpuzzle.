#include "puzzle/solver.hpp"

#include <charconv>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <string_view>
#include <system_error>

namespace puzzle
{
    namespace
    {
        std::string_view to_string(puzzle::SolveStatus status) noexcept
        {
            switch (status)
            {
            case puzzle::SolveStatus::Empty:
                return "Empty";
            case puzzle::SolveStatus::Exact:
                return "Exact";
            case puzzle::SolveStatus::BudgetExhausted:
                return "BudgetExhausted";
            }
            return "Unknown";
        }

        bool parse_max_steps(std::string_view arg, std::size_t &out)
        {
            if (arg.empty())
            {
                return false;
            }
            const auto [ptr, ec] = std::from_chars(
                arg.data(), arg.data() + arg.size(), out);
            return ec == std::errc{} && ptr == arg.data() + arg.size() && out > 0;
        }
    }
}

// Коди виходу: 0 успіх, 1 помилка запуску або файлу, 2 неправильний max_steps
int main(int argc, char *argv[])
{
    if (argc < 2 || argc > 3)
    {
        std::cerr << "Usage: " << argv[0] << " <input_path> [max_steps]\n";
        return 1;
    }
    const std::string_view first_arg{argv[1]};
    if (first_arg == "--help" || first_arg == "-h")
    {
        std::cout << "Usage: " << argv[0] << " <input_path> [max_steps]\n";
        return 0;
    }
    puzzle::SolveOptions solve_options{};
    if (argc >= 3)
    {
        std::size_t max_steps = 0;
        if (!puzzle::parse_max_steps(argv[2], max_steps))
        {
            std::cerr << "Invalid max_steps: " << argv[2] << '\n';
            return 2;
        }
        solve_options.max_steps = max_steps;
    }
    try
    {
        const puzzle::Solver solver{argv[1], {}, {}, solve_options};
        const puzzle::SolveResult result = solver.solve();

        std::cout << "status: " << puzzle::to_string(result.status) << '\n'
                  << "steps: " << result.steps << '\n'
                  << "fragments_in_path: " << result.path.size() << '\n'
                  << "assembled: " << result.assembled << '\n';
        if (result.status == puzzle::SolveStatus::BudgetExhausted)
        {
            std::cerr << "Step limit reached, the result may not be the longest. Try a bigger max_steps.\n";
        }
    }
    catch (const std::exception &ex)
    {
        std::cerr << "Error: " << ex.what() << '\n';
        return 1;
    }
    return 0;
}