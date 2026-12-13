/**
 * @file    describe_shapes.cpp
 *
 * Original C# implementation: Copyright (c) 2018 Sergey Savchuk
 * C++ port: Copyright (c) 2025 HYTomZ
 *
 * Licensed under the MIT License.
 */

#include "describe_shapes.h"

#include "describe_filters.h"
#include "describe_values.h"

#include "Gradients/base_gradient_rgb.h"
#include "Gradients/base_gradient_rgba.h"
#include "Gradients/focal_gradient_rgb.h"
#include "Gradients/focal_gradient_rgba.h"
#include "Gradients/gradient_record_rgb.h"
#include "Gradients/gradient_record_rgba.h"
#include "Gradients/interpolation_mode.h"
#include "Gradients/linear_gradient_rgb.h"
#include "Gradients/linear_gradient_rgba.h"
#include "Gradients/spread_mode.h"

#include "Shapes/FillStyles/bitmap_fillstyle_rgb.h"
#include "Shapes/FillStyles/bitmap_fillstyle_rgba.h"
#include "Shapes/FillStyles/fillstyle_rgb.h"
#include "Shapes/FillStyles/fillstyle_rgba.h"
#include "Shapes/FillStyles/fillstyle_type.h"
#include "Shapes/FillStyles/focal_gradient_fillstyle_rgb.h"
#include "Shapes/FillStyles/focal_gradient_fillstyle_rgba.h"
#include "Shapes/FillStyles/linear_gradient_fillstyle_rgb.h"
#include "Shapes/FillStyles/linear_gradient_fillstyle_rgba.h"
#include "Shapes/FillStyles/radial_gradient_fillstyle_rgb.h"
#include "Shapes/FillStyles/radial_gradient_fillstyle_rgba.h"
#include "Shapes/FillStyles/solid_fillstyle_rgb.h"
#include "Shapes/FillStyles/solid_fillstyle_rgba.h"

#include "Shapes/LineStyles/linestyle_ex.h"
#include "Shapes/LineStyles/linestyle_rgb.h"
#include "Shapes/LineStyles/linestyle_rgba.h"

#include "Shapes/Records/curved_edge_shape_record.h"
#include "Shapes/Records/end_shape_record.h"
#include "Shapes/Records/i_shape_record.h"
#include "Shapes/Records/straight_edge_shape_record.h"
#include "Shapes/Records/style_change_shape_record.h"
#include "Shapes/Records/style_change_shape_record_ex.h"
#include "Shapes/Records/style_change_shape_record_rgb.h"
#include "Shapes/Records/style_change_shape_record_rgba.h"

#include "Tags/ShapeTags/define_shape2_tag.h"
#include "Tags/ShapeTags/define_shape3_tag.h"
#include "Tags/ShapeTags/define_shape4_tag.h"
#include "Tags/ShapeTags/define_shape_tag.h"
#include "Tags/ShapeTags/shape_base_tag.h"

namespace swf_reader::describe
{
    namespace
    {
        constexpr FlagName define_shape4_flag_names[] = {
            { 1ull << 0, "uses_scaling_strokes" },
            { 1ull << 1, "uses_non_scaling_strokes" },
            { 1ull << 2, "uses_fill_winding_rule" },
            { 1ull << 3, "reserved3" },
            { 1ull << 4, "reserved4" },
            { 1ull << 5, "reserved5" },
            { 1ull << 6, "reserved6" },
            { 1ull << 7, "reserved7" },
        };

        constexpr FlagName line_style_ex_flag_names[] = {
            { 1ull << 0, "has_fill" },
            { 1ull << 1, "no_h_scale" },
            { 1ull << 2, "no_v_scale" },
            { 1ull << 3, "pixel_hinting" },
            { 1ull << 4, "no_close" },
            { 1ull << 5, "reserved5" },
            { 1ull << 6, "reserved6" },
            { 1ull << 7, "reserved7" },
        };

