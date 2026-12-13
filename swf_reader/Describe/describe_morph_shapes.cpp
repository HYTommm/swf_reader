/**
 * @file    describe_morph_shapes.cpp
 *
 * Original C# implementation: Copyright (c) 2018 Sergey Savchuk
 * C++ port: Copyright (c) 2025 HYTomZ
 *
 * Licensed under the MIT License.
 */

#include "describe_morph_shapes.h"

#include "describe_shapes.h"
#include "describe_values.h"

// The morph tag headers reference data::SwfRect and IShapeRecord without
// including their definitions themselves, so provide them explicitly.
#include "Data/swf_rect.h"
#include "Shapes/Records/i_shape_record.h"

#include "MorphGradients/base_morph_gradient.h"
#include "MorphGradients/morph_focal_gradient.h"
#include "MorphGradients/morph_gradient_record.h"
#include "MorphGradients/morph_interpolation_mode.h"
#include "MorphGradients/morph_linear_gradient.h"
#include "MorphGradients/morph_spread_mode.h"
#include "ShapeMorphing/MorphFillStyles/morph_bitmap_fillstyle.h"
#include "ShapeMorphing/MorphFillStyles/morph_bitmap_mode.h"
#include "ShapeMorphing/MorphFillStyles/morph_fillstyle.h"
#include "ShapeMorphing/MorphFillStyles/morph_fillstyle_type.h"
#include "ShapeMorphing/MorphFillStyles/morph_focal_gradient_fillstyle.h"
#include "ShapeMorphing/MorphFillStyles/morph_linear_gradient_fillstyle.h"
#include "ShapeMorphing/MorphFillStyles/morph_radial_gradient_fillstyle.h"
#include "ShapeMorphing/MorphFillStyles/morph_solid_fillstyle.h"
#include "ShapeMorphing/MorphLineStyles/morph_cap_style.h"
#include "ShapeMorphing/MorphLineStyles/morph_join_style.h"
#include "ShapeMorphing/MorphLineStyles/morph_linestyle.h"
#include "ShapeMorphing/MorphLineStyles/morph_linestyle_ex.h"
#include "ShapeMorphing/MorphLineStyles/morph_linestyle_ex_flag.h"
#include "Tags/ShapeMorphingTags/define_morph_shape2_tag.h"
#include "Tags/ShapeMorphingTags/define_morph_shape_tag.h"
#include "Tags/ShapeMorphingTags/shape_morphing_base_tag.h"

namespace swf_reader::describe
{
    namespace
    {
        namespace mf = shape_morphing::morph_fillstyles;
        namespace ml = shape_morphing::morph_linestyles;
        namespace mg = morph_gradients;
        namespace smt = tags::shape_morphing_tags;

        constexpr FlagName morph_line_style_ex_flag_names[] = {
            { 1ull << 0, "has_fill" },
            { 1ull << 1, "no_h_scale" },
            { 1ull << 2, "no_v_scale" },
            { 1ull << 3, "pixel_hinting" },
            { 1ull << 4, "no_close" },
            { 1ull << 5, "reserved5" },
            { 1ull << 6, "reserved6" },
            { 1ull << 7, "reserved7" },
        };

        constexpr std::string_view morph_fill_style_type_name(const mf::MorphFillStyleType type) noexcept
        {
            switch (type)
            {
                case mf::MorphFillStyleType::SolidColor: return "solid_color";
                case mf::MorphFillStyleType::LinearGradient: return "linear_gradient";
                case mf::MorphFillStyleType::RadialGradient: return "radial_gradient";
                case mf::MorphFillStyleType::FocalGradient: return "focal_gradient";
                case mf::MorphFillStyleType::RepeatingBitmap: return "repeating_bitmap";
                case mf::MorphFillStyleType::ClippedBitmap: return "clipped_bitmap";
                case mf::MorphFillStyleType::NonSmoothedRepeatingBitmap: return "non_smoothed_repeating_bitmap";
                case mf::MorphFillStyleType::NonSmoothedClippedBitmap: return "non_smoothed_clipped_bitmap";
            }
            return {};
        }

        constexpr std::string_view morph_bitmap_mode_name(const mf::MorphBitmapMode mode) noexcept
        {
            switch (mode)
            {
                case mf::MorphBitmapMode::Repeat: return "repeat";
                case mf::MorphBitmapMode::Clip: return "clip";
            }
            return {};
        }

