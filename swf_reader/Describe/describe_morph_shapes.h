/**
 * @file    describe_morph_shapes.h
 *
 * Original C# implementation: Copyright (c) 2018 Sergey Savchuk
 * C++ port: Copyright (c) 2025 HYTomZ
 *
 * Licensed under the MIT License.
 */

#pragma once

#include "field_value.h"

namespace swf_reader::tags::shape_morphing_tags
{
    class ShapeMorphingBaseTag;
    class DefineMorphShapeTag;
    class DefineMorphShape2Tag;
}

namespace swf_reader::shape_morphing::morph_fillstyles
{
    class MorphFillStyle;
    class MorphSolidFillStyle;
    class MorphBitmapFillStyle;
    class MorphLinearGradientFillStyle;
    class MorphRadialGradientFillStyle;
    class MorphFocalGradientFillStyle;
}

namespace swf_reader::shape_morphing::morph_linestyles
{
    struct MorphLineStyle;
    struct MorphLineStyleEx;
}

namespace swf_reader::morph_gradients
{
    class BaseMorphGradient;
    class MorphLinearGradient;
    class MorphFocalGradient;
    class MorphGradientRecord;
}

namespace swf_reader::describe
{
    void describe(std::string_view name,
                  const tags::shape_morphing_tags::ShapeMorphingBaseTag& tag,
                  IFieldVisitor& visitor);
    void describe(std::string_view name,
                  const tags::shape_morphing_tags::DefineMorphShapeTag& tag,
                  IFieldVisitor& visitor);
    void describe(std::string_view name,
                  const tags::shape_morphing_tags::DefineMorphShape2Tag& tag,
                  IFieldVisitor& visitor);

    // Returns false when the concrete fill style type is unknown.
    bool describe(std::string_view name,
                  const shape_morphing::morph_fillstyles::MorphFillStyle& fillstyle,
                  IFieldVisitor& visitor);

    void describe(std::string_view name,
                  const shape_morphing::morph_fillstyles::MorphSolidFillStyle& fillstyle,
                  IFieldVisitor& visitor);
    void describe(std::string_view name,
                  const shape_morphing::morph_fillstyles::MorphBitmapFillStyle& fillstyle,
                  IFieldVisitor& visitor);
    void describe(std::string_view name,
                  const shape_morphing::morph_fillstyles::MorphLinearGradientFillStyle& fillstyle,
                  IFieldVisitor& visitor);
    void describe(std::string_view name,
                  const shape_morphing::morph_fillstyles::MorphRadialGradientFillStyle& fillstyle,
                  IFieldVisitor& visitor);
    void describe(std::string_view name,
                  const shape_morphing::morph_fillstyles::MorphFocalGradientFillStyle& fillstyle,
                  IFieldVisitor& visitor);

    void describe(std::string_view name,
                  const shape_morphing::morph_linestyles::MorphLineStyle& linestyle,
                  IFieldVisitor& visitor);
    void describe(std::string_view name,
                  const shape_morphing::morph_linestyles::MorphLineStyleEx& linestyle,
                  IFieldVisitor& visitor);

    void describe(std::string_view name,
                  const morph_gradients::BaseMorphGradient& gradient,
                  IFieldVisitor& visitor);
    void describe(std::string_view name,
                  const morph_gradients::MorphLinearGradient& gradient,
                  IFieldVisitor& visitor);
    void describe(std::string_view name,
                  const morph_gradients::MorphFocalGradient& gradient,
                  IFieldVisitor& visitor);
    void describe(std::string_view name,
                  const morph_gradients::MorphGradientRecord& record,
                  IFieldVisitor& visitor);
}