        constexpr FlagName style_change_record_flag_names[] = {
            { 1ull << 0, "state_move_to" },
            { 1ull << 1, "state_fill_style0" },
            { 1ull << 2, "state_fill_style1" },
            { 1ull << 3, "state_line_style" },
            { 1ull << 4, "state_new_styles" },
            { 1ull << 5, "reserved5" },
            { 1ull << 6, "reserved6" },
            { 1ull << 7, "reserved7" },
        };

        // The fill style type is the dispatcher key, not a stored field, so this
        // helper is kept for callers that want to render it explicitly.
        [[maybe_unused]] constexpr std::string_view fill_style_type_name(
            const shapes::fillstyles::FillStyleType type) noexcept
        {
            switch (type)
            {
                case shapes::fillstyles::FillStyleType::SolidColor: return "solid_color";
                case shapes::fillstyles::FillStyleType::LinearGradient: return "linear_gradient";
                case shapes::fillstyles::FillStyleType::RadialGradient: return "radial_gradient";
                case shapes::fillstyles::FillStyleType::FocalGradient: return "focal_gradient";
                case shapes::fillstyles::FillStyleType::RepeatingBitmap: return "repeating_bitmap";
                case shapes::fillstyles::FillStyleType::ClippedBitmap: return "clipped_bitmap";
                case shapes::fillstyles::FillStyleType::NonSmoothedRepeatingBitmap: return "non_smoothed_repeating_bitmap";
                case shapes::fillstyles::FillStyleType::NonSmoothedClippedBitmap: return "non_smoothed_clipped_bitmap";
            }
            return {};
        }

        constexpr std::string_view bitmap_mode_name(const shapes::fillstyles::BitmapMode mode) noexcept
        {
            switch (mode)
            {
                case shapes::fillstyles::BitmapMode::Repeat: return "repeat";
                case shapes::fillstyles::BitmapMode::Clip: return "clip";
            }
            return {};
        }

        constexpr std::string_view cap_style_name(const shapes::linestyles::CapStyle style) noexcept
        {
            switch (style)
            {
                case shapes::linestyles::CapStyle::Round: return "round";
                case shapes::linestyles::CapStyle::NoCap: return "no_cap";
                case shapes::linestyles::CapStyle::Square: return "square";
            }
            return {};
        }

        constexpr std::string_view join_style_name(const shapes::linestyles::JoinStyle style) noexcept
        {
            switch (style)
            {
                case shapes::linestyles::JoinStyle::Round: return "round";
                case shapes::linestyles::JoinStyle::Bevel: return "bevel";
                case shapes::linestyles::JoinStyle::Miter: return "miter";
            }
            return {};
        }

        constexpr std::string_view spread_mode_name(const gradients::SpreadMode mode) noexcept
        {
            switch (mode)
            {
                case gradients::SpreadMode::Pad: return "pad";
                case gradients::SpreadMode::Reflect: return "reflect";
                case gradients::SpreadMode::Repeat: return "repeat";
                case gradients::SpreadMode::Reserve3: return "reserve3";
            }
            return {};
        }

        constexpr std::string_view interpolation_mode_name(const gradients::InterpolationMode mode) noexcept
        {
            switch (mode)
            {
                case gradients::InterpolationMode::Normal: return "normal";
                case gradients::InterpolationMode::Linear: return "linear";
                case gradients::InterpolationMode::Reserve2: return "reserve2";
                case gradients::InterpolationMode::Reserve3: return "reserve3";
            }
            return {};
        }

