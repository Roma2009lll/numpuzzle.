#pragma once

#include "puzzle/fragment.hpp"

#include <cstddef>
#include <span>
#include <vector>
#include <cstdint>
#include <limits>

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

    struct GraphStats
    {
        std::size_t vertices{};
        std::size_t edges{};
        std::size_t self_loops{};
        std::size_t isolated_vertices{};
        std::size_t sources{};
        std::size_t sinks{};
        std::size_t max_in_degree{};
        std::size_t max_out_degree{};
        std::size_t largest_scc_size{};
    };

    // Типи блоків після декомпозиції графа
    enum class BlockKind
    {
        Trivial,
        FoldedChain,
        CyclicScc,
        Branching
    };

    struct DecomposedBlock
    {
        std::size_t id{};
        std::size_t wcc_id{};
        BlockKind kind{BlockKind::Trivial};
        bool needs_solver{false};
        std::vector<std::size_t> scc_nodes;
    };

    struct DecompositionResult
    {
        std::vector<std::size_t> wcc_component;
        std::vector<std::size_t> scc_component;
        std::size_t wcc_count{};
        std::size_t scc_count{};
        std::vector<DecomposedBlock> blocks;
        std::vector<std::size_t> scc_to_block;
        std::vector<std::size_t> solver_queue;
    };

    struct BuildOptions
    {
        bool allow_self_loops{false};
        bool deduplicate_edges{true};
    };

    struct TarjanState
    {
        static constexpr std::size_t kUnvisited = std::numeric_limits<std::size_t>::max();
        std::size_t timer = 0;
        std::size_t largest_scc = 0;
        std::vector<std::size_t> disc;
        std::vector<std::size_t> low;
        std::vector<std::uint8_t> on_stack;
        std::vector<std::size_t> stack;
        std::vector<std::vector<std::size_t>> sccs;
        std::vector<std::size_t> node_to_scc;

        explicit TarjanState(std::size_t size)
            : disc(size, kUnvisited),
              low(size, kUnvisited),
              on_stack(size, 0),
              node_to_scc(size, kUnvisited)
        {
            stack.reserve(size);
        }
    };

    [[nodiscard]] TarjanState run_tarjan(const std::vector<std::vector<Edge>> &adj);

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

        [[nodiscard]] std::size_t largest_scc_size() const;

        [[nodiscard]] GraphStats compute_stats() const;

        [[nodiscard]] DecompositionResult decompose() const;
    };
} // namespace puzzle