        constexpr std::string_view morph_spread_mode_name(const mg::MorphSpreadMode mode) noexcept
        {
            switch (mode)
            {
                case mg::MorphSpreadMode::Pad: return "pad";
                case mg::MorphSpreadMode::Reflect: return "reflect";
                case mg::MorphSpreadMode::Repeat: return "repeat";
                case mg::MorphSpreadMode::Reserve3: return "reserve3";
            }
            return {};
        }

        constexpr std::string_view morph_interpolation_mode_name(const mg::MorphInterpolationMode mode) noexcept
        {
            switch (mode)
            {
                case mg::MorphInterpolationMode::Normal: return "normal";
                case mg::MorphInterpolationMode::Linear: return "linear";
                case mg::MorphInterpolationMode::Reserve2: return "reserve2";
                case mg::MorphInterpolationMode::Reserve3: return "reserve3";
            }
            return {};
        }

        constexpr std::string_view morph_cap_style_name(const ml::MorphCapStyle style) noexcept
        {
            switch (style)
            {
                case ml::MorphCapStyle::Round: return "round";
                case ml::MorphCapStyle::NoCap: return "no_cap";
                case ml::MorphCapStyle::Square: return "square";
            }
            return {};
        }

        constexpr std::string_view morph_join_style_name(const ml::MorphJoinStyle style) noexcept
        {
            switch (style)
            {
                case ml::MorphJoinStyle::Round: return "round";
                case ml::MorphJoinStyle::Bevel: return "bevel";
                case ml::MorphJoinStyle::Miter: return "miter";
            }
            return {};
        }

        template <typename T>
        void describe_boxed_list(const std::string_view name,
                                 const Vec<Box<T>>& items,
                                 const std::string_view list_type,
                                 const std::string_view item_type,
                                 IFieldVisitor& v)
        {
            v.begin_list(name, list_type, items.size());
            for (const Box<T>& item : items)
            {
                if (item)
                {
                    describe({}, *item, v);
                }
                else
                {
                    v.field({}, item_type, null_value());
                }
            }
            v.end_list();
        }

        void describe_shape_record_list(const std::string_view name,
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

        void describe_morph_tag_base_fields(const smt::ShapeMorphingBaseTag& tag, IFieldVisitor& v)
        {
            v.field("character_id", "u16", value(tag.character_id));
            describe("start_bounds", tag.start_bounds, v);
            describe("end_bounds", tag.end_bounds, v);
            v.field("offset", "u32", value(tag.offset));
            describe_shape_record_list("start_edge", tag.start_edge, v);
            describe_shape_record_list("end_edge", tag.end_edge, v);
        }

        void describe_morph_gradient_base_fields(const mg::BaseMorphGradient& gradient, IFieldVisitor& v)
        {
            v.field("spread_mode", "MorphSpreadMode",
                    enum_value(static_cast<std::int64_t>(gradient.spread_mode),
                               morph_spread_mode_name(gradient.spread_mode)));
            v.field("interpolation_mode", "MorphInterpolationMode",
                    enum_value(static_cast<std::int64_t>(gradient.interpolation_mode),
                               morph_interpolation_mode_name(gradient.interpolation_mode)));

            v.begin_list("gradient_records", "MorphGradientRecord[]", gradient.gradient_records.size());
            for (const Box<mg::MorphGradientRecord>& record : gradient.gradient_records)
            {
                if (record)
                {
                    describe({}, *record, v);
                }
                else
                {
                    v.field({}, "MorphGradientRecord", null_value());
                }
            }
            v.end_list();
        }
    }

    void describe(const std::string_view name, const smt::ShapeMorphingBaseTag& tag, IFieldVisitor& v)
    {
        v.begin_struct(name, "ShapeMorphingBaseTag");
        describe_morph_tag_base_fields(tag, v);
        v.end_struct();
    }

    void describe(const std::string_view name, const smt::DefineMorphShapeTag& tag, IFieldVisitor& v)
    {
        v.begin_struct(name, "DefineMorphShapeTag");
        describe_morph_tag_base_fields(tag, v);
        describe_boxed_list("fill_styles", tag.fill_styles, "MorphFillStyle[]", "MorphFillStyle", v);
        describe_boxed_list("line_styles", tag.line_styles, "MorphLineStyle[]", "MorphLineStyle", v);
        v.end_struct();
    }