        // The shape record type is the dispatcher key, not a stored field, so this
        // helper is kept for callers that want to render it explicitly.
        [[maybe_unused]] constexpr std::string_view shape_record_type_name(
            const shapes::records::ShapeRecordType type) noexcept
        {
            switch (type)
            {
                case shapes::records::ShapeRecordType::EndRecord: return "end_record";
                case shapes::records::ShapeRecordType::StyleChangeRecordRgb: return "style_change_record_rgb";
                case shapes::records::ShapeRecordType::StyleChangeRecordRgba: return "style_change_record_rgba";
                case shapes::records::ShapeRecordType::StyleChangeRecordEx: return "style_change_record_ex";
                case shapes::records::ShapeRecordType::StraightEdge: return "straight_edge";
                case shapes::records::ShapeRecordType::CurvedEdgeRecord: return "curved_edge_record";
            }
            return {};
        }

        void describe_fill_styles_rgb(const std::string_view name,
                                      const Vec<Box<shapes::fillstyles::FillStyleRgb>>& styles,
                                      IFieldVisitor& v)
        {
            v.begin_list(name, "FillStyleRgb[]", styles.size());
            for (const Box<shapes::fillstyles::FillStyleRgb>& style : styles)
            {
                if (style && describe({}, *style, v))
                {
                    continue;
                }
                v.field({}, "FillStyleRgb", null_value());
            }
            v.end_list();
        }

        void describe_fill_styles_rgba(const std::string_view name,
                                       const Vec<Box<shapes::fillstyles::FillStyleRgba>>& styles,
                                       IFieldVisitor& v)
        {
            v.begin_list(name, "FillStyleRgba[]", styles.size());
            for (const Box<shapes::fillstyles::FillStyleRgba>& style : styles)
            {
                if (style && describe({}, *style, v))
                {
                    continue;
                }
                v.field({}, "FillStyleRgba", null_value());
            }
            v.end_list();
        }

        void describe_line_styles_rgb(const std::string_view name,
                                      const Vec<Box<shapes::linestyles::LineStyleRgb>>& styles,
                                      IFieldVisitor& v)
        {
            v.begin_list(name, "LineStyleRgb[]", styles.size());
            for (const Box<shapes::linestyles::LineStyleRgb>& style : styles)
            {
                if (style)
                {
                    describe({}, *style, v);
                }
                else
                {
                    v.field({}, "LineStyleRgb", null_value());
                }
            }
            v.end_list();
        }

        void describe_line_styles_rgba(const std::string_view name,
                                       const Vec<Box<shapes::linestyles::LineStyleRgba>>& styles,
                                       IFieldVisitor& v)
        {
            v.begin_list(name, "LineStyleRgba[]", styles.size());
            for (const Box<shapes::linestyles::LineStyleRgba>& style : styles)
            {
                if (style)
                {
                    describe({}, *style, v);
                }
                else
                {
                    v.field({}, "LineStyleRgba", null_value());
                }
            }
            v.end_list();
        }

        void describe_line_styles_ex(const std::string_view name,
                                     const Vec<Box<shapes::linestyles::LineStyleEx>>& styles,
                                     IFieldVisitor& v)
        {
            v.begin_list(name, "LineStyleEx[]", styles.size());
            for (const Box<shapes::linestyles::LineStyleEx>& style : styles)
            {
                if (style)
                {
                    describe({}, *style, v);
                }
                else
                {
                    v.field({}, "LineStyleEx", null_value());
                }
            }
            v.end_list();
        }

        void describe_shape_records(const std::string_view name,
                                    const Vec<Box<shapes::records::IShapeRecord>>& records,
                                    IFieldVisitor& v)
        {
            v.begin_list(name, "IShapeRecord[]", records.size());
            for (const Box<shapes::records::IShapeRecord>& record : records)
            {
                if (record && describe({}, *record, v))
                {
                    continue;
                }
                v.field({}, "IShapeRecord", null_value());
            }
            v.end_list();
        }

        void describe_shape_base_fields(const tags::shape_tags::ShapeBaseTag& tag, IFieldVisitor& v)
        {
            v.field("shape_id", "u16", value(tag.shape_id));
            describe("shape_bounds", tag.shape_bounds, v);
            describe_shape_records("shape_records", tag.shape_records, v);
        }

