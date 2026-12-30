#pragma once

#include <string>
#include <charconv>
#include <utility>

namespace puzzle
{
    // Один шматок пазла; prefix_/suffix_ це його перші та останні дві цифри
    struct Fragment
    {
        std::string raw_;
        int id_ = -1;
        int prefix_ = 0;
        int suffix_ = 0;

        Fragment() = default;

        Fragment(int id, std::string raw, std::size_t overlap_len = 2) noexcept : raw_(std::move(raw)), id_(id)
        {
            if (raw_.size() >= overlap_len)
            {
                std::from_chars(raw_.data(), raw_.data() + overlap_len, prefix_);
                std::from_chars(raw_.data() + raw_.size() - overlap_len, raw_.data() + raw_.size(), suffix_);
            }
        }

        [[nodiscard]] constexpr bool can_follow(const Fragment &next) const noexcept
        {
            return this->suffix_ == next.prefix_;
        }
    };
}