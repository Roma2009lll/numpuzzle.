// Тести побудови графа, степенів вершин і опцій
#include "puzzle/graph.hpp"

#include <gtest/gtest.h>

#include <stdexcept>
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

        TEST(OverlapGraphTest, EmptyGraphInvariantsAndStats)
        {
            OverlapGraph graph{{}, BuildOptions{}};
            EXPECT_EQ(graph.size(), 0U);
            EXPECT_TRUE(graph.fragments().empty());
            EXPECT_TRUE(graph.nodes().empty());
            EXPECT_TRUE(graph.adj().empty());
            EXPECT_TRUE(graph.validate_invariants());
            EXPECT_EQ(graph.largest_scc_size(), 0U);
            const GraphStats stats = graph.compute_stats();
            EXPECT_EQ(stats.vertices, 0U);
            EXPECT_EQ(stats.edges, 0U);
            EXPECT_EQ(stats.self_loops, 0U);
            EXPECT_EQ(stats.isolated_vertices, 0U);
            EXPECT_EQ(stats.sources, 0U);
            EXPECT_EQ(stats.sinks, 0U);
            EXPECT_EQ(stats.max_in_degree, 0U);
            EXPECT_EQ(stats.max_out_degree, 0U);
            EXPECT_EQ(stats.largest_scc_size, 0U);
        }

        TEST(OverlapGraphTest, BuildsEdgesByPrefixSuffixAndValidatesInvariants)
        {
            std::vector<Fragment> fragments{
                make_fragment(0, "0123"),
                make_fragment(1, "2345"),
                make_fragment(2, "4599"),
                make_fragment(3, "4510"),
                make_fragment(4, "7788"),
            };
            OverlapGraph graph{std::move(fragments), BuildOptions{}};
            EXPECT_EQ(graph.size(), 5U);
            EXPECT_TRUE(graph.validate_invariants());
            ASSERT_EQ(graph.neighbors(0).size(), 1U);
            EXPECT_EQ(graph.neighbors(0)[0].to, 1U);
            ASSERT_EQ(graph.neighbors(1).size(), 2U);
            EXPECT_EQ(graph.neighbors(1)[0].to, 2U);
            EXPECT_EQ(graph.neighbors(1)[1].to, 3U);
            EXPECT_TRUE(graph.neighbors(2).empty());
            EXPECT_TRUE(graph.neighbors(3).empty());
            EXPECT_TRUE(graph.neighbors(4).empty());
            EXPECT_EQ(graph.nodes()[0].out_degree, 1U);
            EXPECT_EQ(graph.nodes()[1].in_degree, 1U);
            EXPECT_EQ(graph.nodes()[1].out_degree, 2U);
            EXPECT_EQ(graph.nodes()[2].in_degree, 1U);
            EXPECT_EQ(graph.nodes()[3].in_degree, 1U);
            const GraphStats stats = graph.compute_stats();
            EXPECT_EQ(stats.vertices, 5U);
            EXPECT_EQ(stats.edges, 3U);
            EXPECT_EQ(stats.self_loops, 0U);
            EXPECT_EQ(stats.isolated_vertices, 1U);
            EXPECT_EQ(stats.sources, 1U);
            EXPECT_EQ(stats.sinks, 2U);
            EXPECT_EQ(stats.max_in_degree, 1U);
            EXPECT_EQ(stats.max_out_degree, 2U);
            EXPECT_EQ(stats.largest_scc_size, 1U);
        }

        TEST(OverlapGraphTest, SelfLoopsRespectBuildOptions)
        {
            std::vector<Fragment> fragments{
                make_fragment(0, "1212"),
            };
            BuildOptions no_loops{};
            no_loops.allow_self_loops = false;
            OverlapGraph graph_no_loops{fragments, no_loops};
            EXPECT_TRUE(graph_no_loops.neighbors(0).empty());
            EXPECT_EQ(graph_no_loops.compute_stats().self_loops, 0U);
            EXPECT_TRUE(graph_no_loops.validate_invariants());
            BuildOptions with_loops{};
            with_loops.allow_self_loops = true;
            OverlapGraph graph_with_loops{std::move(fragments), with_loops};
            ASSERT_EQ(graph_with_loops.neighbors(0).size(), 1U);
            EXPECT_EQ(graph_with_loops.neighbors(0)[0].to, 0U);
            EXPECT_EQ(graph_with_loops.nodes()[0].in_degree, 1U);
            EXPECT_EQ(graph_with_loops.nodes()[0].out_degree, 1U);
            EXPECT_EQ(graph_with_loops.compute_stats().self_loops, 1U);
            EXPECT_TRUE(graph_with_loops.validate_invariants());
        }

        TEST(OverlapGraphTest, DeduplicateEdgesRespectsBuildOptions)
        {
            std::vector<Fragment> fragments{
                make_fragment(0, "1234"),
                make_fragment(1, "3456"),
                make_fragment(2, "3478"),
                make_fragment(3, "3456"),
            };
            BuildOptions dedup_opts{};
            dedup_opts.deduplicate_edges = true;
            OverlapGraph dedup_graph{fragments, dedup_opts};
            const auto edges = dedup_graph.neighbors(0);
            EXPECT_EQ(edges.size(), 3U);
            EXPECT_TRUE(dedup_graph.validate_invariants());
            BuildOptions keep_dups_opts{};
            keep_dups_opts.deduplicate_edges = false;
            OverlapGraph keep_dups_graph{std::move(fragments), keep_dups_opts};
            EXPECT_EQ(keep_dups_graph.neighbors(0).size(), 3U);
            EXPECT_TRUE(keep_dups_graph.validate_invariants());
        }

        TEST(OverlapGraphTest, LargestSccSizeOnCycle)
        {
            std::vector<Fragment> fragments{
                make_fragment(0, "1020"),
                make_fragment(1, "2030"),
                make_fragment(2, "3010"),
            };
            OverlapGraph graph{std::move(fragments), BuildOptions{}};
            EXPECT_TRUE(graph.validate_invariants());
            EXPECT_EQ(graph.largest_scc_size(), 3U);
            EXPECT_EQ(graph.compute_stats().largest_scc_size, 3U);
        }

        TEST(OverlapGraphTest, NeighborsOutOfRangeThrows)
        {
            std::vector<Fragment> fragments{
                make_fragment(0, "007148"),
            };
            OverlapGraph graph{std::move(fragments), BuildOptions{}};
            EXPECT_THROW((void)graph.neighbors(1), std::out_of_range);
        }

    }
}