/**
 * @file    text_dump.h
 *
 * Original C# implementation: Copyright (c) 2018 Sergey Savchuk
 * C++ port: Copyright (c) 2025 HYTomZ
 *
 * Licensed under the MIT License.
 */

#pragma once

#include <string>
#include <string_view>

#include "field_value.h"

namespace swf_reader::describe
{
    std::string format_value(const FieldValue& value);
    std::string format_flags(const FlagsValue& value);

    // Simple consumer used by debug output and snapshot tests.
    // The produced string references data only through copied text, so it can
    // outlive the parsed SWF.
    class TextDumpVisitor final : public IFieldVisitor
    {
    public:
        explicit TextDumpVisitor(std::string& out) : out_(out) {}

        void begin_struct(std::string_view name, std::string_view type) override;
        void end_struct() override;
        void begin_list(std::string_view name, std::string_view type, usize count) override;
        void end_list() override;
        void field(std::string_view name, std::string_view type, const FieldValue& value) override;

    private:
        void write_line(std::string_view name, std::string_view type, std::string_view value);

        std::string& out_;
        usize depth_ = 0;
    };
}