        void describe_gradient_rgb_fields(const gradients::BaseGradientRgb& gradient, IFieldVisitor& v)
        {
            v.field("spread_mode", "SpreadMode",
                    enum_value(static_cast<std::int64_t>(gradient.spread_mode), spread_mode_name(gradient.spread_mode)));
            v.field("interpolation_mode", "InterpolationMode",
                    enum_value(static_cast<std::int64_t>(gradient.interpolation_mode),
                               interpolation_mode_name(gradient.interpolation_mode)));
            v.begin_list("gradient_records", "GradientRecordRgb[]", gradient.gradient_records.size());
            for (const Box<gradients::GradientRecordRgb>& record : gradient.gradient_records)
            {
                if (record)
                {
                    describe({}, *record, v);
                }
                else
                {
                    v.field({}, "GradientRecordRgb", null_value());
                }
            }
            v.end_list();
        }

        void describe_gradient_rgba_fields(const gradients::BaseGradientRgba& gradient, IFieldVisitor& v)
        {
            v.field("spread_mode", "SpreadMode",
                    enum_value(static_cast<std::int64_t>(gradient.spread_mode), spread_mode_name(gradient.spread_mode)));
            v.field("interpolation_mode", "InterpolationMode",
                    enum_value(static_cast<std::int64_t>(gradient.interpolation_mode),
                               interpolation_mode_name(gradient.interpolation_mode)));
            v.begin_list("gradient_records", "GradientRecordRgba[]", gradient.gradient_records.size());
            for (const Box<gradients::GradientRecordRgba>& record : gradient.gradient_records)
            {
                if (record)
                {
                    describe({}, *record, v);
                }
                else
                {
                    v.field({}, "GradientRecordRgba", null_value());
                }
            }
            v.end_list();
        }

        void describe_style_change_fields(const shapes::records::StyleChangeShapeRecord& record, IFieldVisitor& v)
        {
            v.field("flags", "StyleChangeRecordFlags",
                    flags_value(record.flags.flags, style_change_record_flag_names));
            v.field("fillstyle0", "u32", value(record.fillstyle0));
            v.field("fillstyle1", "u32", value(record.fillstyle1));
            v.field("linestyle", "u32", value(record.linestyle));
            v.field("move_delta_x", "i32", value(record.move_delta_x));
            v.field("move_delta_y", "i32", value(record.move_delta_y));
        }

        void describe_fill_style_rgba_field(const std::string_view name,
                                            const Box<shapes::fillstyles::FillStyleRgba>& style,
                                            IFieldVisitor& v)
        {
            if (style && describe(name, *style, v))
            {
                return;
            }
            v.field(name, "FillStyleRgba", null_value());
        }
    }

    void describe(const std::string_view name, const tags::shape_tags::DefineShapeTag& tag, IFieldVisitor& v)
    {
        v.begin_struct(name, "DefineShapeTag");
        describe_shape_base_fields(tag, v);
        describe_fill_styles_rgb("fill_styles", tag.fill_styles, v);
        describe_line_styles_rgb("line_styles", tag.line_styles, v);
        v.end_struct();
    }

    void describe(const std::string_view name, const tags::shape_tags::DefineShape2Tag& tag, IFieldVisitor& v)
    {
        v.begin_struct(name, "DefineShape2Tag");
        describe_shape_base_fields(tag, v);
        describe_fill_styles_rgb("fill_styles", tag.fill_styles, v);
        describe_line_styles_rgb("line_styles", tag.line_styles, v);
        v.end_struct();
    }

    void describe(const std::string_view name, const tags::shape_tags::DefineShape3Tag& tag, IFieldVisitor& v)
    {
        v.begin_struct(name, "DefineShape3Tag");
        describe_shape_base_fields(tag, v);
        describe_fill_styles_rgba("fill_styles", tag.fill_styles, v);
        describe_line_styles_rgba("line_styles", tag.line_styles, v);
        v.end_struct();
    }

