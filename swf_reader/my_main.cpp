// SWF bounds dump tool.
// Usage:
//   swf_reader.exe <swf_file>                -> dump SymbolClass table
//   swf_reader.exe <swf_file> --frame <id>   -> dump frame-0 display list of a sprite
//                                               with instance matrix and computed bounds

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>
#include <cmath>

#include "swf_file.h"
#include "zlib.h"

#include "Tags/define_sprite_tag.h"
#include "Tags/ControlTags/symbol_class_tag.h"
#include "Tags/ShapeTags/define_shape_tag.h"
#include "Tags/ShapeTags/define_shape2_tag.h"
#include "Tags/ShapeTags/define_shape3_tag.h"
#include "Tags/ShapeTags/define_shape4_tag.h"
#include "Tags/ShapeMorphingTags/define_morph_shape_tag.h"
#include "Tags/ShapeMorphingTags/define_morph_shape2_tag.h"
#include "Tags/BitmapTags/define_bits_lossless_tag.h"
#include "Tags/BitmapTags/define_bits_lossless2_tag.h"
#include "Tags/DisplayListTags/place_object_tag.h"
#include "Tags/DisplayListTags/place_object2_tag.h"
#include "Tags/DisplayListTags/place_object3_tag.h"
#include "Tags/DisplayListTags/remove_object_tag.h"
#include "Tags/DisplayListTags/remove_object2_tag.h"
#include "Tags/DisplayListTags/show_frame_tag.h"
#include "Filters/base_filter.h"
#include "Filters/blur_filter.h"
#include "Filters/drop_shadow_filter.h"
#include "Filters/glow_filter.h"
#include "Data/blend_mode.h"

using namespace swf_reader;
using namespace swf_reader::tags;
using namespace swf_reader::tags::display_list_tags;

namespace
{
    struct Rect
    {
        double x0 = 0;
        double y0 = 0;
        double x1 = 0;
        double y1 = 0;
        bool valid = false;

        void add(double x, double y)
        {
            if (!valid)
            {
                x0 = x1 = x;
                y0 = y1 = y;
                valid = true;
                return;
            }
            if (x < x0) x0 = x;
            if (x > x1) x1 = x;
            if (y < y0) y0 = y;
            if (y > y1) y1 = y;
        }

        void merge(const Rect& other)
        {
            if (!other.valid) return;
            add(other.x0, other.y0);
            add(other.x1, other.y1);
        }
    };

    class BoundsTool
    {
        struct DisplayEntry
        {
            u16 char_id = 0;
            data::SwfMatrix matrix = data::SwfMatrix::identity();
            std::string name;
            bool visible = true;
            bool has_ct = false;
            data::ColorTransformRgba ct{};
            bool has_blend = false;
            data::BlendMode blend = data::BlendMode::Normal;
            std::string filters_desc;
        };

        static std::string describe_filters(const std::vector<Box<filters::BaseFilter>>& list)
        {
            std::string out;
            for (const auto& f : list)
            {
                if (!f) continue;
                if (!out.empty()) out += "+";
                char buf[192];
                switch (f->get_type())
                {
                    case filters::FilterType::Glow:
                    {
                        auto* g = static_cast<const filters::GlowFilter*>(f.get());
                        std::snprintf(buf, sizeof buf,
                            "Glow(rgba=%u,%u,%u,%u blur=%.2f,%.2f strength=%.2f inner=%d knockout=%d)",
                            g->color.red, g->color.green, g->color.blue, g->color.alpha,
                            g->blur_x, g->blur_y, g->strength, g->inner_glow ? 1 : 0, g->knockout ? 1 : 0);
                        out += buf;
                        break;
                    }
                    case filters::FilterType::DropShadow:
                    {
                        auto* d = static_cast<const filters::DropShadowFilter*>(f.get());
                        std::snprintf(buf, sizeof buf,
                            "DropShadow(rgba=%u,%u,%u,%u blur=%.2f,%.2f angle=%.1f dist=%.2f strength=%.2f inner=%d)",
                            d->color.red, d->color.green, d->color.blue, d->color.alpha,
                            d->blur_x, d->blur_y, d->angle, d->distance, d->strength, d->inner_shadow ? 1 : 0);
                        out += buf;
                        break;
                    }
                    case filters::FilterType::Blur:
                    {
                        auto* b = static_cast<const filters::BlurFilter*>(f.get());
                        std::snprintf(buf, sizeof buf, "Blur(%.2f,%.2f)", b->blur_x, b->blur_y);
                        out += buf;
                        break;
                    }
                    default:
                        std::snprintf(buf, sizeof buf, "FilterType%d", static_cast<int>(f->get_type()));
                        out += buf;
                        break;
                }
            }
            return out;
        }

