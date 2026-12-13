/**
 * @file    shape_record_reader.h
 *
 * Original C# implementation: Copyright (c) 2018 Sergey Savchuk
 * C++ port: Copyright (c) 2025 HYTomZ
 *
 * Licensed under the MIT License.
 */
#pragma once

#include "i_shape_record_visitor.h"
#include "Tags/swf_tag_types.h"
#include "i_swf_stream_reader.h"
#include "i_shape_record.h"
#include "shape_record.h"
#include "style_change_shape_record.h"

#include "../fillstyle_stream_ext.h"
#include "../linestyle_stream_ext.h"

namespace swf_reader::shapes::records
{
    class ShapeRecordReader : public IShapeRecordVisitor<ISwfStreamReader, IShapeRecord&>
    {
    public:
        // Reader is a template parameter so the hot path can be instantiated
        // with the concrete SwfStreamReader and its virtual calls disappear.
        template <typename Reader>
        IShapeRecord& read_record(EndShapeRecord& record, Reader&, bool, u32&, u32&)
        {
            return record;
        }

        template <typename Reader>
        IShapeRecord& read_record(StraightEdgeShapeRecord& record, Reader& reader, bool, u32&, u32&)
        {
            u32 num_bits = reader.read_ub(4) + 2;
            bool general_line_flag = reader.read_bit();
            bool vert_line_flag = false;
            if (!general_line_flag)    vert_line_flag = reader.read_bit();
            if (general_line_flag || !vert_line_flag)    record.delta_x = reader.read_sb(num_bits);
            if (general_line_flag || vert_line_flag)    record.delta_y = reader.read_sb(num_bits);
            return record;
        }

        template <typename Reader>
        IShapeRecord& read_record(CurvedEdgeShapeRecord& record, Reader& reader, bool, u32&, u32&)
        {
            u32 num_bits = reader.read_ub(4) + 2;
            record.control_delta_x = reader.read_sb(num_bits);
            record.control_delta_y = reader.read_sb(num_bits);
            record.anchor_delta_x = reader.read_sb(num_bits);
            record.anchor_delta_y = reader.read_sb(num_bits);
            return record;
        }

        template <typename Reader>
        void record_read_helper(
            StyleChangeShapeRecord& record,
            Reader& reader,
            u32& fill_bits_count,
            u32& line_bits_count)
        {
            if (record.flags.get(StyleChangeRecordFlag::StateMoveTo))
            {
                u32 move_bit = reader.read_ub(5);
                record.move_delta_x = reader.read_sb(move_bit);
                record.move_delta_y = reader.read_sb(move_bit);
            }
            if (record.flags.get(StyleChangeRecordFlag::StateFillStyle0))    record.fillstyle0 = reader.read_ub(fill_bits_count);
            if (record.flags.get(StyleChangeRecordFlag::StateFillStyle1))    record.fillstyle1 = reader.read_ub(fill_bits_count);
            if (record.flags.get(StyleChangeRecordFlag::StateLineStyle))     record.linestyle = reader.read_ub(line_bits_count);
        }

        template <typename Reader>
        IShapeRecord& read_record(
            StyleChangeShapeRecordEx& record,
            Reader& reader,
            bool,
            u32& fill_bits_count,
            u32& line_bits_count)
        {
            record_read_helper(record, reader, fill_bits_count, line_bits_count);
            if (record.flags.get(StyleChangeRecordFlag::StateNewStyles))
            {
                FillStyleStreamExt::read_to_fillstyles_rgba(reader, record.fill_styles);
                LineStyleStreamExt::read_to_linestyles_ex(reader, record.line_styles);
                fill_bits_count = reader.read_ub(4);
                line_bits_count = reader.read_ub(4);
            }
            return record;
        }

        template <typename Reader>
        IShapeRecord& read_record(
            StyleChangeShapeRecordRgb& record,
            Reader& reader,
            bool allow_big_array,
            u32& fill_bits_count,
            u32& line_bits_count)
        {
            record_read_helper(record, reader, fill_bits_count, line_bits_count);
            if (record.flags.get(StyleChangeRecordFlag::StateNewStyles))
            {
                FillStyleStreamExt::read_to_fillstyles_rgb(reader, record.fill_styles, allow_big_array);
                LineStyleStreamExt::read_to_linestyles_rgb(reader, record.line_styles, allow_big_array);
                fill_bits_count = reader.read_ub(4);
                line_bits_count = reader.read_ub(4);
            }
            return record;
        }

