/**
 * @file    describe_tags.cpp
 *
 * Original C# implementation: Copyright (c) 2018 Sergey Savchuk
 * C++ port: Copyright (c) 2025 HYTomZ
 *
 * Licensed under the MIT License.
 */

#include "describe_tags.h"

#include "describe_bitmaps.h"
#include "describe_filters.h"
#include "describe_morph_shapes.h"
#include "describe_shapes.h"
#include "describe_sprite.h"
#include "describe_values.h"

#include "Actions/action_base.h"
#include "Actions/action_code.h"
#include "ClipActions/clip_action_record.h"
#include "ClipActions/clip_actions_list.h"
#include "ClipActions/clip_event_flags.h"
#include "Data/blend_mode.h"
#include "Data/swf_rect.h"
#include "Filters/base_filter.h"
#include "Shapes/Records/i_shape_record.h"
#include "Tags/BitmapTags/define_bits_jpeg2_tag.h"
#include "Tags/BitmapTags/define_bits_jpeg3_tag.h"
#include "Tags/BitmapTags/define_bits_jpeg4_tag.h"
#include "Tags/BitmapTags/define_bits_lossless2_tag.h"
#include "Tags/BitmapTags/define_bits_lossless_tag.h"
#include "Tags/BitmapTags/define_bits_tag.h"
#include "Tags/BitmapTags/jpeg_tables_tag.h"
#include "Tags/DisplayListTags/place_object2_tag.h"
#include "Tags/DisplayListTags/place_object3_tag.h"
#include "Tags/DisplayListTags/place_object_tag.h"
#include "Tags/DisplayListTags/remove_object2_tag.h"
#include "Tags/DisplayListTags/remove_object_tag.h"
#include "Tags/ShapeMorphingTags/define_morph_shape2_tag.h"
#include "Tags/ShapeMorphingTags/define_morph_shape_tag.h"
#include "Tags/ShapeTags/define_shape2_tag.h"
#include "Tags/ShapeTags/define_shape3_tag.h"
#include "Tags/ShapeTags/define_shape4_tag.h"
#include "Tags/ShapeTags/define_shape_tag.h"
#include "Tags/define_sprite_tag.h"
#include "Tags/swf_tag_base.h"
#include "Tags/swf_tag_types.h"

namespace swf_reader::describe
{
    namespace
    {
        constexpr FlagName place_object2_flag_names[] = {
            { 1ull << 7, "has_clip_actions" },
            { 1ull << 6, "has_clip_depth" },
            { 1ull << 5, "has_name" },
            { 1ull << 4, "has_ratio" },
            { 1ull << 3, "has_color_transform" },
            { 1ull << 2, "has_matrix" },
            { 1ull << 1, "has_character" },
            { 1ull << 0, "move" },
        };

        constexpr FlagName place_object3_flag_names[] = {
            { 1ull << 15, "has_clip_actions" },
            { 1ull << 14, "has_clip_depth" },
            { 1ull << 13, "has_name" },
            { 1ull << 12, "has_ratio" },
            { 1ull << 11, "has_color_transform" },
            { 1ull << 10, "has_matrix" },
            { 1ull << 9, "has_character" },
            { 1ull << 8, "move" },
            { 1ull << 7, "reserved" },
            { 1ull << 6, "has_opaque_background" },
            { 1ull << 5, "has_visible" },
            { 1ull << 4, "has_image" },
            { 1ull << 3, "has_class_name" },
            { 1ull << 2, "has_cache_as_bitmap" },
            { 1ull << 1, "has_blend_mode" },
            { 1ull << 0, "has_filter_list" },
        };

        constexpr FlagName clip_event_flag_names[] = {
            { 1ull << 0, "key_up" },
            { 1ull << 1, "key_down" },
            { 1ull << 2, "mouse_up" },
            { 1ull << 3, "mouse_down" },
            { 1ull << 4, "mouse_move" },
            { 1ull << 5, "unload" },
            { 1ull << 6, "enter_frame" },
            { 1ull << 7, "load" },
            { 1ull << 8, "drag_over" },
            { 1ull << 9, "roll_out" },
            { 1ull << 10, "roll_over" },
            { 1ull << 11, "release_outside" },
            { 1ull << 12, "release" },
            { 1ull << 13, "press" },
            { 1ull << 14, "initialize" },
            { 1ull << 15, "data" },
            { 1ull << 16, "construct" },
            { 1ull << 17, "key_press" },
            { 1ull << 18, "drag_out" },
        };

