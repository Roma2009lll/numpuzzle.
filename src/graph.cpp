#include "puzzle/graph.hpp"

#include <algorithm>
#include <array>
#include <stdexcept>
#include <utility>
#include <ranges>

namespace puzzle
{
    OverlapGraph::OverlapGraph(std::vector<Fragment> fragments,
                               const BuildOptions &options) : fragments_(std::move(fragments))
    {
        const std::size_t size = fragments_.size();
        auto view = fragments_ | std::views::transform([](const Fragment &f)
                                                       { return Node(static_cast<std::size_t>(f.id_), 0, 0); });
        nodes_.assign(view.begin(), view.end());
        adj_.assign(size, {});
        // Групуємо фрагменти за першими двома цифрами (00..99),
        // щоб не порівнювати кожен з кожним
        std::array<std::vector<std::size_t>, 100> prefix_buckets{};
        for (std::size_t i = 0; i < size; i++)
        {
            const auto p = static_cast<std::size_t>(fragments_[i].prefix_);
            if (p >= prefix_buckets.size() || fragments_[i].suffix_ >= 100)
            {
                throw std::invalid_argument("Only two-digit overlaps are supported");
            }
            prefix_buckets[p].push_back(i);
        }
        // Ребро u -> v: кінець u збігається з початком v
        for (std::size_t u = 0; u < size; u++)
        {
            const auto s = static_cast<std::size_t>(fragments_[u].suffix_);
            auto &edges = adj_[u];
            for (std::size_t v : prefix_buckets[s])
            {
                if (u == v && !options.allow_self_loops)
                {
                    continue;
                }
                if (options.deduplicate_edges)
                {
                    const bool exists = std::ranges::any_of(
                        edges, [v](const Edge &e)
                        { return e.to == v; });
                    if (exists)
                    {
                        continue;
                    }
                }
                edges.push_back(Edge{v});
                nodes_[u].out_degree++;
                nodes_[v].in_degree++;
            }
        }
    }

    std::size_t OverlapGraph::size() const noexcept
    {
        return fragments_.size();
    }

    const std::vector<Fragment> &OverlapGraph::fragments() const noexcept
    {
        return fragments_;
    }

    const std::vector<Node> &OverlapGraph::nodes() const noexcept
    {
        return nodes_;
    }

    std::span<const Edge> OverlapGraph::neighbors(std::size_t u) const
    {
        return adj_.at(u);
    }

    const std::vector<std::vector<Edge>> &OverlapGraph::adj() const noexcept
    {
        return adj_;
    }

    // Самоперевірка: ребра та степені вершин узгоджені між собою
    bool OverlapGraph::validate_invariants() const
    {
        const std::size_t size = fragments_.size();
        if (nodes_.size() != size || adj_.size() != size)
        {
            return false;
        }
        std::vector<std::size_t> actual_in_degree(size, 0);
        for (std::size_t u = 0; u < size; u++)
        {
            const auto &edges = adj_[u];
            if (nodes_[u].out_degree != edges.size())
            {
                return false;
            }
            for (std::size_t i = 0; i < edges.size(); i++)
            {
                const std::size_t v = edges[i].to;
                if (v >= size)
                {
                    return false;
                }
                if (fragments_[u].suffix_ != fragments_[v].prefix_)
                {
                    return false;
                }
                actual_in_degree[v]++;
            }
        }
        for (std::size_t v = 0; v < size; v++)
        {
            if (nodes_[v].in_degree != actual_in_degree[v])
            {
                return false;
            }
        }
        return true;
    }

    std::size_t OverlapGraph::largest_scc_size() const
    {
        return run_tarjan(adj_).largest_scc;
    }

    GraphStats OverlapGraph::compute_stats() const
    {
        GraphStats stats{};
        const std::size_t size = fragments_.size();
        stats.vertices = size;
        for (std::size_t u = 0; u < size; u++)
        {
            const auto &node = nodes_[u];
            const auto &edges = adj_[u];
            stats.edges += edges.size();
            if (node.in_degree > stats.max_in_degree)
            {
                stats.max_in_degree = node.in_degree;
            }
            if (node.out_degree > stats.max_out_degree)
            {
                stats.max_out_degree = node.out_degree;
            }
            if (node.in_degree == 0 && node.out_degree == 0)
            {
                stats.isolated_vertices++;
            }
            else if (node.in_degree == 0)
            {
                stats.sources++;
            }
            else if (node.out_degree == 0)
            {
                stats.sinks++;
            }
            for (const Edge &e : edges)
            {
                if (e.to == u)
                {
                    stats.self_loops++;
                }
            }
        }
        stats.largest_scc_size = largest_scc_size();
        return stats;
    }
}