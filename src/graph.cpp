#include "puzzle/graph.hpp"

#include <array>
#include <limits>
#include <queue>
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

    // BFS по графу без урахування напрямку ребер
    Components OverlapGraph::weak_components() const
    {
        const std::size_t size = adj_.size();
        std::vector<std::vector<std::size_t>> undirected(size);
        for (std::size_t u = 0; u < size; u++)
        {
            for (const Edge &edge : adj_[u])
            {
                undirected[u].push_back(edge.to);
                undirected[edge.to].push_back(u);
            }
        }
        constexpr std::size_t unvisited = std::numeric_limits<std::size_t>::max();
        Components result{};
        result.component.assign(size, unvisited);
        std::queue<std::size_t> q;
        for (std::size_t start = 0; start < size; start++)
        {
            if (result.component[start] != unvisited)
            {
                continue;
            }
            const std::size_t id = result.count++;
            result.component[start] = id;
            q.push(start);
            while (!q.empty())
            {
                const std::size_t u = q.front();
                q.pop();
                for (const std::size_t v : undirected[u])
                {
                    if (result.component[v] == unvisited)
                    {
                        result.component[v] = id;
                        q.push(v);
                    }
                }
            }
        }
        return result;
    }
}