    void describe(const std::string_view name, const tags::shape_tags::DefineShape4Tag& tag, IFieldVisitor& v)
    {
        v.begin_struct(name, "DefineShape4Tag");
        describe_shape_base_fields(tag, v);
        describe("edge_bounds", tag.edge_bounds, v);
        describe_fill_styles_rgba("fill_styles", tag.fill_styles, v);
        describe_line_styles_ex("line_styles", tag.line_styles, v);
        v.field("flags", "DefineShape4Flags", flags_value(tag.flags.flags, define_shape4_flag_names));
        v.end_struct();
    }

    bool describe(const std::string_view name, const shapes::fillstyles::FillStyleRgb& style, IFieldVisitor& v)
    {
        using shapes::fillstyles::FillStyleType;
        switch (style.get_type())
        {
            case FillStyleType::SolidColor:
                describe(name, static_cast<const shapes::fillstyles::SolidFillStyleRgb&>(style), v);
                return true;
            case FillStyleType::LinearGradient:
                describe(name, static_cast<const shapes::fillstyles::LinearGradientFillStyleRgb&>(style), v);
                return true;
            case FillStyleType::RadialGradient:
                describe(name, static_cast<const shapes::fillstyles::RadialGradientFillStyleRgb&>(style), v);
                return true;
            case FillStyleType::FocalGradient:
                describe(name, static_cast<const shapes::fillstyles::FocalGradientFillStyleRgb&>(style), v);
                return true;
            case FillStyleType::RepeatingBitmap:
            case FillStyleType::ClippedBitmap:
            case FillStyleType::NonSmoothedRepeatingBitmap:
            case FillStyleType::NonSmoothedClippedBitmap:
                describe(name, static_cast<const shapes::fillstyles::BitmapFillStyleRgb&>(style), v);
                return true;
        }
        return false;
    }

    bool describe(const std::string_view name, const shapes::fillstyles::FillStyleRgba& style, IFieldVisitor& v)
    {
        using shapes::fillstyles::FillStyleType;
        switch (style.get_type())
        {
            case FillStyleType::SolidColor:
                describe(name, static_cast<const shapes::fillstyles::SolidFillStyleRgba&>(style), v);
                return true;
            case FillStyleType::LinearGradient:
                describe(name, static_cast<const shapes::fillstyles::LinearGradientFillStyleRgba&>(style), v);
                return true;
            case FillStyleType::RadialGradient:
                describe(name, static_cast<const shapes::fillstyles::RadialGradientFillStyleRgba&>(style), v);
                return true;
            case FillStyleType::FocalGradient:
                describe(name, static_cast<const shapes::fillstyles::FocalGradientFillStyleRgba&>(style), v);
                return true;
            case FillStyleType::RepeatingBitmap:
            case FillStyleType::ClippedBitmap:
            case FillStyleType::NonSmoothedRepeatingBitmap:
            case FillStyleType::NonSmoothedClippedBitmap:
                describe(name, static_cast<const shapes::fillstyles::BitmapFillStyleRgba&>(style), v);
                return true;
        }
        return false;
    }

    void describe(const std::string_view name, const shapes::fillstyles::SolidFillStyleRgb& style, IFieldVisitor& v)
    {
        v.begin_struct(name, "SolidFillStyleRgb");
        describe("color", style.color, v);
        v.end_struct();
    }

    void describe(const std::string_view name, const shapes::fillstyles::SolidFillStyleRgba& style, IFieldVisitor& v)
    {
        v.begin_struct(name, "SolidFillStyleRgba");
        describe("color", style.color, v);
        v.end_struct();
    }

