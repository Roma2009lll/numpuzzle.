#include "puzzle/graph.hpp"

#include <algorithm>
#include <cstdint>
#include <limits>
#include <queue>
#include <utility>
#include <vector>

namespace puzzle
{
    namespace
    {
        struct CondensedDag
        {
            std::vector<std::vector<std::size_t>> adj;
            std::vector<std::size_t> in_degree;
            std::vector<std::size_t> out_degree;
            std::vector<std::size_t> topo_order;
        };

        struct FoldedChain
        {
            std::vector<std::size_t> scc_nodes;
        };

        struct ChainFoldingResult
        {
            std::vector<FoldedChain> chains;
            std::vector<std::size_t> scc_to_chain;
        };

        struct WccResult
        {
            std::vector<std::size_t> component;
            std::size_t count{};
        };

        // Слабо зв'язні компоненти (напрямок ребер не враховуємо)
        WccResult compute_wcc(const std::vector<std::vector<Edge>> &adj)
        {
            const std::size_t size = adj.size();
            std::vector<std::vector<std::size_t>> undirect_adj(size);
            for (std::size_t u = 0; u < size; u++)
            {
                for (const Edge &edge : adj[u])
                {
                    undirect_adj[u].push_back(edge.to);
                    undirect_adj[edge.to].push_back(u);
                }
            }
            WccResult result{};
            result.component.assign(size, std::numeric_limits<std::size_t>::max());
            std::queue<std::size_t> q;
            for (std::size_t start = 0; start < size; start++)
            {
                if (result.component[start] != std::numeric_limits<std::size_t>::max())
                {
                    continue;
                }
                const std::size_t wcc_id = result.count++;
                result.component[start] = wcc_id;
                q.push(start);
                while (!q.empty())
                {
                    const std::size_t u = q.front();
                    q.pop();
                    for (const std::size_t v : undirect_adj[u])
                    {
                        if (result.component[v] == std::numeric_limits<std::size_t>::max())
                        {
                            result.component[v] = wcc_id;
                            q.push(v);
                        }
                    }
                }
            }
            return result;
        }

        // Алгоритм Тар'яна для сильно зв'язних компонент (SCC)
        void tarjan_dfs(std::size_t u, const std::vector<std::vector<Edge>> &adj, TarjanState &state)
        {
            state.disc[u] = state.low[u] = state.timer++;
            state.stack.push_back(u);
            state.on_stack[u] = 1;
            for (const auto &edge : adj[u])
            {
                const std::size_t v = edge.to;
                if (state.disc[v] == TarjanState::kUnvisited)
                {
                    tarjan_dfs(v, adj, state);
                    state.low[u] = std::min(state.low[u], state.low[v]);
                }
                else if (state.on_stack[v] != 0)
                {
                    state.low[u] = std::min(state.low[u], state.disc[v]);
                }
            }
            if (state.low[u] == state.disc[u])
            {
                const std::size_t scc_id = state.sccs.size();
                std::vector<std::size_t> component;
                while (true)
                {
                    const std::size_t v = state.stack.back();
                    state.stack.pop_back();
                    state.on_stack[v] = 0;
                    state.node_to_scc[v] = scc_id;
                    component.push_back(v);
                    if (v == u)
                    {
                        break;
                    }
                }
                if (component.size() > state.largest_scc)
                {
                    state.largest_scc = component.size();
                }
                state.sccs.push_back(std::move(component));
            }
        }

        // Стискає кожну SCC в одну вершину, виходить DAG (+ топологічний порядок)
        CondensedDag build_condensed_dag(const std::vector<std::vector<Edge>> &adj,
                                         const TarjanState &tarjan)
        {
            const std::size_t size = adj.size();
            const std::size_t scc_count = tarjan.sccs.size();
            CondensedDag dag{};
            dag.adj.assign(scc_count, {});
            dag.in_degree.assign(scc_count, 0);
            dag.out_degree.assign(scc_count, 0);
            for (std::size_t u = 0; u < size; u++)
            {
                const std::size_t cu = tarjan.node_to_scc[u];
                for (const Edge &edge : adj[u])
                {
                    const std::size_t cv = tarjan.node_to_scc[edge.to];
                    if (cu != cv)
                    {
                        dag.adj[cu].push_back(cv);
                    }
                }
            }
            for (std::size_t c = 0; c < scc_count; c++)
            {
                auto &neighbors = dag.adj[c];
                std::sort(neighbors.begin(), neighbors.end());
                neighbors.erase(std::unique(neighbors.begin(), neighbors.end()), neighbors.end());
                dag.out_degree[c] = neighbors.size();
                for (const std::size_t v : neighbors)
                {
                    dag.in_degree[v]++;
                }
            }
            std::vector<std::size_t> remaining_in_degree = dag.in_degree;
            std::queue<std::size_t> q;
            for (std::size_t c = 0; c < scc_count; c++)
            {
                if (remaining_in_degree[c] == 0)
                {
                    q.push(c);
                }
            }
            dag.topo_order.reserve(scc_count);
            while (!q.empty())
            {
                const std::size_t c = q.front();
                q.pop();
                dag.topo_order.push_back(c);
                for (const std::size_t v : dag.adj[c])
                {
                    remaining_in_degree[v]--;
                    if (remaining_in_degree[v] == 0)
                    {
                        q.push(v);
                    }
                }
            }
            return dag;
        }

