/**
 * @file    shape_record_reader.cpp
 *
 * Original C# implementation: Copyright (c) 2018 Sergey Savchuk
 * C++ port: Copyright (c) 2025 HYTomZ
 *
 * Licensed under the MIT License.
 */

#include "shape_record_reader.h"

namespace swf_reader::shapes::records
{
    IShapeRecord& ShapeRecordReader::visit(
        EndShapeRecord& record,
        ISwfStreamReader& reader,
        bool allow_big_array,
        u32& fill_bits_count,
        u32& line_bits_count)
    {
        return read_record(record, reader, allow_big_array, fill_bits_count, line_bits_count);
    }

    IShapeRecord& ShapeRecordReader::visit(
        StraightEdgeShapeRecord& record,
        ISwfStreamReader& reader,
        bool allow_big_array,
        u32& fill_bits_count,
        u32& line_bits_count)
    {
        return read_record(record, reader, allow_big_array, fill_bits_count, line_bits_count);
    }

    IShapeRecord& ShapeRecordReader::visit(
        CurvedEdgeShapeRecord& record,
        ISwfStreamReader& reader,
        bool allow_big_array,
        u32& fill_bits_count,
        u32& line_bits_count)
    {
        return read_record(record, reader, allow_big_array, fill_bits_count, line_bits_count);
    }

    IShapeRecord& ShapeRecordReader::visit(
        StyleChangeShapeRecordEx& record,
        ISwfStreamReader& reader,
        bool allow_big_array,
        u32& fill_bits_count,
        u32& line_bits_count)
    {
        return read_record(record, reader, allow_big_array, fill_bits_count, line_bits_count);
    }

    IShapeRecord& ShapeRecordReader::visit(
        StyleChangeShapeRecordRgb& record,
        ISwfStreamReader& reader,
        bool allow_big_array,
        u32& fill_bits_count,
        u32& line_bits_count)
    {
        return read_record(record, reader, allow_big_array, fill_bits_count, line_bits_count);
    }

    IShapeRecord& ShapeRecordReader::visit(
        StyleChangeShapeRecordRgba& record,
        ISwfStreamReader& reader,
        bool allow_big_array,
        u32& fill_bits_count,
        u32& line_bits_count)
    {
        return read_record(record, reader, allow_big_array, fill_bits_count, line_bits_count);
    }
}
