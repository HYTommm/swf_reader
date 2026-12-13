/**
 * @file    shape_record.h
 *
 * Original C# implementation: Copyright (c) 2018 Sergey Savchuk
 * C++ port: Copyright (c) 2025 HYTomZ
 *
 * Licensed under the MIT License.
 */
#pragma once

#include <variant>

#include "curved_edge_shape_record.h"
#include "end_shape_record.h"
#include "straight_edge_shape_record.h"
#include "style_change_shape_record_ex.h"
#include "style_change_shape_record_rgb.h"
#include "style_change_shape_record_rgba.h"

namespace swf_reader::shapes::records
{
    // Concrete records stored inline in the owning vector. This removes one
    // heap allocation per record, which dominates shape-heavy files.
    using ShapeRecord = std::variant<
        EndShapeRecord,
        StraightEdgeShapeRecord,
        CurvedEdgeShapeRecord,
        StyleChangeShapeRecordRgb,
        StyleChangeShapeRecordRgba,
        StyleChangeShapeRecordEx>;

    [[nodiscard]] inline ShapeRecordType get_type(const ShapeRecord& record) noexcept
    {
        return std::visit([](const auto& value) { return value.get_type(); }, record);
    }
}