        static void print_ct(const data::ColorTransformRgba& ct)
        {
            const double m[4] = {
                ct.has_mult_terms ? ct.red_mult_term / 256.0 : 1.0,
                ct.has_mult_terms ? ct.green_mult_term / 256.0 : 1.0,
                ct.has_mult_terms ? ct.blue_mult_term / 256.0 : 1.0,
                ct.has_mult_terms ? ct.alpha_mult_term / 256.0 : 1.0
            };
            const double a[4] = {
                ct.has_add_terms ? ct.red_add_term / 256.0 : 0.0,
                ct.has_add_terms ? ct.green_add_term / 256.0 : 0.0,
                ct.has_add_terms ? ct.blue_add_term / 256.0 : 0.0,
                ct.has_add_terms ? ct.alpha_add_term / 256.0 : 0.0
            };
            std::printf(" ct=mult(%.3f,%.3f,%.3f,%.3f)add(%.3f,%.3f,%.3f,%.3f)",
                        m[0], m[1], m[2], m[3], a[0], a[1], a[2], a[3]);
        }

    public:
        explicit BoundsTool(const SwfFile& file) : _file(file)
        {
            for (const Box<SwfTagBase>& tag : file.tags)
            {
                register_char(*tag);
            }
        }

        Rect char_bounds(u16 id, int depth = 0)
        {
            if (depth > 32) return {};
            auto it = _chars.find(id);
            if (it == _chars.end()) return {};
            const SwfTagBase* tag = it->second;
            switch (tag->get_type())
            {
                case SwfTagType::DefineShape:
                case SwfTagType::DefineShape2:
                case SwfTagType::DefineShape3:
                case SwfTagType::DefineShape4:
                {
                    auto* shape = static_cast<const shape_tags::ShapeBaseTag*>(tag);
                    return from_swf_rect(shape->shape_bounds);
                }
                case SwfTagType::DefineMorphShape:
                case SwfTagType::DefineMorphShape2:
                {
                    auto* morph = static_cast<const shape_morphing_tags::ShapeMorphingBaseTag*>(tag);
                    return from_swf_rect(morph->start_bounds);
                }
                case SwfTagType::DefineBitsLossless:
                case SwfTagType::DefineBitsLossless2:
                {
                    auto* bmp = static_cast<const bitmap_tags::DefineBitsLosslessTagBase*>(tag);
                    Rect r;
                    r.x0 = 0;
                    r.y0 = 0;
                    r.x1 = static_cast<double>(bmp->bitmap_width) * 20.0;
                    r.y1 = static_cast<double>(bmp->bitmap_height) * 20.0;
                    r.valid = true;
                    return r;
                }
                case SwfTagType::DefineSprite:
                {
                    auto* sprite = static_cast<const DefineSpriteTag*>(tag);
                    return all_frames_bounds(*sprite, depth + 1);
                }
                default:
                    return {};
            }
        }

        // Union of all frames' display-list bounds (matches FFDec sprite PNG cropping).
        Rect all_frames_bounds(const DefineSpriteTag& sprite, int depth = 0)
        {
            auto cached = _sprite_bounds_cache.find(sprite.sprite_id);
            if (cached != _sprite_bounds_cache.end())
            {
                return cached->second;
            }

            std::map<u16, DisplayEntry> display;
            Rect total;
            for (const Box<SwfTagBase>& t : sprite.tags)
            {
                const bool tag_handled = apply_display_tag(*t, display);
                if (tag_handled)
                {
                    continue;
                }
                // ShowFrame: merge the bounds of the current display list.
                Rect frame_bounds;
                for (auto& item : display)
                {
                    Rect local = char_bounds(item.second.char_id, depth);
                    if (!local.valid)
                    {
                        continue;
                    }
                    frame_bounds.merge(transform_rect(local, item.second.matrix));
                }
                total.merge(frame_bounds);
            }
            _sprite_bounds_cache[sprite.sprite_id] = total;
            return total;
        }