        constexpr std::string_view blend_mode_name(const data::BlendMode mode) noexcept
        {
            switch (mode)
            {
                case data::BlendMode::Normal: return "normal";
                case data::BlendMode::Normal1: return "normal1";
                case data::BlendMode::Layer: return "layer";
                case data::BlendMode::Multiply: return "multiply";
                case data::BlendMode::Screen: return "screen";
                case data::BlendMode::Lighten: return "lighten";
                case data::BlendMode::Darken: return "darken";
                case data::BlendMode::Difference: return "difference";
                case data::BlendMode::Add: return "add";
                case data::BlendMode::Subtract: return "subtract";
                case data::BlendMode::Invert: return "invert";
                case data::BlendMode::Alpha: return "alpha";
                case data::BlendMode::Erase: return "erase";
                case data::BlendMode::Overlay: return "overlay";
                case data::BlendMode::Hardlight: return "hardlight";
            }
            return {};
        }

        void describe_filter_list(const std::string_view name,
                                  const Vec<Box<filters::BaseFilter>>& filters,
                                  IFieldVisitor& v)
        {
            v.begin_list(name, "BaseFilter[]", filters.size());
            for (const Box<filters::BaseFilter>& filter : filters)
            {
                if (filter)
                {
                    describe({}, *filter, v);
                }
                else
                {
                    v.field({}, "BaseFilter", null_value());
                }
            }
            v.end_list();
        }
    }

    bool describe(const std::string_view name, const tags::SwfTagBase& tag, IFieldVisitor& v)
    {
        using tags::SwfTagType;
        switch (tag.get_type())
        {
            case SwfTagType::PlaceObject:
                describe(name, static_cast<const tags::display_list_tags::PlaceObjectTag&>(tag), v);
                return true;
            case SwfTagType::PlaceObject2:
                describe(name, static_cast<const tags::display_list_tags::PlaceObject2Tag&>(tag), v);
                return true;
            case SwfTagType::PlaceObject3:
                describe(name, static_cast<const tags::display_list_tags::PlaceObject3Tag&>(tag), v);
                return true;
            case SwfTagType::RemoveObject:
                describe(name, static_cast<const tags::display_list_tags::RemoveObjectTag&>(tag), v);
                return true;
            case SwfTagType::RemoveObject2:
                describe(name, static_cast<const tags::display_list_tags::RemoveObject2Tag&>(tag), v);
                return true;
            case SwfTagType::DefineShape:
                describe(name, static_cast<const tags::shape_tags::DefineShapeTag&>(tag), v);
                return true;
            case SwfTagType::DefineShape2:
                describe(name, static_cast<const tags::shape_tags::DefineShape2Tag&>(tag), v);
                return true;
            case SwfTagType::DefineShape3:
                describe(name, static_cast<const tags::shape_tags::DefineShape3Tag&>(tag), v);
                return true;
            case SwfTagType::DefineShape4:
                describe(name, static_cast<const tags::shape_tags::DefineShape4Tag&>(tag), v);
                return true;
            case SwfTagType::DefineMorphShape:
                describe(name, static_cast<const tags::shape_morphing_tags::DefineMorphShapeTag&>(tag), v);
                return true;
            case SwfTagType::DefineMorphShape2:
                describe(name, static_cast<const tags::shape_morphing_tags::DefineMorphShape2Tag&>(tag), v);
                return true;
            case SwfTagType::DefineSprite:
                describe(name, static_cast<const tags::DefineSpriteTag&>(tag), v);
                return true;
            case SwfTagType::DefineBits:
                describe(name, static_cast<const tags::bitmap_tags::DefineBitsTag&>(tag), v);
                return true;
            case SwfTagType::JPEGTables:
                describe(name, static_cast<const tags::bitmap_tags::JpegTablesTag&>(tag), v);
                return true;
            case SwfTagType::DefineBitsJPEG2:
                describe(name, static_cast<const tags::bitmap_tags::DefineBitsJpeg2Tag&>(tag), v);
                return true;
            case SwfTagType::DefineBitsJPEG3:
                describe(name, static_cast<const tags::bitmap_tags::DefineBitsJpeg3Tag&>(tag), v);
                return true;
            case SwfTagType::DefineBitsJPEG4:
                describe(name, static_cast<const tags::bitmap_tags::DefineBitsJpeg4Tag&>(tag), v);
                return true;
            case SwfTagType::DefineBitsLossless:
                describe(name, static_cast<const tags::bitmap_tags::DefineBitsLosslessTag&>(tag), v);
                return true;
            case SwfTagType::DefineBitsLossless2:
                describe(name, static_cast<const tags::bitmap_tags::DefineBitsLossless2Tag&>(tag), v);
                return true;
            default:
                return false;
        }
    }