    void describe(const std::string_view name, const smt::DefineMorphShape2Tag& tag, IFieldVisitor& v)
    {
        v.begin_struct(name, "DefineMorphShape2Tag");
        describe_morph_tag_base_fields(tag, v);
        describe("start_edge_bounds", tag.start_edge_bounds, v);
        describe("end_edge_bounds", tag.end_edge_bounds, v);
        v.field("reserved", "u8", value(tag.reserved));
        v.field("uses_non_scaling_strokes", "bool", value(tag.uses_non_scaling_strokes));
        v.field("uses_scaling_strokes", "bool", value(tag.uses_scaling_strokes));
        describe_boxed_list("fill_styles", tag.fill_styles, "MorphFillStyle[]", "MorphFillStyle", v);
        describe_boxed_list("line_styles", tag.line_styles, "MorphLineStyleEx[]", "MorphLineStyleEx", v);
        v.end_struct();
    }

    bool describe(const std::string_view name, const mf::MorphFillStyle& fillstyle, IFieldVisitor& v)
    {
        switch (fillstyle.get_type())
        {
            case mf::MorphFillStyleType::SolidColor:
                describe(name, static_cast<const mf::MorphSolidFillStyle&>(fillstyle), v);
                return true;
            case mf::MorphFillStyleType::LinearGradient:
                describe(name, static_cast<const mf::MorphLinearGradientFillStyle&>(fillstyle), v);
                return true;
            case mf::MorphFillStyleType::RadialGradient:
                describe(name, static_cast<const mf::MorphRadialGradientFillStyle&>(fillstyle), v);
                return true;
            case mf::MorphFillStyleType::FocalGradient:
                describe(name, static_cast<const mf::MorphFocalGradientFillStyle&>(fillstyle), v);
                return true;
            case mf::MorphFillStyleType::RepeatingBitmap:
            case mf::MorphFillStyleType::ClippedBitmap:
            case mf::MorphFillStyleType::NonSmoothedRepeatingBitmap:
            case mf::MorphFillStyleType::NonSmoothedClippedBitmap:
                describe(name, static_cast<const mf::MorphBitmapFillStyle&>(fillstyle), v);
                return true;
        }
        return false;
    }

    void describe(const std::string_view name, const mf::MorphSolidFillStyle& fillstyle, IFieldVisitor& v)
    {
        v.begin_struct(name, "MorphSolidFillStyle");
        v.field("type", "MorphFillStyleType",
                enum_value(static_cast<std::int64_t>(fillstyle.get_type()),
                           morph_fill_style_type_name(fillstyle.get_type())));
        describe("start_color", fillstyle.start_color, v);
        describe("end_color", fillstyle.end_color, v);
        v.end_struct();
    }

    void describe(const std::string_view name, const mf::MorphBitmapFillStyle& fillstyle, IFieldVisitor& v)
    {
        v.begin_struct(name, "MorphBitmapFillStyle");
        v.field("type", "MorphFillStyleType",
                enum_value(static_cast<std::int64_t>(fillstyle.get_type()),
                           morph_fill_style_type_name(fillstyle.get_type())));
        v.field("smoothing", "bool", value(fillstyle.smoothing));
        v.field("mode", "MorphBitmapMode",
                enum_value(static_cast<std::int64_t>(fillstyle.mode),
                           morph_bitmap_mode_name(fillstyle.mode)));
        v.field("bitmap_id", "u16", value(fillstyle.bitmap_id));
        describe("start_bitmap_matrix", fillstyle.start_bitmap_matrix, v);
        describe("end_bitmap_matrix", fillstyle.end_bitmap_matrix, v);
        v.end_struct();
    }

    void describe(const std::string_view name, const mf::MorphLinearGradientFillStyle& fillstyle, IFieldVisitor& v)
    {
        v.begin_struct(name, "MorphLinearGradientFillStyle");
        v.field("type", "MorphFillStyleType",
                enum_value(static_cast<std::int64_t>(fillstyle.get_type()),
                           morph_fill_style_type_name(fillstyle.get_type())));
        describe("start_gradient_matrix", fillstyle.start_gradient_matrix, v);
        describe("end_gradient_matrix", fillstyle.end_gradient_matrix, v);
        if (fillstyle.gradient)
        {
            describe("gradient", *fillstyle.gradient, v);
        }
        else
        {
            v.field("gradient", "MorphLinearGradient", null_value());
        }
        v.end_struct();
    }

