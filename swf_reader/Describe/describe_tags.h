/**
 * @file    describe_tags.h
 *
 * Original C# implementation: Copyright (c) 2018 Sergey Savchuk
 * C++ port: Copyright (c) 2025 HYTomZ
 *
 * Licensed under the MIT License.
 */

#pragma once

#include "field_value.h"

namespace swf_reader::tags
{
    class SwfTagBase;

    namespace display_list_tags
    {
        class PlaceObjectTag;
        class PlaceObject2Tag;
        class PlaceObject3Tag;
        class RemoveObjectTag;
        class RemoveObject2Tag;
    }
}

namespace swf_reader::clip_actions
{
    struct ClipEventFlags;
    class ClipActionsList;
    class ClipActionRecord;
}

namespace swf_reader::actions
{
    class ActionBase;
}

namespace swf_reader::describe
{
    // Returns false for tags that do not have a descriptor yet.
    bool describe(std::string_view name, const tags::SwfTagBase& tag, IFieldVisitor& visitor);

    void describe(std::string_view name, const tags::display_list_tags::PlaceObjectTag& tag, IFieldVisitor& visitor);
    void describe(std::string_view name, const tags::display_list_tags::PlaceObject2Tag& tag, IFieldVisitor& visitor);
    void describe(std::string_view name, const tags::display_list_tags::PlaceObject3Tag& tag, IFieldVisitor& visitor);
    void describe(std::string_view name, const tags::display_list_tags::RemoveObjectTag& tag, IFieldVisitor& visitor);
    void describe(std::string_view name, const tags::display_list_tags::RemoveObject2Tag& tag, IFieldVisitor& visitor);

    void describe(std::string_view name, const clip_actions::ClipEventFlags& flags, IFieldVisitor& visitor);
    void describe(std::string_view name, const clip_actions::ClipActionsList& list, IFieldVisitor& visitor);
    void describe(std::string_view name, const clip_actions::ClipActionRecord& record, IFieldVisitor& visitor);
    void describe(std::string_view name, const actions::ActionBase& action, IFieldVisitor& visitor);
}
