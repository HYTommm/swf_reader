/**
 * @file    describe_filters.h
 *
 * Original C# implementation: Copyright (c) 2018 Sergey Savchuk
 * C++ port: Copyright (c) 2025 HYTomZ
 *
 * Licensed under the MIT License.
 */

#pragma once

#include "field_value.h"

namespace swf_reader::filters
{
    class BaseFilter;
    class DropShadowFilter;
    class BlurFilter;
    class GlowFilter;
    class BevelFilter;
    class GradientGlowFilter;
    class GradientBevelFilter;
    class ConvolutionFilter;
    class ColorMatrixFilter;
}

namespace swf_reader::gradients
{
    class GradientRecordRgba;
}

namespace swf_reader::describe
{
    // Returns false when the concrete filter type is unknown.
    bool describe(std::string_view name, const filters::BaseFilter& filter, IFieldVisitor& visitor);

    void describe(std::string_view name, const filters::DropShadowFilter& filter, IFieldVisitor& visitor);
    void describe(std::string_view name, const filters::BlurFilter& filter, IFieldVisitor& visitor);
    void describe(std::string_view name, const filters::GlowFilter& filter, IFieldVisitor& visitor);
    void describe(std::string_view name, const filters::BevelFilter& filter, IFieldVisitor& visitor);
    void describe(std::string_view name, const filters::GradientGlowFilter& filter, IFieldVisitor& visitor);
    void describe(std::string_view name, const filters::GradientBevelFilter& filter, IFieldVisitor& visitor);
    void describe(std::string_view name, const filters::ConvolutionFilter& filter, IFieldVisitor& visitor);
    void describe(std::string_view name, const filters::ColorMatrixFilter& filter, IFieldVisitor& visitor);

    void describe(std::string_view name, const gradients::GradientRecordRgba& record, IFieldVisitor& visitor);
}