    void describe(const std::string_view name, const shapes::fillstyles::BitmapFillStyleRgb& style, IFieldVisitor& v)
    {
        v.begin_struct(name, "BitmapFillStyleRgb");
        v.field("smoothing", "bool", value(style.smoothing));
        v.field("mode", "BitmapMode", enum_value(static_cast<std::int64_t>(style.mode), bitmap_mode_name(style.mode)));
        v.field("bitmap_id", "u16", value(style.bitmap_id));
        describe("bitmap_matrix", style.bitmap_matrix, v);
        v.end_struct();
    }

    void describe(const std::string_view name, const shapes::fillstyles::BitmapFillStyleRgba& style, IFieldVisitor& v)
    {
        v.begin_struct(name, "BitmapFillStyleRgba");
        v.field("smoothing", "bool", value(style.smoothing));
        v.field("mode", "BitmapMode", enum_value(static_cast<std::int64_t>(style.mode), bitmap_mode_name(style.mode)));
        v.field("bitmap_id", "u16", value(style.bitmap_id));
        describe("bitmap_matrix", style.bitmap_matrix, v);
        v.end_struct();
    }

    void describe(const std::string_view name,
                  const shapes::fillstyles::LinearGradientFillStyleRgb& style,
                  IFieldVisitor& v)
    {
        v.begin_struct(name, "LinearGradientFillStyleRgb");
        describe("gradient_matrix", style.gradient_matrix, v);
        if (style.gradient)
        {
            describe("gradient", *style.gradient, v);
        }
        else
        {
            v.field("gradient", "LinearGradientRgb", null_value());
        }
        v.end_struct();
    }

    void describe(const std::string_view name,
                  const shapes::fillstyles::LinearGradientFillStyleRgba& style,
                  IFieldVisitor& v)
    {
        v.begin_struct(name, "LinearGradientFillStyleRgba");
        describe("gradient_matrix", style.gradient_matrix, v);
        if (style.gradient)
        {
            describe("gradient", *style.gradient, v);
        }
        else
        {
            v.field("gradient", "LinearGradientRgba", null_value());
        }
        v.end_struct();
    }

    void describe(const std::string_view name,
                  const shapes::fillstyles::RadialGradientFillStyleRgb& style,
                  IFieldVisitor& v)
    {
        v.begin_struct(name, "RadialGradientFillStyleRgb");
        describe("gradient_matrix", style.gradient_matrix, v);
        if (style.gradient)
        {
            describe("gradient", *style.gradient, v);
        }
        else
        {
            v.field("gradient", "LinearGradientRgb", null_value());
        }
        v.end_struct();
    }

    void describe(const std::string_view name,
                  const shapes::fillstyles::RadialGradientFillStyleRgba& style,
                  IFieldVisitor& v)
    {
        v.begin_struct(name, "RadialGradientFillStyleRgba");
        describe("gradient_matrix", style.gradient_matrix, v);
        if (style.gradient)
        {
            describe("gradient", *style.gradient, v);
        }
        else
        {
            v.field("gradient", "LinearGradientRgba", null_value());
        }
        v.end_struct();
    }

    void describe(const std::string_view name,
                  const shapes::fillstyles::FocalGradientFillStyleRgb& style,
                  IFieldVisitor& v)
    {
        v.begin_struct(name, "FocalGradientFillStyleRgb");
        describe("gradient_matrix", style.gradient_matrix, v);
        if (style.gradient)
        {
            describe("gradient", *style.gradient, v);
        }
        else
        {
            v.field("gradient", "FocalGradientRgb", null_value());
        }
        v.end_struct();
    }

    void describe(const std::string_view name,
                  const shapes::fillstyles::FocalGradientFillStyleRgba& style,
                  IFieldVisitor& v)
    {
        v.begin_struct(name, "FocalGradientFillStyleRgba");
        describe("gradient_matrix", style.gradient_matrix, v);
        if (style.gradient)
        {
            describe("gradient", *style.gradient, v);
        }
        else
        {
            v.field("gradient", "FocalGradientRgba", null_value());
        }
        v.end_struct();
    }

