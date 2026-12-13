/**
 * @file    describe_filters.cpp
 *
 * Original C# implementation: Copyright (c) 2018 Sergey Savchuk
 * C++ port: Copyright (c) 2025 HYTomZ
 *
 * Licensed under the MIT License.
 */

#include "describe_filters.h"

#include "describe_values.h"

#include "Filters/bevel_filter.h"
#include "Filters/blur_filter.h"
#include "Filters/color_matrix_filter.h"
#include "Filters/convolution_filter.h"
#include "Filters/drop_shadow_filter.h"
#include "Filters/filter_type.h"
#include "Filters/glow_filter.h"
#include "Filters/gradient_bevel_filter.h"
#include "Filters/gradient_glow_filter.h"
#include "Gradients/gradient_record_rgba.h"

namespace swf_reader::describe
{
    namespace
    {
        void describe_gradient_records(const std::string_view name,
                                       const Vec<Box<gradients::GradientRecordRgba>>& records,
                                       IFieldVisitor& v)
        {
            v.begin_list(name, "GradientRecordRgba[]", records.size());
            for (const Box<gradients::GradientRecordRgba>& record : records)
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

        void describe_float_array(const std::string_view name, const f32* data, const usize count, IFieldVisitor& v)
        {
            v.begin_list(name, "f32[]", count);
            for (usize i = 0; i < count; ++i)
            {
                v.field({}, "f32", value(data[i]));
            }
            v.end_list();
        }
    }

    bool describe(const std::string_view name, const filters::BaseFilter& filter, IFieldVisitor& v)
    {
        using filters::FilterType;
        switch (filter.get_type())
        {
            case FilterType::DropShadow:
                describe(name, static_cast<const filters::DropShadowFilter&>(filter), v);
                return true;
            case FilterType::Blur:
                describe(name, static_cast<const filters::BlurFilter&>(filter), v);
                return true;
            case FilterType::Glow:
                describe(name, static_cast<const filters::GlowFilter&>(filter), v);
                return true;
            case FilterType::Bevel:
                describe(name, static_cast<const filters::BevelFilter&>(filter), v);
                return true;
            case FilterType::GradientGlow:
                describe(name, static_cast<const filters::GradientGlowFilter&>(filter), v);
                return true;
            case FilterType::Convolution:
                describe(name, static_cast<const filters::ConvolutionFilter&>(filter), v);
                return true;
            case FilterType::ColorMatrix:
                describe(name, static_cast<const filters::ColorMatrixFilter&>(filter), v);
                return true;
            case FilterType::GradientBevel:
                describe(name, static_cast<const filters::GradientBevelFilter&>(filter), v);
                return true;
        }
        return false;
    }

    void describe(const std::string_view name, const filters::DropShadowFilter& f, IFieldVisitor& v)
    {
        v.begin_struct(name, "DropShadowFilter");
        describe("color", f.color, v);
        v.field("blur_x", "f32", value(f.blur_x));
        v.field("blur_y", "f32", value(f.blur_y));
        v.field("angle", "f32", value(f.angle));
        v.field("distance", "f32", value(f.distance));
        v.field("strength", "f32", value(f.strength));
        v.field("inner_shadow", "bool", value(f.inner_shadow));
        v.field("knockout", "bool", value(f.knockout));
        v.field("composite_source", "bool", value(f.composite_source));
        v.field("passes", "u8", value(f.passes));
        v.end_struct();
    }

    void describe(const std::string_view name, const filters::BlurFilter& f, IFieldVisitor& v)
    {
        v.begin_struct(name, "BlurFilter");
        v.field("blur_x", "f32", value(f.blur_x));
        v.field("blur_y", "f32", value(f.blur_y));
        v.field("passes", "u8", value(f.passes));
        v.field("reserved", "u8", value(f.reserved));
        v.end_struct();
    }

    void describe(const std::string_view name, const filters::GlowFilter& f, IFieldVisitor& v)
    {
        v.begin_struct(name, "GlowFilter");
        describe("color", f.color, v);
        v.field("blur_x", "f64", value(f.blur_x));
        v.field("blur_y", "f64", value(f.blur_y));
        v.field("strength", "f64", value(f.strength));
        v.field("inner_glow", "bool", value(f.inner_glow));
        v.field("knockout", "bool", value(f.knockout));
        v.field("composite_source", "bool", value(f.composite_source));
        v.field("passes", "u32", value(f.passes));
        v.end_struct();
    }

