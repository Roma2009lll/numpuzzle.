#pragma once

#include "puzzle/fragment.hpp"

#include <cstddef>
#include <span>
#include <vector>

namespace puzzle
{
    struct Node
    {
        std::size_t fragment_id{};
        std::size_t in_degree{};
        std::size_t out_degree{};
    };

    struct Edge
    {
        std::size_t to{};
    };

    struct BuildOptions
    {
        bool allow_self_loops{false};
    };

    // Компоненти слабкої зв'язності: component[i] це номер компоненти i-ї вершини
    struct Components
    {
        std::vector<std::size_t> component;
        std::size_t count{};
    };

    // Орієнтований граф: вершина це фрагмент, ребро означає "можна приставити далі"
    class OverlapGraph
    {
    private:
        std::vector<Fragment> fragments_;
        std::vector<Node> nodes_;
        std::vector<std::vector<Edge>> adj_;

    public:
        OverlapGraph() = default;

        explicit OverlapGraph(std::vector<Fragment> fragments,
                              const BuildOptions &options = {});

        [[nodiscard]] std::size_t size() const noexcept;

        [[nodiscard]] const std::vector<Fragment> &fragments() const noexcept;

        [[nodiscard]] const std::vector<Node> &nodes() const noexcept;

        [[nodiscard]] const std::vector<std::vector<Edge>> &adj() const noexcept;

        [[nodiscard]] std::span<const Edge> neighbors(std::size_t u) const;

        [[nodiscard]] bool validate_invariants() const;

        [[nodiscard]] Components weak_components() const;
    };
} // namespace puzzle