        void dump_display(const std::map<u16, DisplayEntry>& display)
        {
            for (auto& item : display)
            {
                const u16 depth = item.first;
                const DisplayEntry& entry = item.second;
                Rect local = char_bounds(entry.char_id);
                Rect world = transform_rect(local, entry.matrix);
                const data::SwfMatrix& m = entry.matrix;
                std::printf(
                    "depth=%-4u name=%-12s char=%-5u vis=%u a=%.6f b=%.6f c=%.6f d=%.6f tx=%.3f ty=%.3f | local_px=(%.2f,%.2f)-(%.2f,%.2f) size=%.2fx%.2f | world_px=(%.2f,%.2f)-(%.2f,%.2f)",
                    depth,
                    entry.name.c_str(),
                    entry.char_id,
                    entry.visible ? 1u : 0u,
                    m.scale_x, m.rotate_skew_0, m.rotate_skew_1, m.scale_y,
                    m.translate_x / 20.0, m.translate_y / 20.0,
                    local.valid ? local.x0 / 20.0 : 0.0, local.valid ? local.y0 / 20.0 : 0.0,
                    local.valid ? local.x1 / 20.0 : 0.0, local.valid ? local.y1 / 20.0 : 0.0,
                    local.valid ? (local.x1 - local.x0) / 20.0 : 0.0,
                    local.valid ? (local.y1 - local.y0) / 20.0 : 0.0,
                    world.valid ? world.x0 / 20.0 : 0.0, world.valid ? world.y0 / 20.0 : 0.0,
                    world.valid ? world.x1 / 20.0 : 0.0, world.valid ? world.y1 / 20.0 : 0.0);
                if (entry.has_ct)
                {
                    print_ct(entry.ct);
                }
                if (entry.has_blend)
                {
                    std::printf(" blend=%u", static_cast<unsigned>(entry.blend));
                }
                if (!entry.filters_desc.empty())
                {
                    std::printf(" filters=[%s]", entry.filters_desc.c_str());
                }
                std::printf("\n");
            }
        }

        void dump_frame(int sprite_id, int at_frame = 0)
        {
            auto it = _chars.find(static_cast<u16>(sprite_id));
            if (it == _chars.end() || it->second->get_type() != SwfTagType::DefineSprite)
            {
                std::cout << "not a sprite: " << sprite_id << "\n";
                return;
            }
            auto* sprite = static_cast<const DefineSpriteTag*>(it->second);

            std::map<u16, DisplayEntry> display;
            int frame = 0;
            for (const Box<SwfTagBase>& t : sprite->tags)
            {
                if (!apply_display_tag(*t, display))
                {
                    if (frame >= at_frame)
                    {
                        break;
                    }
                    frame++;
                }
            }

            std::cout << "=== Sprite " << sprite_id << " frame " << at_frame << " ===\n";
            dump_display(display);
            Rect total = all_frames_bounds(*sprite);
            if (total.valid)
            {
                std::printf("--- all-frames union_px=(%.2f,%.2f)-(%.2f,%.2f) size=%.2fx%.2f\n",
                            total.x0 / 20.0, total.y0 / 20.0, total.x1 / 20.0, total.y1 / 20.0,
                            (total.x1 - total.x0) / 20.0, (total.y1 - total.y0) / 20.0);
            }
        }

        // Dump a frame of the root timeline (ascending depth = paint order, lower first).
        void dump_root(int at_frame = 0)
        {
            std::map<u16, DisplayEntry> display;
            int frame = 0;
            for (const Box<SwfTagBase>& t : _file.tags)
            {
                if (!apply_display_tag(*t, display))
                {
                    if (frame >= at_frame)
                    {
                        break;
                    }
                    frame++;
                }
            }
            std::cout << "=== Root timeline frame " << at_frame << " ===\n";
            dump_display(display);
        }

