/**
 * @file    swf_file.cpp
 *
 * Original C# implementation: Copyright (c) 2018 Sergey Savchuk
 * C++ port: Copyright (c) 2025 HYTomZ
 *
 * Licensed under the MIT License.
 */
#include "swf_file.h"

#include <memory>
#include <stdexcept>

#include "cpp_base_type.h"
#include "swf_stream_reader.h"
#include "swf_stream_reader_ext.h"
#include "swf_zip.h"
#include "Tags/swf_tag_deserializer.h"
#include "Tags/tag_stream_ext.h"

namespace swf_reader
{
    Box<SwfFile> SwfFile::read_from(std::istream& stream)
    {
        Box<SwfFile> file = boxed<SwfFile>();
        SwfStreamReader info_reader(stream);
        file->file_info = SwfStreamReaderExt::read_swf_file_info(info_reader);

        // The header carries the decompressed length; reserve once so the
        // decompression path does not repeatedly grow the buffer.
        constexpr u32 MAX_PREALLOC = 256u * 1024u * 1024u;
        const u32 expected = file->file_info.file_length;
        file->data_.reserve(expected < MAX_PREALLOC ? expected : MAX_PREALLOC);

        switch (file->file_info.format)
        {
            case SwfFormat::FWS:
                // Keep the body in memory so tags parse through the fast path.
                file->data_ = info_reader.read_bytes(info_reader.bytes_left());
                break;
            case SwfFormat::CWS:
            case SwfFormat::ZWS:
                if (!SwfZip::decompress(stream, file->data_, file->file_info.format) || file->data_.empty())
                {
                    std::cerr << "Error reading SWF file: failed to decompress\n";
                    return nullptr;
                }
                break;
            default:
                std::cerr << "Error reading SWF file: Unsupported compression format\n";
                return nullptr;
        }

        SwfStreamReader reader(file->data_.data(), file->data_.size());
        file->header = SwfStreamReaderExt::read_swf_header(reader);
        read_tags(*file, reader);
        return file;
    }

    void SwfFile::read_tags(SwfFile& file, ISwfStreamReader& reader)
    {
        //const Box<tags::SwfTagDeserializer> deserializer = boxed<tags::SwfTagDeserializer>(file);
        tags::SwfTagDeserializer deserializer = tags::SwfTagDeserializer(file);
        file.tags.reserve(file.file_info.file_length / 512);
        while (!reader.is_eof())
        {
            tags::SwfTagData tag_data = tags::TagStreamExt::read_tag_data(reader);

            if (Box<tags::SwfTagBase> tag = deserializer.read_tag(tag_data))
            {
                file.tags.push_back(std::move(tag));
            }
            else
            {
                continue;
            }
        }
    }
}