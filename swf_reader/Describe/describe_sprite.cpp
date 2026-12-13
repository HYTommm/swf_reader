/**
 * @file    describe_sprite.cpp
 *
 * Original C# implementation: Copyright (c) 2018 Sergey Savchuk
 * C++ port: Copyright (c) 2025 HYTomZ
 *
 * Licensed under the MIT License.
 */

#include "describe_sprite.h"

#include "describe_tags.h"

#include "Tags/define_sprite_tag.h"
#include "Tags/swf_tag_base.h"
#include "Tags/swf_tag_types.h"

namespace swf_reader::describe
{
    void describe(const std::string_view name, const tags::DefineSpriteTag& tag, IFieldVisitor& v)
    {
        v.begin_struct(name, "DefineSpriteTag");
        v.field("sprite_id", "u16", value(tag.sprite_id));
        v.field("frames_count", "u16", value(tag.frames_count));
        v.begin_list("tags", "SwfTagBase[]", tag.tags.size());
        for (const Box<tags::SwfTagBase>& subtag : tag.tags)
        {
            if (!subtag)
            {
                v.field({}, "SwfTagBase", null_value());
                continue;
            }

            if (describe({}, *subtag, v))
            {
                continue;
            }

            // No descriptor is available for this tag yet. Emit a stable
            // placeholder instead of exposing rest_data or raw bytes.
            v.begin_struct({}, "UnsupportedTag");
            v.field("type", "u16", value(static_cast<u16>(subtag->get_type())));
            v.field("tag_length", "usize", value(static_cast<u64>(subtag->tag_length)));
            v.end_struct();
        }
        v.end_list();
        v.end_struct();
    }
}
