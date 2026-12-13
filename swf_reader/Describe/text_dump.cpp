/**
 * @file    text_dump.cpp
 *
 * Original C# implementation: Copyright (c) 2018 Sergey Savchuk
 * C++ port: Copyright (c) 2025 HYTomZ
 *
 * Licensed under the MIT License.
 */

#include "text_dump.h"

#include <cstdio>
#include <string>
#include <string_view>
#include <variant>

namespace swf_reader::describe
{
    namespace
    {
        template <typename... Ts>
        struct overloaded : Ts...
        {
            using Ts::operator()...;
        };

        template <typename... Ts>
        overloaded(Ts...) -> overloaded<Ts...>;
    }

    std::string format_flags(const FlagsValue& value)
    {
        std::string out;
        for (const FlagName& flag : value.flags)
        {
            if ((value.raw & flag.mask) == 0)
            {
                continue;
            }
            if (!out.empty())
            {
                out += '|';
            }
            out += flag.name;
        }
        return out.empty() ? std::string("none") : out;
    }

    std::string format_value(const FieldValue& value)
    {
        return std::visit(overloaded{
            [](std::monostate) { return std::string("<null>"); },
            [](Absent) { return std::string("<absent>"); },
            [](bool b) { return std::string(b ? "true" : "false"); },
            [](std::int64_t i) { return std::to_string(i); },
            [](std::uint64_t u) { return std::to_string(u); },
            [](double d)
            {
                char buffer[32];
                std::snprintf(buffer, sizeof(buffer), "%.6g", d);
                return std::string(buffer);
            },
            [](std::string_view s) { return std::string(s); },
            [](std::span<const std::uint8_t> bytes)
            {
                return "<" + std::to_string(bytes.size()) + " bytes>";
            },
            [](const EnumValue& e)
            {
                return e.name.empty() ? std::to_string(e.raw) : std::string(e.name);
            },
            [](const FlagsValue& f) { return format_flags(f); },
        }, value);
    }

    void TextDumpVisitor::write_line(const std::string_view name,
                                     const std::string_view type,
                                     const std::string_view value)
    {
        out_.append(depth_ * 2, ' ');
        if (!name.empty())
        {
            out_ += name;
            out_ += ": ";
        }
        out_ += type;
        if (!value.empty())
        {
            out_ += " = ";
            out_ += value;
        }
        out_ += '\n';
    }

    void TextDumpVisitor::begin_struct(const std::string_view name, const std::string_view type)
    {
        write_line(name, type, {});
        ++depth_;
    }

    void TextDumpVisitor::end_struct()
    {
        if (depth_ > 0)
        {
            --depth_;
        }
    }

    void TextDumpVisitor::begin_list(const std::string_view name,
                                     const std::string_view type,
                                     const usize count)
    {
        const std::string count_text = "[" + std::to_string(count) + "]";
        write_line(name, type, count_text);
        ++depth_;
    }

    void TextDumpVisitor::end_list()
    {
        if (depth_ > 0)
        {
            --depth_;
        }
    }

    void TextDumpVisitor::field(const std::string_view name,
                                const std::string_view type,
                                const FieldValue& value)
    {
        write_line(name, type, format_value(value));
    }
}
