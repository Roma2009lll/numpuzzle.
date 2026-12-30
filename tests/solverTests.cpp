// Тести пошуку найдовшого ланцюжка
#include "puzzle/solver.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <functional>
#include <random>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace puzzle
{
    namespace
    {

        class SolverTest : public ::testing::Test
        {
        protected:
            std::filesystem::path temp_dir_;

            void SetUp() override
            {
                const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
                temp_dir_ = std::filesystem::temp_directory_path() /
                            ("numpuzzle_solver_gtest_" + std::to_string(stamp));
                std::filesystem::create_directories(temp_dir_);
            }

            void TearDown() override
            {
                std::error_code ec;
                std::filesystem::remove_all(temp_dir_, ec);
            }

            std::filesystem::path write_fragments(const std::string &name, const std::string &content)
            {
                const auto path = temp_dir_ / name;
                std::ofstream out(path, std::ios::binary);
                EXPECT_TRUE(out.is_open());
                out.write(content.data(), static_cast<std::streamsize>(content.size()));
                EXPECT_TRUE(out.good());
                return path;
            }

            static bool is_valid_simple_path(const Solver &solver,
                                             const SolveResult &result,
                                             std::size_t overlap_len = 2)
            {
                const auto &fragments = solver.fragments();
                std::vector<bool> used(fragments.size(), false);
                for (std::size_t i = 0; i < result.path.size(); ++i)
                {
                    const std::size_t idx = result.path[i];
                    if (idx >= fragments.size() || used[idx])
                    {
                        return false;
                    }
                    used[idx] = true;
                    if (i > 0)
                    {
                        const std::string_view prev = fragments[result.path[i - 1]].raw_;
                        const std::string_view curr = fragments[idx].raw_;
                        if (prev.substr(prev.size() - overlap_len) != curr.substr(0, overlap_len))
                        {
                            return false;
                        }
                    }
                }
                return true;
            }
        };

        TEST_F(SolverTest, EmptyFileReturnsEmptyStatus)
        {
            const auto path = write_fragments("empty.txt", "");
            Solver solver{path};
            const SolveResult result = solver.solve();
            EXPECT_EQ(result.status, SolveStatus::Empty);
            EXPECT_TRUE(result.path.empty());
            EXPECT_TRUE(result.assembled.empty());
            EXPECT_EQ(result.steps, 0U);
        }

        TEST_F(SolverTest, SingleFragmentExactAndPreservesLeadingZeros)
        {
            const auto path = write_fragments("single.txt", "007148\n");
            Solver solver{path};
            const SolveResult result = solver.solve();
            EXPECT_EQ(result.status, SolveStatus::Exact);
            ASSERT_EQ(result.path.size(), 1U);
            EXPECT_EQ(result.path[0], 0U);
            EXPECT_EQ(result.assembled, "007148");
            EXPECT_TRUE(is_valid_simple_path(solver, result));
        }

        TEST_F(SolverTest, LinearChainAssemblesAllFragments)
        {
            const auto path = write_fragments("chain.txt", "1020\n2030\n3040\n");
            Solver solver{path};
            const SolveResult result = solver.solve();
            EXPECT_EQ(result.status, SolveStatus::Exact);
            EXPECT_EQ(result.path.size(), 3U);
            EXPECT_EQ(result.assembled, "10203040");
            EXPECT_TRUE(is_valid_simple_path(solver, result));
        }

        TEST_F(SolverTest, TieBreakerPrefersLexicographicallyGreaterAssembledString)
        {
            const auto path = write_fragments("tie.txt", "1020\n1030\n");
            Solver solver{path};
            const SolveResult result = solver.solve();
            EXPECT_EQ(result.status, SolveStatus::Exact);
            EXPECT_EQ(result.path.size(), 1U);
            EXPECT_EQ(result.assembled, "1030");
        }

        TEST_F(SolverTest, DisconnectedFragmentsRespectSimplePathLimit)
        {
            const auto path = write_fragments("disconnected.txt", "1122\n3344\n5566\n");
            Solver solver{path};
            const SolveResult result = solver.solve();
            EXPECT_EQ(result.status, SolveStatus::Exact);
            EXPECT_EQ(result.path.size(), 1U);
            EXPECT_TRUE(is_valid_simple_path(solver, result));
        }

        TEST_F(SolverTest, BudgetExhaustedStopsAtMaxSteps)
        {
            const auto path = write_fragments(
                "cycle_branch.txt",
                "1020\n2030\n3010\n2040\n4050\n5020\n3060\n6070\n7030\n");
            SolveOptions opts{};
            opts.max_steps = 2;
            Solver solver{path, {}, {}, opts};
            const SolveResult result = solver.solve();
            EXPECT_EQ(result.status, SolveStatus::BudgetExhausted);
            EXPECT_EQ(result.steps, 2U);
            EXPECT_LT(result.path.size(), solver.fragments().size());
            EXPECT_TRUE(is_valid_simple_path(solver, result));
        }

        TEST_F(SolverTest, UseDecompositionFlagMatchesDefaultOnSmallGraph)
        {
            const auto path = write_fragments("branch.txt", "1020\n2030\n2040\n4050\n");
            SolveOptions with_decomp{};
            with_decomp.use_decomposition = true;
            Solver solver_with{path, {}, {}, with_decomp};
            const SolveResult res_with = solver_with.solve();
            SolveOptions without_decomp{};
            without_decomp.use_decomposition = false;
            Solver solver_without{path, {}, {}, without_decomp};
            const SolveResult res_without = solver_without.solve();
            EXPECT_EQ(res_with.status, SolveStatus::Exact);
            EXPECT_EQ(res_without.status, SolveStatus::Exact);
            EXPECT_EQ(res_with.path.size(), res_without.path.size());
            EXPECT_EQ(res_with.assembled, res_without.assembled);
        }

        TEST_F(SolverTest, PrefersMoreDigitsOverMoreFragments)
        {
            const auto path = write_fragments("length.txt", "1020\n2030\n3040\n55000000000055\n");
            Solver solver{path};
            const SolveResult result = solver.solve();
            EXPECT_EQ(result.assembled, "55000000000055");
        }

        TEST_F(SolverTest, UsesEveryFragmentOfCycleOnce)
        {
            const auto path = write_fragments("cycle.txt", "1020\n2030\n3010\n");
            Solver solver{path};
            const SolveResult result = solver.solve();
            EXPECT_EQ(result.status, SolveStatus::Exact);
            EXPECT_EQ(result.path.size(), 3U);
            EXPECT_EQ(result.assembled.size(), 8U);
            EXPECT_TRUE(is_valid_simple_path(solver, result));
        }

        // звіряємо з повним перебором без відсікань на малих випадкових наборах
        TEST_F(SolverTest, MatchesBruteForceOnRandomInputs)
        {
            std::mt19937 rng{12345};
            const std::vector<std::string> ends{"10", "20", "30", "40"};
            for (int round = 0; round < 200; ++round)
            {
                std::vector<std::string> raws;
                std::string content;
                for (int i = 0; i < 7; ++i)
                {
                    raws.push_back(ends[rng() % ends.size()] + std::string(rng() % 5, '7') +
                                   ends[rng() % ends.size()]);
                    content += raws.back() + '\n';
                }
                std::string best;
                std::vector<bool> used(raws.size(), false);
                const std::function<void(const std::string &)> extend = [&](const std::string &chain)
                {
                    if (chain.size() > best.size() || (chain.size() == best.size() && chain > best))
                    {
                        best = chain;
                    }
                    for (std::size_t i = 0; i < raws.size(); ++i)
                    {
                        if (!used[i] && (chain.empty() || chain.substr(chain.size() - 2) == raws[i].substr(0, 2)))
                        {
                            used[i] = true;
                            extend(chain.empty() ? raws[i] : chain + raws[i].substr(2));
                            used[i] = false;
                        }
                    }
                };
                extend("");
                const Solver solver{write_fragments("random.txt", content)};
                const SolveResult result = solver.solve();
                EXPECT_EQ(result.status, SolveStatus::Exact);
                EXPECT_EQ(result.assembled.size(), best.size()) << content;
                EXPECT_TRUE(is_valid_simple_path(solver, result)) << content;
            }
        }

        TEST_F(SolverTest, RejectsUnsupportedOverlapLength)
        {
            const auto path = write_fragments("overlap.txt", "123456\n456789\n");
            ParseOptions options{};
            options.overlap_len = 3;
            EXPECT_THROW((void)Solver(path, options), std::invalid_argument);
        }

        TEST_F(SolverTest, MissingInputFileThrows)
        {
            const auto missing = temp_dir_ / "missing.txt";
            EXPECT_THROW((void)Solver{missing}, std::runtime_error);
        }

    }
}