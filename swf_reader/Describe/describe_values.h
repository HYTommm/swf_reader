/**
 * @file    describe_values.h
 *
 * Original C# implementation: Copyright (c) 2018 Sergey Savchuk
 * C++ port: Copyright (c) 2025 HYTomZ
 *
 * Licensed under the MIT License.
 */

#pragma once

#include "field_value.h"

namespace swf_reader::data
{
    struct SwfMatrix;
    struct SwfRect;
    struct SwfRgb;
    struct SwfRgba;
    class ColorTransformRGB;
    class ColorTransformRgba;
}

namespace swf_reader::describe
{
    void describe(std::string_view name, const data::SwfMatrix& value, IFieldVisitor& visitor);
    void describe(std::string_view name, const data::SwfRect& value, IFieldVisitor& visitor);
    void describe(std::string_view name, const data::SwfRgb& value, IFieldVisitor& visitor);
    void describe(std::string_view name, const data::SwfRgba& value, IFieldVisitor& visitor);
    void describe(std::string_view name, const data::ColorTransformRGB& value, IFieldVisitor& visitor);
    void describe(std::string_view name, const data::ColorTransformRgba& value, IFieldVisitor& visitor);
}
