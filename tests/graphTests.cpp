// Тести побудови графа, степенів вершин і компонент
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
            EXPECT_TRUE(graph_no_loops.validate_invariants());
            BuildOptions with_loops{};
            with_loops.allow_self_loops = true;
            OverlapGraph graph_with_loops{std::move(fragments), with_loops};
            ASSERT_EQ(graph_with_loops.neighbors(0).size(), 1U);
            EXPECT_EQ(graph_with_loops.neighbors(0)[0].to, 0U);
            EXPECT_EQ(graph_with_loops.nodes()[0].in_degree, 1U);
            EXPECT_EQ(graph_with_loops.nodes()[0].out_degree, 1U);
            EXPECT_TRUE(graph_with_loops.validate_invariants());
        }

        TEST(OverlapGraphTest, WeakComponentsIgnoreEdgeDirection)
        {
            std::vector<Fragment> fragments{
                make_fragment(0, "1122"),
                make_fragment(1, "2233"),
                make_fragment(2, "4422"),
                make_fragment(3, "9900"),
            };
            const OverlapGraph graph{std::move(fragments), BuildOptions{}};
            const Components result = graph.weak_components();
            EXPECT_EQ(result.count, 2U);
            EXPECT_EQ(result.component[0], result.component[1]);
            EXPECT_EQ(result.component[0], result.component[2]);
            EXPECT_NE(result.component[0], result.component[3]);
        }

        TEST(OverlapGraphTest, EmptyGraphHasNoComponents)
        {
            const OverlapGraph graph{{}, BuildOptions{}};
            EXPECT_EQ(graph.weak_components().count, 0U);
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