    void describe(const std::string_view name, const tags::display_list_tags::PlaceObjectTag& tag, IFieldVisitor& v)
    {
        v.begin_struct(name, "PlaceObjectTag");
        v.field("character_id", "u16", value(tag.character_id));
        v.field("depth", "u16", value(tag.depth));
        describe("matrix", tag.matrix, v);
        if (tag.color_transform)
        {
            describe("color_transform", *tag.color_transform, v);
        }
        else
        {
            v.field("color_transform", "ColorTransformRGB", null_value());
        }
        v.end_struct();
    }

    void describe(const std::string_view name, const tags::display_list_tags::PlaceObject2Tag& tag, IFieldVisitor& v)
    {
        using Flag = tags::display_list_tags::PlaceObject2Flag;
        v.begin_struct(name, "PlaceObject2Tag");
        v.field("flags", "PlaceObject2Flags", flags_value(tag.flags.flags, place_object2_flag_names));
        v.field("depth", "u16", value(tag.depth));
        field_if(v, tag.flags.get(Flag::HasCharacter), "character_id", "u16",
                 [&] { v.field("character_id", "u16", value(tag.character_id)); });
        field_if(v, tag.flags.get(Flag::HasMatrix), "matrix", "SwfMatrix",
                 [&] { describe("matrix", tag.matrix, v); });
        field_if(v, tag.flags.get(Flag::HasColorTransform) && tag.color_transform != nullptr,
                 "color_transform", "ColorTransformRgba",
                 [&] { describe("color_transform", *tag.color_transform, v); });
        field_if(v, tag.flags.get(Flag::HasRatio), "ratio", "u16",
                 [&] { v.field("ratio", "u16", value(tag.ratio)); });
        field_if(v, tag.flags.get(Flag::HasName), "name", "string",
                 [&] { v.field("name", "string", value(tag.name)); });
        field_if(v, tag.flags.get(Flag::HasClipDepth), "clip_depth", "u16",
                 [&] { v.field("clip_depth", "u16", value(tag.clip_depth)); });
        field_if(v, tag.flags.get(Flag::HasClipActions) && tag.clip_actions != nullptr,
                 "clip_actions", "ClipActionsList",
                 [&] { describe("clip_actions", *tag.clip_actions, v); });
        v.end_struct();
    }

    void describe(const std::string_view name, const tags::display_list_tags::PlaceObject3Tag& tag, IFieldVisitor& v)
    {
        using Flag = tags::display_list_tags::PlaceObject3Flag;
        v.begin_struct(name, "PlaceObject3Tag");
        v.field("flags", "PlaceObject3Flags", flags_value(tag.flags.flags, place_object3_flag_names));
        v.field("depth", "u16", value(tag.depth));
        field_if(v, tag.flags.get(Flag::HasClassName), "class_name", "string",
                 [&] { v.field("class_name", "string", value(tag.class_name)); });
        field_if(v, tag.flags.get(Flag::HasCharacter), "character_id", "u16",
                 [&] { v.field("character_id", "u16", value(tag.character_id)); });
        field_if(v, tag.flags.get(Flag::HasMatrix), "matrix", "SwfMatrix",
                 [&] { describe("matrix", tag.matrix, v); });
        field_if(v, tag.flags.get(Flag::HasColorTransform), "color_transform", "ColorTransformRgba",
                 [&] { describe("color_transform", tag.color_tranform, v); });
        field_if(v, tag.flags.get(Flag::HasRatio), "ratio", "u16",
                 [&] { v.field("ratio", "u16", value(tag.ratio)); });
        field_if(v, tag.flags.get(Flag::HasName), "name", "string",
                 [&] { v.field("name", "string", value(tag.name)); });
        field_if(v, tag.flags.get(Flag::HasClipDepth), "clip_depth", "u16",
                 [&] { v.field("clip_depth", "u16", value(tag.clip_depth)); });
        field_if(v, tag.flags.get(Flag::HasFilterList), "filters", "BaseFilter[]",
                 [&] { describe_filter_list("filters", tag.filters, v); });
        field_if(v, tag.flags.get(Flag::HasBlendMode), "blend_mode", "BlendMode",
                 [&]
                 {
                     v.field("blend_mode", "BlendMode",
                             enum_value(static_cast<std::int64_t>(tag.blend_mode), blend_mode_name(tag.blend_mode)));
                 });
        field_if(v, tag.flags.get(Flag::HasCacheAsBitmap), "bitmap_cache", "u8",
                 [&] { v.field("bitmap_cache", "u8", value(tag.bitmap_cache)); });
        field_if(v, tag.flags.get(Flag::HasVisible), "visible", "u8",
                 [&] { v.field("visible", "u8", value(tag.visible)); });
        field_if(v, tag.flags.get(Flag::HasOpaqueBackground), "background_color", "SwfRgba",
                 [&] { describe("background_color", tag.background_color, v); });
        field_if(v, tag.flags.get(Flag::HasClipActions) && tag.clip_actions != nullptr,
                 "clip_actions", "ClipActionsList",
                 [&] { describe("clip_actions", *tag.clip_actions, v); });
        v.end_struct();
    }

