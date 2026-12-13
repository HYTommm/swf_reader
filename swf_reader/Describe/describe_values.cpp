/**
 * @file    describe_values.cpp
 *
 * Original C# implementation: Copyright (c) 2018 Sergey Savchuk
 * C++ port: Copyright (c) 2025 HYTomZ
 *
 * Licensed under the MIT License.
 */

#include "describe_values.h"

#include "Data/color_transform_rgb.h"
#include "Data/color_transform_rgba.h"
#include "Data/swf_matrix.h"
#include "Data/swf_rect.h"
#include "Data/swf_rgb.h"
#include "Data/swf_rgba.h"

namespace swf_reader::describe
{
    void describe(const std::string_view name, const data::SwfMatrix& m, IFieldVisitor& v)
    {
        v.begin_struct(name, "SwfMatrix");
        v.field("scale_x", "f64", value(m.scale_x));
        v.field("scale_y", "f64", value(m.scale_y));
        v.field("rotate_skew_0", "f64", value(m.rotate_skew_0));
        v.field("rotate_skew_1", "f64", value(m.rotate_skew_1));
        v.field("translate_x", "i32", value(m.translate_x));
        v.field("translate_y", "i32", value(m.translate_y));
        v.end_struct();
    }

    void describe(const std::string_view name, const data::SwfRect& r, IFieldVisitor& v)
    {
        v.begin_struct(name, "SwfRect");
        v.field("x_min", "i32", value(r.x_min));
        v.field("y_min", "i32", value(r.y_min));
        v.field("x_max", "i32", value(r.x_max));
        v.field("y_max", "i32", value(r.y_max));
        v.end_struct();
    }

    void describe(const std::string_view name, const data::SwfRgb& c, IFieldVisitor& v)
    {
        v.begin_struct(name, "SwfRgb");
        v.field("red", "u8", value(c.red));
        v.field("green", "u8", value(c.green));
        v.field("blue", "u8", value(c.blue));
        v.end_struct();
    }

    void describe(const std::string_view name, const data::SwfRgba& c, IFieldVisitor& v)
    {
        v.begin_struct(name, "SwfRgba");
        v.field("red", "u8", value(c.red));
        v.field("green", "u8", value(c.green));
        v.field("blue", "u8", value(c.blue));
        v.field("alpha", "u8", value(c.alpha));
        v.end_struct();
    }

    void describe(const std::string_view name, const data::ColorTransformRGB& t, IFieldVisitor& v)
    {
        v.begin_struct(name, "ColorTransformRGB");
        v.field("red_mult_term", "i16", value(t.red_mult_term));
        v.field("green_mult_term", "i16", value(t.green_mult_term));
        v.field("blue_mult_term", "i16", value(t.blue_mult_term));
        v.field("red_add_term", "i16", value(t.red_add_term));
        v.field("green_add_term", "i16", value(t.green_add_term));
        v.field("blue_add_term", "i16", value(t.blue_add_term));
        v.field("has_add_terms", "bool", value(t.has_add_terms));
        v.field("has_mult_terms", "bool", value(t.has_mult_terms));
        v.end_struct();
    }

    void describe(const std::string_view name, const data::ColorTransformRgba& t, IFieldVisitor& v)
    {
        v.begin_struct(name, "ColorTransformRgba");
        v.field("red_mult_term", "i16", value(t.red_mult_term));
        v.field("green_mult_term", "i16", value(t.green_mult_term));
        v.field("blue_mult_term", "i16", value(t.blue_mult_term));
        v.field("alpha_mult_term", "i16", value(t.alpha_mult_term));
        v.field("red_add_term", "i16", value(t.red_add_term));
        v.field("green_add_term", "i16", value(t.green_add_term));
        v.field("blue_add_term", "i16", value(t.blue_add_term));
        v.field("alpha_add_term", "i16", value(t.alpha_add_term));
        v.field("has_add_terms", "bool", value(t.has_add_terms));
        v.field("has_mult_terms", "bool", value(t.has_mult_terms));
        v.end_struct();
    }
}
