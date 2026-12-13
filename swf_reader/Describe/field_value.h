/**
 * @file    field_value.h
 *
 * Original C# implementation: Copyright (c) 2018 Sergey Savchuk
 * C++ port: Copyright (c) 2025 HYTomZ
 *
 * Licensed under the MIT License.
 */

#pragma once

#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <variant>

#include "primitive_types.h"

namespace swf_reader::describe
{
    struct FlagName
    {
        std::uint64_t mask;
        std::string_view name;
    };

    struct EnumValue
    {
        std::int64_t raw;
        std::string_view name; // empty when the raw value has no known name
    };

    struct FlagsValue
    {
        std::uint64_t raw;
        std::span<const FlagName> flags; // static table, valid for the process lifetime
    };

    // Field is not part of the parsed data because the flag / optional that
    // gates it was not set. Distinct from std::monostate, which means the
    // field is present but its owner (null Box / optional) is empty.
    struct Absent
    {
    };

    // Leaf values only. Nested structs and lists are expressed with
    // IFieldVisitor::begin_struct/begin_list instead of heap-owning variants,
    // so value construction and passing never allocate.
    using FieldValue = std::variant<
        std::monostate, // field is present but empty (null Box / optional)
        Absent,         // field does not exist (gate flag not set)
        bool,
        std::int64_t,
        std::uint64_t,
        double,
        std::string_view,
        std::span<const std::uint8_t>,
        EnumValue,
        FlagsValue>;

    static_assert(std::is_trivially_copyable_v<FieldValue>,
                  "FieldValue must stay trivially copyable (no heap-owning alternatives)");

    class IFieldVisitor
    {
    public:
        virtual ~IFieldVisitor() = default;

        virtual void begin_struct(std::string_view /*name*/, std::string_view /*type*/) {}
        virtual void end_struct() {}
        virtual void begin_list(std::string_view /*name*/, std::string_view /*type*/, usize /*count*/) {}
        virtual void end_list() {}
        virtual void field(std::string_view /*name*/, std::string_view /*type*/, const FieldValue& /*value*/) {}
    };

    inline FieldValue value(const bool v) { return v; }
    inline FieldValue value(const i8 v) { return static_cast<std::int64_t>(v); }
    inline FieldValue value(const i16 v) { return static_cast<std::int64_t>(v); }
    inline FieldValue value(const i32 v) { return static_cast<std::int64_t>(v); }
    inline FieldValue value(const i64 v) { return static_cast<std::int64_t>(v); }
    inline FieldValue value(const u8 v) { return static_cast<std::uint64_t>(v); }
    inline FieldValue value(const u16 v) { return static_cast<std::uint64_t>(v); }
    inline FieldValue value(const u32 v) { return static_cast<std::uint64_t>(v); }
    inline FieldValue value(const u64 v) { return static_cast<std::uint64_t>(v); }
    inline FieldValue value(const f32 v) { return static_cast<double>(v); }
    inline FieldValue value(const f64 v) { return v; }
    inline FieldValue value(const std::string& v) { return std::string_view(v); }
    inline FieldValue value(const std::string_view v) { return v; }
    inline FieldValue value(const std::span<const std::uint8_t> v) { return v; }
    inline FieldValue value(const EnumValue v) { return v; }
    inline FieldValue value(const FlagsValue v) { return v; }

    inline FieldValue null_value() { return std::monostate{}; }
    inline FieldValue absent_value() { return Absent{}; }

    // Emits the field only when its gate is present; otherwise reports it as
    // absent so consumers can tell a default-valued member from missing data.
    // `describe_field` may emit any nested structure, list or leaf.
    template <typename F>
    void field_if(IFieldVisitor& visitor, const bool present,
                  const std::string_view name, const std::string_view type,
                  F&& describe_field)
    {
        if (present)
        {
            describe_field();
        }
        else
        {
            visitor.field(name, type, absent_value());
        }
    }

    constexpr FlagsValue flags_value(const std::uint64_t raw,
                                     const std::span<const FlagName> table) noexcept
    {
        return FlagsValue{ raw, table };
    }

    template <typename E>
    constexpr FlagsValue flags_value(const E raw, const std::span<const FlagName> table) noexcept
    {
        return FlagsValue{ static_cast<std::uint64_t>(raw), table };
    }

    constexpr EnumValue enum_value(const std::int64_t raw, const std::string_view name) noexcept
    {
        return EnumValue{ raw, name };
    }
}
