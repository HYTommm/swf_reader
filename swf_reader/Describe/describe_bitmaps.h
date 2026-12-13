/**
 * @file    describe_bitmaps.h
 *
 * Original C# implementation: Copyright (c) 2018 Sergey Savchuk
 * C++ port: Copyright (c) 2025 HYTomZ
 *
 * Licensed under the MIT License.
 */

#pragma once

#include "field_value.h"

namespace swf_reader::tags::bitmap_tags
{
    class DefineBitsTag;
    class JpegTablesTag;
    class DefineBitsJpeg2Tag;
    class DefineBitsJpeg3Tag;
    class DefineBitsJpeg4Tag;
    class DefineBitsLosslessTag;
    class DefineBitsLossless2Tag;
}

namespace swf_reader::describe
{
    void describe(std::string_view name, const tags::bitmap_tags::DefineBitsTag& tag, IFieldVisitor& visitor);
    void describe(std::string_view name, const tags::bitmap_tags::JpegTablesTag& tag, IFieldVisitor& visitor);
    void describe(std::string_view name, const tags::bitmap_tags::DefineBitsJpeg2Tag& tag, IFieldVisitor& visitor);
    void describe(std::string_view name, const tags::bitmap_tags::DefineBitsJpeg3Tag& tag, IFieldVisitor& visitor);
    void describe(std::string_view name, const tags::bitmap_tags::DefineBitsJpeg4Tag& tag, IFieldVisitor& visitor);
    void describe(std::string_view name, const tags::bitmap_tags::DefineBitsLosslessTag& tag, IFieldVisitor& visitor);
    void describe(std::string_view name, const tags::bitmap_tags::DefineBitsLossless2Tag& tag, IFieldVisitor& visitor);
}