    void describe(const std::string_view name, const shapes::linestyles::LineStyleRgb& style, IFieldVisitor& v)
    {
        v.begin_struct(name, "LineStyleRgb");
        v.field("width", "u16", value(style.width));
        describe("color", style.color, v);
        v.end_struct();
    }

    void describe(const std::string_view name, const shapes::linestyles::LineStyleRgba& style, IFieldVisitor& v)
    {
        v.begin_struct(name, "LineStyleRgba");
        v.field("width", "u16", value(style.width));
        describe("color", style.color, v);
        v.end_struct();
    }

    void describe(const std::string_view name, const shapes::linestyles::LineStyleEx& style, IFieldVisitor& v)
    {
        v.begin_struct(name, "LineStyleEx");
        v.field("width", "u16", value(style.width));
        v.field("start_cap_style", "CapStyle",
                enum_value(static_cast<std::int64_t>(style.start_cap_style), cap_style_name(style.start_cap_style)));
        v.field("join_style", "JoinStyle",
                enum_value(static_cast<std::int64_t>(style.join_style), join_style_name(style.join_style)));
        v.field("flags", "LineStyleExFlags", flags_value(style.flags.flags, line_style_ex_flag_names));
        v.field("end_cap_style", "CapStyle",
                enum_value(static_cast<std::int64_t>(style.end_cap_style), cap_style_name(style.end_cap_style)));
        v.field("miter_limit_factor", "f64", value(style.miter_limit_factor));
        v.field("reserved", "u8", value(style.reserved));
        describe("color", style.color, v);
        describe_fill_style_rgba_field("fillstyle", style.fillstyle, v);
        v.end_struct();
    }

    bool describe(const std::string_view name, const gradients::BaseGradientRgb& gradient, IFieldVisitor& v)
    {
        if (const auto* focal = dynamic_cast<const gradients::FocalGradientRgb*>(&gradient))
        {
            describe(name, *focal, v);
            return true;
        }
        if (const auto* linear = dynamic_cast<const gradients::LinearGradientRgb*>(&gradient))
        {
            describe(name, *linear, v);
            return true;
        }
        return false;
    }

    bool describe(const std::string_view name, const gradients::BaseGradientRgba& gradient, IFieldVisitor& v)
    {
        if (const auto* focal = dynamic_cast<const gradients::FocalGradientRgba*>(&gradient))
        {
            describe(name, *focal, v);
            return true;
        }
        if (const auto* linear = dynamic_cast<const gradients::LinearGradientRgba*>(&gradient))
        {
            describe(name, *linear, v);
            return true;
        }
        return false;
    }

    void describe(const std::string_view name, const gradients::LinearGradientRgb& gradient, IFieldVisitor& v)
    {
        v.begin_struct(name, "LinearGradientRgb");
        describe_gradient_rgb_fields(gradient, v);
        v.end_struct();
    }

    void describe(const std::string_view name, const gradients::LinearGradientRgba& gradient, IFieldVisitor& v)
    {
        v.begin_struct(name, "LinearGradientRgba");
        describe_gradient_rgba_fields(gradient, v);
        v.end_struct();
    }

    void describe(const std::string_view name, const gradients::FocalGradientRgb& gradient, IFieldVisitor& v)
    {
        v.begin_struct(name, "FocalGradientRgb");
        describe_gradient_rgb_fields(gradient, v);
        v.field("focal_point", "f64", value(gradient.focal_point));
        v.end_struct();
    }

    void describe(const std::string_view name, const gradients::FocalGradientRgba& gradient, IFieldVisitor& v)
    {
        v.begin_struct(name, "FocalGradientRgba");
        describe_gradient_rgba_fields(gradient, v);
        v.field("focal_point", "f64", value(gradient.focal_point));
        v.end_struct();
    }

