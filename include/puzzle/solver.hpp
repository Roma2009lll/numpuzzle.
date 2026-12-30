#pragma once

#include "puzzle/fragment.hpp"
#include "puzzle/graph.hpp"
#include "puzzle/parser.hpp"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace puzzle
{
    enum class SolveStatus : uint8_t
    {
        Empty,
        Exact,
        BudgetExhausted
    };

    struct SolveOptions
    {
        // 1 млн було замало: на data/fragments_142.txt виходило 65 фрагментів замість 67
        std::size_t max_steps{100000000};
        bool use_decomposition{true};
    };

    struct SolveResult
    {
        SolveStatus status{SolveStatus::Empty};
        std::vector<std::size_t> path;
        std::string assembled;
        std::size_t steps{};
    };

    // Читає файл, будує граф і шукає найдовший ланцюжок
    class Solver
    {
    private:
        std::vector<Fragment> fragments_;
        OverlapGraph graph_;
        DecompositionResult decomposition_;
        SolveOptions options_{};

        void validate_graph() const;

        [[nodiscard]] DecompositionResult decompose_graph() const;

    public:
        Solver() = default;

        explicit Solver(const std::filesystem::path &input_path,
                        const ParseOptions &parse_options = {},
                        const BuildOptions &build_options = {},
                        const SolveOptions &solve_options = {});

        [[nodiscard]] const std::vector<Fragment> &fragments() const noexcept;

        [[nodiscard]] const OverlapGraph &graph() const noexcept;

        [[nodiscard]] const DecompositionResult &decomposition() const noexcept;

        [[nodiscard]] SolveResult solve() const;
    };
} // namespace puzzle