        // Об'єднує ділянки без розгалужень в один блок
        ChainFoldingResult fold_trivial_chains(const CondensedDag &dag)
        {
            static constexpr std::size_t invalid_id = std::numeric_limits<std::size_t>::max();
            const std::size_t size = dag.adj.size();
            std::vector<std::size_t> in_deg(size, 0);
            std::vector<std::size_t> out_deg(size, 0);
            std::vector<std::size_t> single_pred(size, invalid_id);
            for (std::size_t u = 0; u < size; u++)
            {
                out_deg[u] = dag.adj[u].size();
                for (std::size_t v : dag.adj[u])
                {
                    in_deg[v]++;
                    single_pred[v] = u;
                }
            }
            auto is_absorbed = [&](std::size_t v)
            {
                return in_deg[v] == 1 &&
                       single_pred[v] != invalid_id &&
                       out_deg[single_pred[v]] == 1;
            };
            ChainFoldingResult res{};
            res.scc_to_chain.assign(size, invalid_id);
            res.chains.reserve(size);
            for (std::size_t u : dag.topo_order)
            {
                if (res.scc_to_chain[u] != invalid_id || is_absorbed(u))
                {
                    continue;
                }
                const std::size_t chain_id = res.chains.size();
                FoldedChain new_chain{};
                new_chain.scc_nodes.push_back(u);
                res.scc_to_chain[u] = chain_id;
                std::size_t cur = u;
                while (out_deg[cur] == 1)
                {
                    const std::size_t next = dag.adj[cur][0];
                    if (res.scc_to_chain[next] != invalid_id || !is_absorbed(next))
                    {
                        break;
                    }
                    new_chain.scc_nodes.push_back(next);
                    res.scc_to_chain[next] = chain_id;
                    cur = next;
                }
                res.chains.push_back(std::move(new_chain));
            }
            return res;
        }
    }

    TarjanState run_tarjan(const std::vector<std::vector<Edge>> &adj)
    {
        const std::size_t size = adj.size();
        TarjanState state(size);
        for (std::size_t u = 0; u < size; u++)
        {
            if (state.disc[u] == TarjanState::kUnvisited)
            {
                tarjan_dfs(u, adj, state);
            }
        }
        return state;
    }

    // Розбиття графа на блоки. Solver поки використовує з нього лише wcc_component.
    DecompositionResult OverlapGraph::decompose() const
    {
        DecompositionResult result{};
        const std::size_t size = adj_.size();
        if (size == 0)
        {
            return result;
        }
        const WccResult wcc = compute_wcc(adj_);
        const TarjanState tarjan = run_tarjan(adj_);
        const CondensedDag dag = build_condensed_dag(adj_, tarjan);
        const ChainFoldingResult folding = fold_trivial_chains(dag);
        result.wcc_component = wcc.component;
        result.scc_component = tarjan.node_to_scc;
        result.wcc_count = wcc.count;
        result.scc_count = tarjan.sccs.size();
        const std::size_t scc_count = dag.adj.size();
        result.scc_to_block.assign(scc_count, std::numeric_limits<std::size_t>::max());
        result.blocks.reserve(folding.chains.size());
        for (std::size_t i = 0; i < folding.chains.size(); i++)
        {
            const auto &nodes = folding.chains[i].scc_nodes;
            if (nodes.empty())
            {
                continue;
            }
            const std::size_t first_scc = nodes.front();
            const std::size_t first_fragment = tarjan.sccs[first_scc].front();
            const std::size_t wcc_id = wcc.component[first_fragment];
            BlockKind kind = BlockKind::Trivial;
            if (nodes.size() > 1)
            {
                kind = BlockKind::FoldedChain;
            }
            else if (tarjan.sccs[first_scc].size() > 1)
            {
                kind = BlockKind::CyclicScc;
            }
            else if (dag.in_degree[first_scc] > 1 || dag.out_degree[first_scc] > 1)
            {
                kind = BlockKind::Branching;
            }
            const bool needs_solver = (kind == BlockKind::CyclicScc || kind == BlockKind::Branching);
            const std::size_t block_id = result.blocks.size();
            DecomposedBlock block{};
            block.id = block_id;
            block.wcc_id = wcc_id;
            block.kind = kind;
            block.needs_solver = needs_solver;
            block.scc_nodes = nodes;
            for (std::size_t scc : nodes)
            {
                result.scc_to_block[scc] = block_id;
            }
            if (needs_solver)
            {
                result.solver_queue.push_back(block_id);
            }
            result.blocks.push_back(std::move(block));
        }
        return result;
    }
}