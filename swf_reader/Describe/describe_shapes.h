/**
 * @file    describe_shapes.h
 *
 * Original C# implementation: Copyright (c) 2018 Sergey Savchuk
 * C++ port: Copyright (c) 2025 HYTomZ
 *
 * Licensed under the MIT License.
 */

#pragma once

#include "field_value.h"

namespace swf_reader::tags::shape_tags
{
    class DefineShapeTag;
    class DefineShape2Tag;
    class DefineShape3Tag;
    class DefineShape4Tag;
}

namespace swf_reader::shapes::fillstyles
{
    class FillStyleRgb;
    class FillStyleRgba;
    class SolidFillStyleRgb;
    class SolidFillStyleRgba;
    class BitmapFillStyleRgb;
    class BitmapFillStyleRgba;
    class LinearGradientFillStyleRgb;
    class LinearGradientFillStyleRgba;
    class RadialGradientFillStyleRgb;
    class RadialGradientFillStyleRgba;
    class FocalGradientFillStyleRgb;
    class FocalGradientFillStyleRgba;
}

namespace swf_reader::shapes::linestyles
{
    struct LineStyleRgb;
    struct LineStyleRgba;
    struct LineStyleEx;
}

namespace swf_reader::gradients
{
    class BaseGradientRgb;
    class BaseGradientRgba;
    class LinearGradientRgb;
    class LinearGradientRgba;
    class FocalGradientRgb;
    class FocalGradientRgba;
    class GradientRecordRgb;
}

namespace swf_reader::shapes::records
{
    class IShapeRecord;
    class EndShapeRecord;
    class StraightEdgeShapeRecord;
    class CurvedEdgeShapeRecord;
    class StyleChangeShapeRecordRgb;
    class StyleChangeShapeRecordRgba;
    class StyleChangeShapeRecordEx;
}

namespace swf_reader::describe
{
    // Tags.

    void describe(std::string_view name, const tags::shape_tags::DefineShapeTag& tag, IFieldVisitor& visitor);
    void describe(std::string_view name, const tags::shape_tags::DefineShape2Tag& tag, IFieldVisitor& visitor);
    void describe(std::string_view name, const tags::shape_tags::DefineShape3Tag& tag, IFieldVisitor& visitor);
    void describe(std::string_view name, const tags::shape_tags::DefineShape4Tag& tag, IFieldVisitor& visitor);

    // Fill styles. The base overloads return false for an unknown get_type().

    bool describe(std::string_view name, const shapes::fillstyles::FillStyleRgb& style, IFieldVisitor& visitor);
    bool describe(std::string_view name, const shapes::fillstyles::FillStyleRgba& style, IFieldVisitor& visitor);

    void describe(std::string_view name, const shapes::fillstyles::SolidFillStyleRgb& style, IFieldVisitor& visitor);
    void describe(std::string_view name, const shapes::fillstyles::SolidFillStyleRgba& style, IFieldVisitor& visitor);
    void describe(std::string_view name, const shapes::fillstyles::BitmapFillStyleRgb& style, IFieldVisitor& visitor);
    void describe(std::string_view name, const shapes::fillstyles::BitmapFillStyleRgba& style, IFieldVisitor& visitor);
    void describe(std::string_view name, const shapes::fillstyles::LinearGradientFillStyleRgb& style, IFieldVisitor& visitor);
    void describe(std::string_view name, const shapes::fillstyles::LinearGradientFillStyleRgba& style, IFieldVisitor& visitor);
    void describe(std::string_view name, const shapes::fillstyles::RadialGradientFillStyleRgb& style, IFieldVisitor& visitor);
    void describe(std::string_view name, const shapes::fillstyles::RadialGradientFillStyleRgba& style, IFieldVisitor& visitor);
    void describe(std::string_view name, const shapes::fillstyles::FocalGradientFillStyleRgb& style, IFieldVisitor& visitor);
    void describe(std::string_view name, const shapes::fillstyles::FocalGradientFillStyleRgba& style, IFieldVisitor& visitor);

    // Line styles.

    void describe(std::string_view name, const shapes::linestyles::LineStyleRgb& style, IFieldVisitor& visitor);
    void describe(std::string_view name, const shapes::linestyles::LineStyleRgba& style, IFieldVisitor& visitor);
    void describe(std::string_view name, const shapes::linestyles::LineStyleEx& style, IFieldVisitor& visitor);

    // Gradients. The base classes carry no type discriminator, so these
    // overloads dispatch with dynamic_cast and return false for unknown types.

    bool describe(std::string_view name, const gradients::BaseGradientRgb& gradient, IFieldVisitor& visitor);
    bool describe(std::string_view name, const gradients::BaseGradientRgba& gradient, IFieldVisitor& visitor);
    void describe(std::string_view name, const gradients::LinearGradientRgb& gradient, IFieldVisitor& visitor);
    void describe(std::string_view name, const gradients::LinearGradientRgba& gradient, IFieldVisitor& visitor);
    void describe(std::string_view name, const gradients::FocalGradientRgb& gradient, IFieldVisitor& visitor);
    void describe(std::string_view name, const gradients::FocalGradientRgba& gradient, IFieldVisitor& visitor);
    void describe(std::string_view name, const gradients::GradientRecordRgb& record, IFieldVisitor& visitor);
    // gradients::GradientRecordRgba is declared in describe_filters.h.

    // Shape records. The base overload returns false for an unknown get_type().

    bool describe(std::string_view name, const shapes::records::IShapeRecord& record, IFieldVisitor& visitor);

    void describe(std::string_view name, const shapes::records::EndShapeRecord& record, IFieldVisitor& visitor);
    void describe(std::string_view name, const shapes::records::StraightEdgeShapeRecord& record, IFieldVisitor& visitor);
    void describe(std::string_view name, const shapes::records::CurvedEdgeShapeRecord& record, IFieldVisitor& visitor);
    void describe(std::string_view name, const shapes::records::StyleChangeShapeRecordRgb& record, IFieldVisitor& visitor);
    void describe(std::string_view name, const shapes::records::StyleChangeShapeRecordRgba& record, IFieldVisitor& visitor);
    void describe(std::string_view name, const shapes::records::StyleChangeShapeRecordEx& record, IFieldVisitor& visitor);
}