    private:
        const SwfFile& _file;
        std::unordered_map<u16, const SwfTagBase*> _chars;
        std::unordered_map<u16, Rect> _sprite_bounds_cache;

        void register_char(const SwfTagBase& tag)
        {
            switch (tag.get_type())
            {
                case SwfTagType::DefineShape:
                case SwfTagType::DefineShape2:
                case SwfTagType::DefineShape3:
                case SwfTagType::DefineShape4:
                {
                    auto* shape = static_cast<const shape_tags::ShapeBaseTag*>(&tag);
                    _chars[shape->shape_id] = &tag;
                    break;
                }
                case SwfTagType::DefineMorphShape:
                case SwfTagType::DefineMorphShape2:
                {
                    auto* morph = static_cast<const shape_morphing_tags::ShapeMorphingBaseTag*>(&tag);
                    _chars[morph->character_id] = &tag;
                    break;
                }
                case SwfTagType::DefineBitsLossless:
                case SwfTagType::DefineBitsLossless2:
                {
                    auto* bmp = static_cast<const bitmap_tags::DefineBitsLosslessTagBase*>(&tag);
                    _chars[bmp->character_id] = &tag;
                    break;
                }
                case SwfTagType::DefineSprite:
                {
                    auto* sprite = static_cast<const DefineSpriteTag*>(&tag);
                    _chars[sprite->sprite_id] = &tag;
                    break;
                }
                default:
                    break;
            }
        }

        static Rect from_swf_rect(const data::SwfRect& r)
        {
            Rect out;
            out.x0 = static_cast<double>(r.x_min);
            out.y0 = static_cast<double>(r.y_min);
            out.x1 = static_cast<double>(r.x_max);
            out.y1 = static_cast<double>(r.y_max);
            out.valid = true;
            return out;
        }

        static Rect transform_rect(const Rect& r, const data::SwfMatrix& m)
        {
            Rect out;
            if (!r.valid) return out;
            const double xs[4] = { r.x0, r.x1, r.x0, r.x1 };
            const double ys[4] = { r.y0, r.y0, r.y1, r.y1 };
            for (int i = 0; i < 4; i++)
            {
                const double x = xs[i];
                const double y = ys[i];
                const double tx = x * m.scale_x + y * m.rotate_skew_1 + m.translate_x;
                const double ty = y * m.scale_y + x * m.rotate_skew_0 + m.translate_y;
                out.add(tx, ty);
            }
            return out;
        }