    void describe(const std::string_view name, const mf::MorphRadialGradientFillStyle& fillstyle, IFieldVisitor& v)
    {
        v.begin_struct(name, "MorphRadialGradientFillStyle");
        v.field("type", "MorphFillStyleType",
                enum_value(static_cast<std::int64_t>(fillstyle.get_type()),
                           morph_fill_style_type_name(fillstyle.get_type())));
        describe("start_gradient_matrix", fillstyle.start_gradient_matrix, v);
        describe("end_gradient_matrix", fillstyle.end_gradient_matrix, v);
        if (fillstyle.gradient)
        {
            describe("gradient", *fillstyle.gradient, v);
        }
        else
        {
            v.field("gradient", "MorphLinearGradient", null_value());
        }
        v.end_struct();
    }

    void describe(const std::string_view name, const mf::MorphFocalGradientFillStyle& fillstyle, IFieldVisitor& v)
    {
        v.begin_struct(name, "MorphFocalGradientFillStyle");
        v.field("type", "MorphFillStyleType",
                enum_value(static_cast<std::int64_t>(fillstyle.get_type()),
                           morph_fill_style_type_name(fillstyle.get_type())));
        describe("start_gradient_matrix", fillstyle.start_gradient_matrix, v);
        describe("end_gradient_matrix", fillstyle.end_gradient_matrix, v);
        if (fillstyle.gradient)
        {
            describe("gradient", *fillstyle.gradient, v);
        }
        else
        {
            v.field("gradient", "MorphFocalGradient", null_value());
        }
        v.end_struct();
    }

    void describe(const std::string_view name, const ml::MorphLineStyle& linestyle, IFieldVisitor& v)
    {
        v.begin_struct(name, "MorphLineStyle");
        v.field("start_width", "u16", value(linestyle.start_width));
        v.field("end_width", "u16", value(linestyle.end_width));
        describe("start_color", linestyle.start_color, v);
        describe("end_color", linestyle.end_color, v);
        v.end_struct();
    }

    void describe(const std::string_view name, const ml::MorphLineStyleEx& linestyle, IFieldVisitor& v)
    {
        v.begin_struct(name, "MorphLineStyleEx");
        v.field("start_width", "u16", value(linestyle.start_width));
        v.field("end_width", "u16", value(linestyle.end_width));
        v.field("start_cap_style", "MorphCapStyle",
                enum_value(static_cast<std::int64_t>(linestyle.start_cap_style),
                           morph_cap_style_name(linestyle.start_cap_style)));
        v.field("join_style", "MorphJoinStyle",
                enum_value(static_cast<std::int64_t>(linestyle.join_style),
                           morph_join_style_name(linestyle.join_style)));
        v.field("flags", "MorphLineStyleExFlags",
                flags_value(linestyle.flags.flags, morph_line_style_ex_flag_names));
        v.field("end_cap_style", "MorphCapStyle",
                enum_value(static_cast<std::int64_t>(linestyle.end_cap_style),
                           morph_cap_style_name(linestyle.end_cap_style)));
        v.field("miter_limit_factor", "f64", value(linestyle.miter_limit_factor));
        v.field("reserved", "u8", value(linestyle.reserved));
        describe("start_color", linestyle.start_color, v);
        describe("end_color", linestyle.end_color, v);
        if (linestyle.fillstyle)
        {
            describe("fillstyle", *linestyle.fillstyle, v);
        }
        else
        {
            v.field("fillstyle", "MorphFillStyle", null_value());
        }
        v.end_struct();
    }

    void describe(const std::string_view name, const mg::BaseMorphGradient& gradient, IFieldVisitor& v)
    {
        v.begin_struct(name, "BaseMorphGradient");
        describe_morph_gradient_base_fields(gradient, v);
        v.end_struct();
    }

    void describe(const std::string_view name, const mg::MorphLinearGradient& gradient, IFieldVisitor& v)
    {
        v.begin_struct(name, "MorphLinearGradient");
        describe_morph_gradient_base_fields(gradient, v);
        v.end_struct();
    }

    void describe(const std::string_view name, const mg::MorphFocalGradient& gradient, IFieldVisitor& v)
    {
        v.begin_struct(name, "MorphFocalGradient");
        describe_morph_gradient_base_fields(gradient, v);
        v.field("start_focal_point", "f32", value(gradient.start_focal_point));
        v.field("end_focal_point", "f32", value(gradient.end_focal_point));
        v.end_struct();
    }

    void describe(const std::string_view name, const mg::MorphGradientRecord& record, IFieldVisitor& v)
    {
        v.begin_struct(name, "MorphGradientRecord");
        v.field("start_ratio", "u8", value(record.start_ratio));
        describe("start_color", record.start_color, v);
        v.field("end_ratio", "u8", value(record.end_ratio));
        describe("end_color", record.end_color, v);
        v.end_struct();
    }
}
