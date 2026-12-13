/**
 * @file    describe_bitmaps.cpp
 *
 * Original C# implementation: Copyright (c) 2018 Sergey Savchuk
 * C++ port: Copyright (c) 2025 HYTomZ
 *
 * Licensed under the MIT License.
 */

#include "describe_bitmaps.h"

#include <span>

#include "Tags/BitmapTags/bitmap_base_tag.h"
#include "Tags/BitmapTags/define_bits_jpeg2_tag.h"
#include "Tags/BitmapTags/define_bits_jpeg3_tag.h"
#include "Tags/BitmapTags/define_bits_jpeg4_tag.h"
#include "Tags/BitmapTags/define_bits_lossless2_tag.h"
#include "Tags/BitmapTags/define_bits_lossless_tag.h"
#include "Tags/BitmapTags/define_bits_lossless_tag_base.h"
#include "Tags/BitmapTags/define_bits_tag.h"
#include "Tags/BitmapTags/jpeg_tables_tag.h"

namespace swf_reader::describe
{
    namespace
    {
        // Binary payloads are exposed as a single opaque byte blob; the raw
        // bytes are never expanded into per-element list nodes.
        void describe_bytes(const std::string_view name, const Vec<u8>& data, IFieldVisitor& v)
        {
            v.field(name, "u8[]", value(std::span<const u8>(data)));
        }

        void describe_bitmap_base(const tags::bitmap_tags::BitmapBaseTag& tag, IFieldVisitor& v)
        {
            v.field("character_id", "u16", value(tag.character_id));
        }

        void describe_jpeg_payload(const tags::bitmap_tags::DefineBitsJpegTagBase& tag, IFieldVisitor& v)
        {
            describe_bitmap_base(tag, v);
            describe_bytes("image_data", tag.image_data, v);
        }

        void describe_jpeg_alpha_payload(const tags::bitmap_tags::DefineBitsJpegAlphaBase& tag, IFieldVisitor& v)
        {
            describe_jpeg_payload(tag, v);
            describe_bytes("alpha_data", tag.alpha_data, v);
        }

        void describe_lossless_base(const tags::bitmap_tags::DefineBitsLosslessTagBase& tag, IFieldVisitor& v)
        {
            describe_bitmap_base(tag, v);
            v.field("bitmap_format", "u8", value(tag.bitmap_format));
            v.field("bitmap_width", "u16", value(tag.bitmap_width));
            v.field("bitmap_height", "u16", value(tag.bitmap_height));
            v.field("bitmap_color_table_size", "u8", value(tag.bitmap_color_table_size));
            describe_bytes("zlib_bitmap_data", tag.zlib_bitmap_data, v);
        }
    }

    void describe(const std::string_view name, const tags::bitmap_tags::DefineBitsTag& tag, IFieldVisitor& v)
    {
        v.begin_struct(name, "DefineBitsTag");
        describe_jpeg_payload(tag, v);
        v.end_struct();
    }

    void describe(const std::string_view name, const tags::bitmap_tags::JpegTablesTag& tag, IFieldVisitor& v)
    {
        v.begin_struct(name, "JpegTablesTag");
        describe_bytes("jpeg_data", tag.jpeg_data, v);
        v.end_struct();
    }

    void describe(const std::string_view name, const tags::bitmap_tags::DefineBitsJpeg2Tag& tag, IFieldVisitor& v)
    {
        v.begin_struct(name, "DefineBitsJpeg2Tag");
        describe_jpeg_payload(tag, v);
        v.end_struct();
    }

    void describe(const std::string_view name, const tags::bitmap_tags::DefineBitsJpeg3Tag& tag, IFieldVisitor& v)
    {
        v.begin_struct(name, "DefineBitsJpeg3Tag");
        describe_jpeg_alpha_payload(tag, v);
        v.end_struct();
    }

    void describe(const std::string_view name, const tags::bitmap_tags::DefineBitsJpeg4Tag& tag, IFieldVisitor& v)
    {
        v.begin_struct(name, "DefineBitsJpeg4Tag");
        v.field("character_id", "u16", value(tag.character_id));
        v.field("deblock_param", "u16", value(tag.deblock_param));
        describe_bytes("image_data", tag.image_data, v);
        describe_bytes("alpha_data", tag.alpha_data, v);
        v.end_struct();
    }

    void describe(const std::string_view name, const tags::bitmap_tags::DefineBitsLosslessTag& tag, IFieldVisitor& v)
    {
        v.begin_struct(name, "DefineBitsLosslessTag");
        describe_lossless_base(tag, v);
        v.end_struct();
    }

    void describe(const std::string_view name, const tags::bitmap_tags::DefineBitsLossless2Tag& tag, IFieldVisitor& v)
    {
        v.begin_struct(name, "DefineBitsLossless2Tag");
        describe_lossless_base(tag, v);
        v.end_struct();
    }
}