        // Updates the display list; returns false when a ShowFrame ends the current frame.
        static bool apply_display_tag(const SwfTagBase& tag, std::map<u16, DisplayEntry>& display)
        {
            switch (tag.get_type())
            {
                case SwfTagType::PlaceObject:
                {
                    auto* po = static_cast<const PlaceObjectTag*>(&tag);
                    if (po->character_id != 0)
                    {
                        DisplayEntry e;
                        e.char_id = po->character_id;
                        e.matrix = po->matrix;
                        display[po->depth] = e;
                    }
                    else
                    {
                        auto it = display.find(po->depth);
                        if (it != display.end())
                        {
                            it->second.matrix = po->matrix;
                        }
                    }
                    break;
                }
                case SwfTagType::PlaceObject2:
                {
                    auto* po = static_cast<const PlaceObject2Tag*>(&tag);
                    if (po->flags.get(PlaceObject2Flag::HasCharacter))
                    {
                        DisplayEntry e;
                        e.char_id = po->character_id;
                        e.matrix = po->matrix;
                        e.name = po->name;
                        display[po->depth] = e;
                    }
                    else
                    {
                        auto it = display.find(po->depth);
                        if (it != display.end() && po->flags.get(PlaceObject2Flag::HasMatrix))
                        {
                            it->second.matrix = po->matrix;
                        }
                    }
                    if (po->flags.get(PlaceObject2Flag::HasColorTransform) && po->color_transform)
                    {
                        auto it = display.find(po->depth);
                        if (it != display.end())
                        {
                            it->second.has_ct = true;
                            it->second.ct = *po->color_transform;
                        }
                    }
                    break;
                }
                case SwfTagType::PlaceObject3:
                {
                    auto* po = static_cast<const PlaceObject3Tag*>(&tag);
                    if (po->flags.get(PlaceObject3Flag::HasCharacter))
                    {
                        DisplayEntry e;
                        e.char_id = po->character_id;
                        e.matrix = po->matrix;
                        e.name = po->name;
                        if (po->flags.get(PlaceObject3Flag::HasVisible))
                        {
                            e.visible = po->visible != 0;
                        }
                        display[po->depth] = e;
                    }
                    else
                    {
                        auto it = display.find(po->depth);
                        if (it != display.end())
                        {
                            if (po->flags.get(PlaceObject3Flag::HasMatrix))
                            {
                                it->second.matrix = po->matrix;
                            }
                            if (po->flags.get(PlaceObject3Flag::HasVisible))
                            {
                                it->second.visible = po->visible != 0;
                            }
                        }
                    }
                    if (po->flags.get(PlaceObject3Flag::HasColorTransform))
                    {
                        auto it = display.find(po->depth);
                        if (it != display.end())
                        {
                            it->second.has_ct = true;
                            it->second.ct = po->color_tranform;
                        }
                    }
                    if (po->flags.get(PlaceObject3Flag::HasBlendMode))
                    {
                        auto it = display.find(po->depth);
                        if (it != display.end())
                        {
                            it->second.has_blend = true;
                            it->second.blend = po->blend_mode;
                        }
                    }
                    if (po->flags.get(PlaceObject3Flag::HasFilterList))
                    {
                        auto it = display.find(po->depth);
                        if (it != display.end())
                        {
                            it->second.filters_desc = describe_filters(po->filters);
                        }
                    }
                    break;
                }
                case SwfTagType::RemoveObject:
                {
                    auto* ro = static_cast<const RemoveObjectTag*>(&tag);
                    display.erase(ro->depth);
                    break;
                }
                case SwfTagType::RemoveObject2:
                {
                    auto* ro = static_cast<const RemoveObject2Tag*>(&tag);
                    display.erase(ro->depth);
                    break;
                }
                case SwfTagType::ShowFrame:
                    return false;
                default:
                    break;
            }
            return true;
        }
    };
}

int main(int argc, char* argv[])
{
    if (argc < 2)
    {
        std::cout << "Usage: " << argv[0] << " <swf_file> [--frame <sprite_id>]\n";
        return 1;
    }

    bool quiet = false;
    for (int i = 2; i < argc; ++i)
    {
        if (std::string(argv[i]) == "--quiet")
        {
            quiet = true;
        }
    }

    std::ifstream file(argv[1], std::ios::binary);
    constexpr usize buffer_size = static_cast<usize>(16) * 1024;
    char my_buffer[buffer_size];
    file.rdbuf()->pubsetbuf(my_buffer, buffer_size);

    const Box<swf_reader::SwfFile> swf_file = swf_reader::SwfFile::read_from(file);
    if (!swf_file)
    {
        std::cout << "Failed to read SWF file\n";
        return 2;
    }

    if (argc >= 3 && std::string(argv[2]) == "--root")
    {
        int at_frame = 0;
        if (argc >= 5 && std::string(argv[3]) == "--at")
        {
            at_frame = std::atoi(argv[4]);
        }
        BoundsTool tool(*swf_file);
        tool.dump_root(at_frame);
        return 0;
    }

    if (argc >= 4 && std::string(argv[2]) == "--frame")
    {
        int at_frame = 0;
        if (argc >= 6 && std::string(argv[4]) == "--at")
        {
            at_frame = std::atoi(argv[5]);
        }
        BoundsTool tool(*swf_file);
        tool.dump_frame(std::atoi(argv[3]), at_frame);
        return 0;
    }

    if (!quiet)
    {
        for (const Box<swf_reader::tags::SwfTagBase>& tag : swf_file->tags)
        {
            using namespace swf_reader::tags;
            if (tag->get_type() == SwfTagType::SymbolClass)
            {
                auto* sym_tag = static_cast<control_tags::SymbolClassTag*>(tag.get());
                for (const swf_reader::data::SwfSymbolReference& ref : sym_tag->references)
                {
                    printf("Symbol ID: %-4d  Symbol Name: %s\n", ref.symbol_id, ref.symbol_name.c_str());
                }
            }
        }
    }

    return 0;
}
