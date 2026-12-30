// Тести компонент зв'язності та розбиття на блоки
#include "puzzle/graph.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <string>
#include <vector>

namespace puzzle
{
    namespace
    {

        Fragment make_fragment(int id, const std::string &raw, std::size_t overlap_len = 2)
        {
            return Fragment(id, raw, overlap_len);
        }

        TEST(GraphDecomposeTest, EmptyGraphReturnsEmptyResult)
        {
            OverlapGraph graph{{}, BuildOptions{}};
            const DecompositionResult res = graph.decompose();
            EXPECT_EQ(res.wcc_count, 0U);
            EXPECT_EQ(res.scc_count, 0U);
            EXPECT_TRUE(res.wcc_component.empty());
            EXPECT_TRUE(res.scc_component.empty());
            EXPECT_TRUE(res.scc_to_block.empty());
            EXPECT_TRUE(res.blocks.empty());
            EXPECT_TRUE(res.solver_queue.empty());
        }

        TEST(GraphDecomposeTest, RunTarjanFindsCycleAndLargestScc)
        {
            std::vector<Fragment> fragments{
                make_fragment(0, "1020"),
                make_fragment(1, "2030"),
                make_fragment(2, "3010"),
                make_fragment(3, "3099"),
            };
            OverlapGraph graph{std::move(fragments), BuildOptions{}};
            const TarjanState state = run_tarjan(graph.adj());
            EXPECT_EQ(state.sccs.size(), 2U);
            EXPECT_EQ(state.largest_scc, 3U);
            EXPECT_EQ(state.node_to_scc[0], state.node_to_scc[1]);
            EXPECT_EQ(state.node_to_scc[1], state.node_to_scc[2]);
            EXPECT_NE(state.node_to_scc[0], state.node_to_scc[3]);
        }

        TEST(GraphDecomposeTest, DecomposesMultipleWccsAndIsolatedNodes)
        {
            std::vector<Fragment> fragments{
                make_fragment(0, "1122"),
                make_fragment(1, "2233"),
                make_fragment(2, "4455"),
                make_fragment(3, "9900"),
            };
            OverlapGraph graph{std::move(fragments), BuildOptions{}};
            const DecompositionResult res = graph.decompose();
            EXPECT_EQ(res.wcc_count, 3U);
            EXPECT_EQ(res.scc_count, 4U);
            EXPECT_EQ(res.wcc_component[0], res.wcc_component[1]);
            EXPECT_NE(res.wcc_component[0], res.wcc_component[2]);
            EXPECT_NE(res.wcc_component[0], res.wcc_component[3]);
            EXPECT_NE(res.wcc_component[2], res.wcc_component[3]);
            EXPECT_TRUE(res.solver_queue.empty());
        }

        TEST(GraphDecomposeTest, FoldsTrivialChainIntoFoldedChainBlock)
        {
            std::vector<Fragment> fragments{
                make_fragment(0, "0102"),
                make_fragment(1, "0203"),
                make_fragment(2, "0304"),
            };
            OverlapGraph graph{std::move(fragments), BuildOptions{}};
            const DecompositionResult res = graph.decompose();
            EXPECT_EQ(res.wcc_count, 1U);
            EXPECT_EQ(res.scc_count, 3U);
            ASSERT_EQ(res.blocks.size(), 1U);
            EXPECT_EQ(res.blocks[0].kind, BlockKind::FoldedChain);
            EXPECT_FALSE(res.blocks[0].needs_solver);
            EXPECT_EQ(res.blocks[0].scc_nodes.size(), 3U);
            EXPECT_TRUE(res.solver_queue.empty());
        }

        TEST(GraphDecomposeTest, IdentifiesCyclicSccAndQueuesForSolver)
        {
            std::vector<Fragment> fragments{
                make_fragment(0, "1020"),
                make_fragment(1, "2030"),
                make_fragment(2, "3010"),
            };
            OverlapGraph graph{std::move(fragments), BuildOptions{}};
            const DecompositionResult res = graph.decompose();
            EXPECT_EQ(res.wcc_count, 1U);
            EXPECT_EQ(res.scc_count, 1U);
            ASSERT_EQ(res.blocks.size(), 1U);
            EXPECT_EQ(res.blocks[0].kind, BlockKind::CyclicScc);
            EXPECT_TRUE(res.blocks[0].needs_solver);
            ASSERT_EQ(res.solver_queue.size(), 1U);
            EXPECT_EQ(res.solver_queue[0], res.blocks[0].id);
        }

        TEST(GraphDecomposeTest, IdentifiesBranchingBlockAndMapsAllSccs)
        {
            std::vector<Fragment> fragments{
                make_fragment(0, "1020"),
                make_fragment(1, "2030"),
                make_fragment(2, "2040"),
            };
            OverlapGraph graph{std::move(fragments), BuildOptions{}};
            const DecompositionResult res = graph.decompose();
            EXPECT_EQ(res.wcc_count, 1U);
            EXPECT_EQ(res.scc_count, 3U);
            EXPECT_EQ(res.scc_to_block.size(), 3U);

            bool found_branching = false;
            for (const auto &block : res.blocks)
            {
                if (block.kind == BlockKind::Branching)
                {
                    found_branching = true;
                    EXPECT_TRUE(block.needs_solver);
                    EXPECT_NE(std::find(res.solver_queue.begin(), res.solver_queue.end(), block.id),
                              res.solver_queue.end());
                }
                for (std::size_t scc : block.scc_nodes)
                {
                    EXPECT_EQ(res.scc_to_block[scc], block.id);
                }
            }
            EXPECT_TRUE(found_branching);
        }

    }
}