// Тести читання файлу: пробіли, порожні рядки, помилки
#include "puzzle/parser.hpp"

#include <gtest/gtest.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

namespace puzzle
{
    namespace
    {
        class ParserTest : public ::testing::Test
        {
        protected:
            std::filesystem::path temp_dir_;

            void SetUp() override
            {
                const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
                temp_dir_ = std::filesystem::temp_directory_path() /
                            ("numpuzzle_parser_gtest_" + std::to_string(stamp));
                std::filesystem::create_directories(temp_dir_);
            }

            void TearDown() override
            {
                std::error_code ec;
                std::filesystem::remove_all(temp_dir_, ec);
            }

            std::filesystem::path write_file(const std::string &name, const std::string &content)
            {
                const auto path = temp_dir_ / name;
                std::ofstream out(path, std::ios::binary);
                EXPECT_TRUE(out.is_open());
                out.write(content.data(), static_cast<std::streamsize>(content.size()));
                EXPECT_TRUE(out.good());
                return path;
            }
        };

        TEST_F(ParserTest, ValidFragmentsPreserveLeadingZerosAndTrimWhitespace)
        {
            const auto path = write_file("valid.txt", "007148\r\n  021597 \t\n942517\n");
            ParseOptions options{};
            options.overlap_len = 2;
            const auto fragments = parse_fragments_file(path, options);
            ASSERT_EQ(fragments.size(), 3U);
            EXPECT_EQ(fragments[0].id_, 0);
            EXPECT_EQ(fragments[0].raw_, "007148");
            EXPECT_EQ(fragments[1].id_, 1);
            EXPECT_EQ(fragments[1].raw_, "021597");
            EXPECT_EQ(fragments[2].id_, 2);
            EXPECT_EQ(fragments[2].raw_, "942517");
        }

        TEST_F(ParserTest, SkipEmptyTrueIgnoresBlankLines)
        {
            const auto path = write_file("skip_empty.txt", "007148\n\n   \r\n021597\n");
            ParseOptions options{};
            options.skip_empty = true;
            const auto fragments = parse_fragments_file(path, options);
            ASSERT_EQ(fragments.size(), 2U);
            EXPECT_EQ(fragments[0].id_, 0);
            EXPECT_EQ(fragments[0].raw_, "007148");
            EXPECT_EQ(fragments[1].id_, 1);
            EXPECT_EQ(fragments[1].raw_, "021597");
        }

        TEST_F(ParserTest, SkipEmptyFalseThrowsOnBlankLine)
        {
            const auto path = write_file("strict_empty.txt", "007148\n\n021597\n");
            ParseOptions options{};
            options.skip_empty = false;
            EXPECT_THROW((void)parse_fragments_file(path, options), std::runtime_error);
        }

        TEST_F(ParserTest, RejectsNonDigitCharacters)
        {
            const auto path = write_file("non_digit.txt", "007148\n12a456\n");
            EXPECT_THROW((void)parse_fragments_file(path, {}), std::runtime_error);
        }

        TEST_F(ParserTest, RejectsFragmentShorterThanOverlapLen)
        {
            const auto path = write_file("too_short.txt", "7\n");
            ParseOptions options{};
            options.overlap_len = 2;
            EXPECT_THROW((void)parse_fragments_file(path, options), std::runtime_error);
        }

        TEST_F(ParserTest, SkipsUtf8Bom)
        {
            const auto path = write_file("bom.txt", "\xEF\xBB\xBF" "007148\n021597\n");
            const auto fragments = parse_fragments_file(path, {});
            ASSERT_EQ(fragments.size(), 2U);
            EXPECT_EQ(fragments[0].raw_, "007148");
        }

        TEST_F(ParserTest, RejectsMissingFile)
        {
            const auto missing = temp_dir_ / "missing.txt";
            EXPECT_THROW((void)parse_fragments_file(missing, {}), std::runtime_error);
        }
    } // namespace
} // namespace puzzle