    void describe(const std::string_view name, const tags::display_list_tags::RemoveObjectTag& tag, IFieldVisitor& v)
    {
        v.begin_struct(name, "RemoveObjectTag");
        v.field("character_id", "u16", value(tag.character_id));
        v.field("depth", "u16", value(tag.depth));
        v.end_struct();
    }

    void describe(const std::string_view name, const tags::display_list_tags::RemoveObject2Tag& tag, IFieldVisitor& v)
    {
        v.begin_struct(name, "RemoveObject2Tag");
        v.field("depth", "u16", value(tag.depth));
        v.end_struct();
    }

    void describe(const std::string_view name, const clip_actions::ClipEventFlags& flags, IFieldVisitor& v)
    {
        v.begin_struct(name, "ClipEventFlags");
        v.field("flags", "ClipEventFlag", flags_value(flags.flags, clip_event_flag_names));
        v.field("reserved", "u8", value(flags.reserved));
        v.field("reserved2", "u8", value(flags.reserved2));
        v.end_struct();
    }

    void describe(const std::string_view name, const clip_actions::ClipActionsList& list, IFieldVisitor& v)
    {
        v.begin_struct(name, "ClipActionsList");
        v.field("reserved", "u16", value(list.reserved));
        describe("flags", list.flags, v);
        v.begin_list("records", "ClipActionRecord[]", list.records.size());
        for (const Box<clip_actions::ClipActionRecord>& record : list.records)
        {
            if (record)
            {
                describe({}, *record, v);
            }
            else
            {
                v.field({}, "ClipActionRecord", null_value());
            }
        }
        v.end_list();
        v.end_struct();
    }

    void describe(const std::string_view name, const clip_actions::ClipActionRecord& record, IFieldVisitor& v)
    {
        // A record with empty flags is the terminator and carries no body.
        const bool has_body = !record.flags.is_empty();
        v.begin_struct(name, "ClipActionRecord");
        describe("flags", record.flags, v);
        field_if(v, has_body, "offset", "u32",
                 [&] { v.field("offset", "u32", value(record.offset)); });
        field_if(v, record.flags.get(clip_actions::ClipEventFlag::KeyPress), "key_code", "u8",
                 [&] { v.field("key_code", "u8", value(record.key_code)); });
        field_if(v, has_body, "actions", "ActionBase[]",
                 [&]
                 {
                     v.begin_list("actions", "ActionBase[]", record.actions.size());
                     for (const Box<actions::ActionBase>& action : record.actions)
                     {
                         if (action)
                         {
                             describe({}, *action, v);
                         }
                         else
                         {
                             v.field({}, "ActionBase", null_value());
                         }
                     }
                     v.end_list();
                 });
        v.end_struct();
    }

    void describe(const std::string_view name, const actions::ActionBase& action, IFieldVisitor& v)
    {
        v.begin_struct(name, "ActionBase");
        v.field("action_code", "ActionCode", value(static_cast<u8>(action.action_code)));
        v.end_struct();
    }
}