    void describe(const std::string_view name, const filters::BevelFilter& f, IFieldVisitor& v)
    {
        v.begin_struct(name, "BevelFilter");
        describe("shadow_color", f.shadow_color, v);
        describe("highlight_color", f.highlight_color, v);
        v.field("blur_x", "f32", value(f.blur_x));
        v.field("blur_y", "f32", value(f.blur_y));
        v.field("angle", "f32", value(f.angle));
        v.field("distance", "f32", value(f.distance));
        v.field("strength", "f32", value(f.strength));
        v.field("inner_shadow", "bool", value(f.inner_shadow));
        v.field("knockout", "bool", value(f.knockout));
        v.field("composite_source", "bool", value(f.composite_source));
        v.field("on_top", "bool", value(f.on_top));
        v.field("passes", "u8", value(f.passes));
        v.end_struct();
    }

    void describe(const std::string_view name, const filters::GradientGlowFilter& f, IFieldVisitor& v)
    {
        v.begin_struct(name, "GradientGlowFilter");
        describe_gradient_records("gradient_records", f.gradient_records, v);
        v.field("blur_x", "f32", value(f.blur_x));
        v.field("blur_y", "f32", value(f.blur_y));
        v.field("angle", "f32", value(f.angle));
        v.field("distance", "f32", value(f.distance));
        v.field("strength", "f32", value(f.strength));
        v.field("inner_shadow", "bool", value(f.inner_shadow));
        v.field("knockout", "bool", value(f.knockout));
        v.field("composite_source", "bool", value(f.composite_source));
        v.field("on_top", "bool", value(f.on_top));
        v.field("passes", "u8", value(f.passes));
        v.end_struct();
    }

    void describe(const std::string_view name, const filters::GradientBevelFilter& f, IFieldVisitor& v)
    {
        v.begin_struct(name, "GradientBevelFilter");
        describe_gradient_records("gradient_records", f.gradient_records, v);
        v.field("blur_x", "f32", value(f.blur_x));
        v.field("blur_y", "f32", value(f.blur_y));
        v.field("angle", "f32", value(f.angle));
        v.field("distance", "f32", value(f.distance));
        v.field("strength", "f32", value(f.strength));
        v.field("inner_shadow", "bool", value(f.inner_shadow));
        v.field("knockout", "bool", value(f.knockout));
        v.field("composite_source", "bool", value(f.composite_source));
        v.field("on_top", "bool", value(f.on_top));
        v.field("passes", "u8", value(f.passes));
        v.end_struct();
    }

    void describe(const std::string_view name, const filters::ConvolutionFilter& f, IFieldVisitor& v)
    {
        v.begin_struct(name, "ConvolutionFilter");
        v.field("divider", "f32", value(f.divider));
        v.field("bias", "f32", value(f.bias));

        v.begin_struct("matrix", "SwfArray2D<f32>");
        v.field("rows", "u16", value(f.matrix.rows()));
        v.field("cols", "u16", value(f.matrix.cols()));
        v.begin_list("values", "f32[]", f.matrix.size());
        for (u32 i = 0; i < f.matrix.size(); ++i)
        {
            v.field({}, "f32", value(f.matrix[i]));
        }
        v.end_list();
        v.end_struct();

        describe("default_color", f.default_color, v);
        v.field("reserved", "u8", value(f.reserved));
        v.field("clamp", "bool", value(f.clamp));
        v.field("preserve_alpha", "bool", value(f.preserve_alpha));
        v.end_struct();
    }

    void describe(const std::string_view name, const filters::ColorMatrixFilter& f, IFieldVisitor& v)
    {
        v.begin_struct(name, "ColorMatrixFilter");
        describe_float_array("r", f.r, 5, v);
        describe_float_array("g", f.g, 5, v);
        describe_float_array("b", f.b, 5, v);
        describe_float_array("a", f.a, 5, v);
        v.end_struct();
    }

    void describe(const std::string_view name, const gradients::GradientRecordRgba& record, IFieldVisitor& v)
    {
        v.begin_struct(name, "GradientRecordRgba");
        v.field("ratio", "u8", value(record.ratio));
        describe("color", record.color, v);
        v.end_struct();
    }
}