        template <typename Reader>
        IShapeRecord& read_record(
            StyleChangeShapeRecordRgba& record,
            Reader& reader,
            bool,
            u32& fill_bits_count,
            u32& line_bits_count)
        {
            record_read_helper(record, reader, fill_bits_count, line_bits_count);
            if (record.flags.get(StyleChangeRecordFlag::StateNewStyles))
            {
                FillStyleStreamExt::read_to_fillstyles_rgba(reader, record.fill_styles);
                LineStyleStreamExt::read_to_linestyles_rgba(reader, record.line_styles);
                fill_bits_count = reader.read_ub(4);
                line_bits_count = reader.read_ub(4);
            }
            return record;
        }

        template<std::derived_from<StyleChangeShapeRecord> StyleChangeShapeRecord_T, typename Reader>
        ShapeRecord read(Reader& reader, bool allow_big_array, u32& fill_bits_count, u32& line_bits_count)
        {
            // Value-initialize the records: the parser leaves fields that the
            // flags/short-edge form omit untouched, and they must default to 0
            // like the C# value types (and like the old boxed<T>() path).
            bool is_edge = reader.read_bit();
            if (is_edge)
            {
                bool straight = reader.read_bit();
                if (straight)
                {
                    StraightEdgeShapeRecord straight_edge{};
                    read_record(straight_edge, reader, allow_big_array, fill_bits_count, line_bits_count);
                    return straight_edge;
                }
                else
                {
                    CurvedEdgeShapeRecord curved_edge{};
                    read_record(curved_edge, reader, allow_big_array, fill_bits_count, line_bits_count);
                    return curved_edge;
                }
            }
            else
            {
                StyleChangeRecordFlags flags{};
                flags.set(StyleChangeRecordFlag::StateNewStyles, reader.read_bit());
                flags.set(StyleChangeRecordFlag::StateLineStyle, reader.read_bit());
                flags.set(StyleChangeRecordFlag::StateFillStyle1, reader.read_bit());
                flags.set(StyleChangeRecordFlag::StateFillStyle0, reader.read_bit());
                flags.set(StyleChangeRecordFlag::StateMoveTo, reader.read_bit());

                if (static_cast<u8>(flags.flags))
                {
                    StyleChangeShapeRecord_T style_change{};
                    style_change.flags = flags;
                    read_record(style_change, reader, allow_big_array, fill_bits_count, line_bits_count);
                    return style_change;
                }
                else
                {
                    EndShapeRecord end_shape{};
                    read_record(end_shape, reader, allow_big_array, fill_bits_count, line_bits_count);
                    return end_shape;
                }
            }
        }

        IShapeRecord& visit(
            EndShapeRecord& record,
            ISwfStreamReader& reader,
            bool allow_big_array,
            u32& fill_bits_count,
            u32& line_bits_count) override;

        IShapeRecord& visit(
            StraightEdgeShapeRecord& record,
            ISwfStreamReader& reader,
            bool allow_big_array,
            u32& fill_bits_count,
            u32& line_bits_count) override;

        IShapeRecord& visit(
            CurvedEdgeShapeRecord& record,
            ISwfStreamReader& reader,
            bool allow_big_array,
            u32& fill_bits_count,
            u32& line_bits_count) override;

        IShapeRecord& visit(
            StyleChangeShapeRecordEx& record,
            ISwfStreamReader& reader,
            bool allow_big_array,
            u32& fill_bits_count,
            u32& line_bits_count) override;

        IShapeRecord& visit(
            StyleChangeShapeRecordRgb& record,
            ISwfStreamReader& reader,
            bool allow_big_array,
            u32& fill_bits_count,
            u32& line_bits_count) override;
        IShapeRecord& visit(
            StyleChangeShapeRecordRgba& record,
            ISwfStreamReader& reader,
            bool allow_big_array,
            u32& fill_bits_count,
            u32& line_bits_count) override;

        static inline Box<StyleChangeShapeRecordRgb> create_style_change_record_rgb()
        {
            return boxed<StyleChangeShapeRecordRgb>();
        }
        static inline Box<StyleChangeShapeRecordRgba> create_style_change_record_rgba()
        {
            return boxed<StyleChangeShapeRecordRgba>();
        }
        static inline Box<StyleChangeShapeRecordEx> create_style_change_record_ex()
        {
            return boxed<StyleChangeShapeRecordEx>();
        }
    };
}
