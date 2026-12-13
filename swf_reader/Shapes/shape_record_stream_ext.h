/*
 * @file    shape_record_stream_ext.h
 *
 * Original C# implementation: Copyright (c) 2018 Sergey Savchuk
 * C++ port: Copyright (c) 2025 HYTomZ
 *
 * Licensed under the MIT License.
 */
#pragma once

#include "Records/shape_record.h"
#include "Records/shape_record_reader.h"
#include "Records/style_change_shape_record_ex.h"

namespace swf_reader
{
    class SwfStreamReader;
}

namespace swf_reader::shapes
{
    class ShapeRecordStreamExt
    {
    public:
        static records::ShapeRecordReader _shape_record_reader;
        static void read_to_shape_records_rgb(ISwfStreamReader& reader, Vec<records::ShapeRecord>& shape_records);
        static void read_to_shape_records_rgba(ISwfStreamReader& reader, Vec<records::ShapeRecord>& shape_records);
        static void read_to_shape_records_ex(ISwfStreamReader& reader, Vec<records::ShapeRecord>& shape_records);

        // Concrete-reader overloads: the bit reads become static calls and
        // can be inlined into the record loop.
        static void read_to_shape_records_rgb(SwfStreamReader& reader, Vec<records::ShapeRecord>& shape_records);
        static void read_to_shape_records_rgba(SwfStreamReader& reader, Vec<records::ShapeRecord>& shape_records);
        static void read_to_shape_records_ex(SwfStreamReader& reader, Vec<records::ShapeRecord>& shape_records);
    };
}
