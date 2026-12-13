/**
 * @file    swf_tag_data.h
 *
 * Original C# implementation: Copyright (c) 2018 Sergey Savchuk
 * C++ port: Copyright (c) 2025 HYTomZ
 *
 * Licensed under the MIT License.
 */

#pragma once
#include <span>

#include "primitive_types.h"
#include "swf_tag_types.h"

namespace swf_reader::tags
{
    // Body view into the file buffer owned by SwfFile. It stays valid for as
    // long as the owning file is alive; parsing happens while the reader is
    // still positioned on the tag, so no copy is needed.
    struct SwfTagData
    {
        SwfTagType type{ SwfTagType::Unknown };
        std::span<const u8> data;
    };
}