    void describe(const std::string_view name, const gradients::GradientRecordRgb& record, IFieldVisitor& v)
    {
        v.begin_struct(name, "GradientRecordRgb");
        v.field("ratio", "u8", value(record.ratio));
        describe("color", record.color, v);
        v.end_struct();
    }

    bool describe(const std::string_view name, const shapes::records::IShapeRecord& record, IFieldVisitor& v)
    {
        using shapes::records::ShapeRecordType;
        switch (record.get_type())
        {
            case ShapeRecordType::EndRecord:
                describe(name, static_cast<const shapes::records::EndShapeRecord&>(record), v);
                return true;
            case ShapeRecordType::StraightEdge:
                describe(name, static_cast<const shapes::records::StraightEdgeShapeRecord&>(record), v);
                return true;
            case ShapeRecordType::CurvedEdgeRecord:
                describe(name, static_cast<const shapes::records::CurvedEdgeShapeRecord&>(record), v);
                return true;
            case ShapeRecordType::StyleChangeRecordRgb:
                describe(name, static_cast<const shapes::records::StyleChangeShapeRecordRgb&>(record), v);
                return true;
            case ShapeRecordType::StyleChangeRecordRgba:
                describe(name, static_cast<const shapes::records::StyleChangeShapeRecordRgba&>(record), v);
                return true;
            case ShapeRecordType::StyleChangeRecordEx:
                describe(name, static_cast<const shapes::records::StyleChangeShapeRecordEx&>(record), v);
                return true;
        }
        return false;
    }

    void describe(const std::string_view name, const shapes::records::EndShapeRecord& /*record*/, IFieldVisitor& v)
    {
        v.begin_struct(name, "EndShapeRecord");
        v.end_struct();
    }

    void describe(const std::string_view name, const shapes::records::StraightEdgeShapeRecord& record, IFieldVisitor& v)
    {
        v.begin_struct(name, "StraightEdgeShapeRecord");
        v.field("delta_x", "i32", value(record.delta_x));
        v.field("delta_y", "i32", value(record.delta_y));
        v.end_struct();
    }

    void describe(const std::string_view name, const shapes::records::CurvedEdgeShapeRecord& record, IFieldVisitor& v)
    {
        v.begin_struct(name, "CurvedEdgeShapeRecord");
        v.field("control_delta_x", "i32", value(record.control_delta_x));
        v.field("control_delta_y", "i32", value(record.control_delta_y));
        v.field("anchor_delta_x", "i32", value(record.anchor_delta_x));
        v.field("anchor_delta_y", "i32", value(record.anchor_delta_y));
        v.end_struct();
    }

    void describe(const std::string_view name,
                  const shapes::records::StyleChangeShapeRecordRgb& record,
                  IFieldVisitor& v)
    {
        v.begin_struct(name, "StyleChangeShapeRecordRgb");
        describe_style_change_fields(record, v);
        describe_fill_styles_rgb("fill_styles", record.fill_styles, v);
        describe_line_styles_rgb("line_styles", record.line_styles, v);
        v.end_struct();
    }

    void describe(const std::string_view name,
                  const shapes::records::StyleChangeShapeRecordRgba& record,
                  IFieldVisitor& v)
    {
        v.begin_struct(name, "StyleChangeShapeRecordRgba");
        describe_style_change_fields(record, v);
        describe_fill_styles_rgba("fill_styles", record.fill_styles, v);
        describe_line_styles_rgba("line_styles", record.line_styles, v);
        v.end_struct();
    }

    void describe(const std::string_view name,
                  const shapes::records::StyleChangeShapeRecordEx& record,
                  IFieldVisitor& v)
    {
        v.begin_struct(name, "StyleChangeShapeRecordEx");
        describe_style_change_fields(record, v);
        describe_fill_styles_rgba("fill_styles", record.fill_styles, v);
        describe_line_styles_ex("line_styles", record.line_styles, v);
        v.end_struct();
    }
}
