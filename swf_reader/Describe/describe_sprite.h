/**
 * @file    describe_sprite.h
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
    class DefineSpriteTag;
}

namespace swf_reader::describe
{
    void describe(std::string_view name, const tags::DefineSpriteTag& tag, IFieldVisitor& visitor);
}
