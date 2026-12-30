#include "puzzle/solver.hpp"

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace puzzle
{
    namespace
    {
        // Порядок стартових вершин: спочатку великі компоненти, в них — фрагменти
        // без попередників і з більшою кількістю продовжень. Ізольовані в кінці.
        [[nodiscard]] std::vector<std::size_t> build_starts(const OverlapGraph &graph,
                                                            const DecompositionResult &decomp,
                                                            bool use_decomposition = true)
        {
            const auto &nodes = graph.nodes();
            const std::size_t size = nodes.size();
            std::vector<std::size_t> best_starts;
            std::vector<std::size_t> active;
            std::vector<std::size_t> isolated;
            best_starts.reserve(size);
            for (std::size_t u = 0; u < size; u++)
            {
                if (nodes[u].out_degree == 0 && nodes[u].in_degree == 0)
                {
                    isolated.push_back(u);
                }
                else
                {
                    active.push_back(u);
                }
            }
            const auto start_cmp = [&nodes](std::size_t a, std::size_t b)
            {
                const bool source_a = nodes[a].in_degree == 0;
                const bool source_b = nodes[b].in_degree == 0;
                if (source_a != source_b)
                {
                    return source_a > source_b;
                }
                if (nodes[a].out_degree != nodes[b].out_degree)
                {
                    return nodes[a].out_degree > nodes[b].out_degree;
                }
                if (nodes[a].in_degree != nodes[b].in_degree)
                {
                    return nodes[a].in_degree < nodes[b].in_degree;
                }
                return a < b;
            };
            if (!use_decomposition || decomp.wcc_component.empty() || decomp.wcc_component.size() != size)
            {
                std::stable_sort(active.begin(), active.end(), start_cmp);
                best_starts.insert(best_starts.end(), active.begin(), active.end());
            }
            else
            {
                std::vector<std::vector<std::size_t>> buckets(decomp.wcc_count);
                for (const auto &node_id : active)
                {
                    const std::size_t comp = decomp.wcc_component[node_id];
                    if (comp < buckets.size())
                    {
                        buckets[comp].push_back(node_id);
                    }
                }
                std::ranges::sort(buckets, std::ranges::greater{}, &std::vector<std::size_t>::size);
                for (auto &bucket : buckets)
                {
                    std::stable_sort(bucket.begin(), bucket.end(), start_cmp);
                    best_starts.insert(best_starts.end(), bucket.begin(), bucket.end());
                }
            }
            best_starts.insert(best_starts.end(), isolated.begin(), isolated.end());
            return best_starts;
        }

        // Склеює фрагменти, спільні дві цифри пишуться лише раз
        [[nodiscard]] std::string assemble_path(const std::vector<std::size_t> &path,
                                                const std::vector<Fragment> &fragments,
                                                std::size_t overlap_len = 2)
        {
            if (path.empty())
            {
                return {};
            }
            std::size_t total_reserve = fragments[path[0]].raw_.size();
            for (std::size_t i = 1; i < path.size(); ++i)
            {
                const auto &raw = fragments[path[i]].raw_;
                total_reserve += (raw.size() > overlap_len) ? (raw.size() - overlap_len) : 0;
            }
            std::string result;
            result.reserve(total_reserve);
            result += fragments[path[0]].raw_;
            for (std::size_t i = 1; i < path.size(); ++i)
            {
                const std::string_view raw = fragments[path[i]].raw_;
                if (raw.size() > overlap_len)
                {
                    result.append(raw.substr(overlap_len));
                }
            }
            return result;
        }

        // Скільки нових цифр додає фрагмент, приєднаний до ланцюжка
        [[nodiscard]] std::size_t added_length(const Fragment &fragment,
                                               std::size_t overlap_len) noexcept
        {
            return fragment.raw_.size() > overlap_len ? fragment.raw_.size() - overlap_len : 0;
        }

        // Порівнюємо за довжиною в цифрах, а не за кількістю фрагментів.
        // Якщо довжини однакові, беремо лексикографічно більший рядок.
        [[nodiscard]] bool is_better_path(const std::vector<std::size_t> &candidate,
                                          std::size_t candidate_len,
                                          const std::vector<std::size_t> &best,
                                          std::size_t best_len,
                                          const std::vector<Fragment> &fragments,
                                          std::size_t overlap_len = 2)
        {
            if (best.empty() || candidate_len != best_len)
            {
                return best.empty() || candidate_len > best_len;
            }
            return assemble_path(candidate, fragments, overlap_len) >
                   assemble_path(best, fragments, overlap_len);
        }

        // BFS по невикористаних вершинах: верхня оцінка, скільки цифр ще можна додати.
        // token замість очищення seen перед кожним обходом.
        [[nodiscard]] std::size_t reachable_length(
            const std::vector<std::vector<Edge>> &adj,
            const std::vector<Fragment> &fragments,
            std::size_t overlap_len,
            std::size_t start,
            const std::vector<bool> &visited,
            std::vector<std::uint32_t> &seen,
            std::uint32_t token,
            std::vector<std::size_t> &queue)
        {
            queue.clear();
            std::size_t total = 0;
            const auto visit = [&](std::size_t v)
            {
                if (v < visited.size() && !visited[v] && seen[v] != token)
                {
                    seen[v] = token;
                    queue.push_back(v);
                    total += added_length(fragments[v], overlap_len);
                }
            };
            for (const auto &edge : adj[start])
            {
                visit(edge.to);
            }
            for (std::size_t head = 0; head < queue.size(); ++head)
            {
                for (const auto &edge : adj[queue[head]])
                {
                    visit(edge.to);
                }
            }
            return total;
        }

        // Перебір з поверненням: будує ланцюжок і запам'ятовує найдовший.
        // max_steps обмежує перебір, бо в гіршому випадку він експоненційний.
        void dfs(std::size_t u,
                 const std::vector<std::vector<Edge>> &adj,
                 const std::vector<Fragment> &fragments,
                 std::size_t overlap_len,
                 std::vector<std::size_t> &path,
                 std::vector<bool> &visited,
                 std::vector<std::size_t> &best_path,
                 std::size_t path_len,
                 std::size_t &best_len,
                 std::size_t &steps,
                 std::size_t max_steps,
                 std::vector<std::uint32_t> &seen,
                 std::uint32_t &token,
                 std::vector<std::size_t> &queue,
                 bool enable_pruning = true)
        {
            if (steps >= max_steps)
            {
                return;
            }
            steps++;
            visited[u] = 1;
            path.push_back(u);
            if (is_better_path(path, path_len, best_path, best_len, fragments, overlap_len))
            {
                best_path = path;
                best_len = path_len;
            }
            bool should_prune = false;
            if (enable_pruning && !best_path.empty())
            {
                token++;
                if (token == 0)
                {
                    std::ranges::fill(seen, 0);
                    token = 1;
                }
                const std::size_t reachable =
                    reachable_length(adj, fragments, overlap_len, u, visited, seen, token, queue);
                // відсікаємо гілку, яка вже не зможе наздогнати найкращий результат
                if (path_len + reachable < best_len)
                {
                    should_prune = true;
                }
            }
            if (!should_prune && steps < max_steps)
            {
                for (const auto &edge : adj[u])
                {
                    const std::size_t v = edge.to;
                    if (v < visited.size() && visited[v] == 0)
                    {
                        dfs(v, adj, fragments, overlap_len, path, visited,
                            best_path, path_len + added_length(fragments[v], overlap_len),
                            best_len, steps, max_steps,
                            seen, token, queue, enable_pruning);
                        if (steps >= max_steps)
                        {
                            break;
                        }
                    }
                }
            }
            path.pop_back();
            visited[u] = 0;
        }
    }

    void Solver::validate_graph() const
    {
        // не assert, бо в Release він вимикається
        if (!graph_.validate_invariants())
        {
            throw std::logic_error("Overlap graph is inconsistent");
        }
    }

    DecompositionResult Solver::decompose_graph() const
    {
        return graph_.decompose();
    }

    Solver::Solver(const std::filesystem::path &input_path,
                   const ParseOptions &parse_options,
                   const BuildOptions &build_options,
                   const SolveOptions &solve_options)
        : options_(solve_options)
    {
        if (parse_options.overlap_len != 2)
        {
            throw std::invalid_argument("Only overlap_len = 2 is supported");
        }
        fragments_ = parse_fragments_file(input_path, parse_options);
        graph_ = OverlapGraph(fragments_, build_options);
        validate_graph();
        decomposition_ = decompose_graph();
    }

    const std::vector<Fragment> &Solver::fragments() const noexcept
    {
        return fragments_;
    }

    const OverlapGraph &Solver::graph() const noexcept
    {
        return graph_;
    }

    const DecompositionResult &Solver::decomposition() const noexcept
    {
        return decomposition_;
    }

    SolveResult Solver::solve() const
    {
        SolveResult result;
        if (fragments_.empty() || graph_.nodes().empty())
        {
            result.status = SolveStatus::Empty;
            return result;
        }
        const std::size_t n = graph_.nodes().size();
        const auto &adj = graph_.adj();
        const std::size_t overlap_len = 2;
        const std::vector<std::size_t> starts =
            build_starts(graph_, decomposition_, options_.use_decomposition);
        std::vector<std::size_t> path;
        path.reserve(n);
        std::vector<bool> visited(n, false);
        std::vector<std::size_t> best_path;
        std::vector<std::uint32_t> seen(n, 0);
        std::uint32_t token = 0;
        std::vector<std::size_t> queue;
        queue.reserve(n);
        std::size_t best_len = 0;
        std::size_t steps = 0;
        const std::size_t max_steps = options_.max_steps;
        for (std::size_t start : starts)
        {
            if (steps >= max_steps || start >= n)
            {
                break;
            }
            if (best_path.size() == n)
            {
                break;
            }
            // перший фрагмент входить у результат повністю
            dfs(start, adj, fragments_, overlap_len,
                path, visited, best_path,
                fragments_[start].raw_.size(), best_len,
                steps, max_steps, seen, token, queue, true);
        }
        result.path = std::move(best_path);
        result.assembled = assemble_path(result.path, fragments_, overlap_len);
        result.steps = steps;
        // Exact: перебір завершено, BudgetExhausted: результат може бути не найдовшим
        if (result.path.empty())
        {
            result.status = SolveStatus::Empty;
        }
        else if (steps >= max_steps && result.path.size() < n)
        {
            result.status = SolveStatus::BudgetExhausted;
        }
        else
        {
            result.status = SolveStatus::Exact;
        }
        return result;
    }
}