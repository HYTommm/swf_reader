/**
 * @file    swf_stream_reader.cpp
 *
 * Original C# implementation: Copyright (c) 2018 Sergey Savchuk
 * C++ port: Copyright (c) 2025 HYTomZ
 *
 * Licensed under the MIT License.
 */
#include "swf_stream_reader.h"

#include <cstring>
#include <stdexcept>
#include <vector>
#include <limits>

#include "Tags/tag_stream_ext.h"

namespace swf_reader
{
    SwfStreamReader::SwfStreamReader(std::istream& stream)
        :stream_(&stream)
    {
        if (!stream_ || !*stream_)
        {
            std::cerr << "Invalid stream provided to SwfStreamReader\n";
            return;
        }

        const std::streampos current_pos = stream_->tellg();

        stream_->seekg(0, std::ios::end);
        end_pos = stream_->tellg();
        stream_->seekg(current_pos, std::ios::beg);
    }

    SwfStreamReader::SwfStreamReader(const u8* data, const usize size)
        : data_(data), size_(size), memory_mode_(true)
    {
    }

    u8 SwfStreamReader::read_raw_byte()
    {
        if (memory_mode_)
        {
            if (pos_ >= size_)
            {
                return 0;
            }
            return data_[pos_++];
        }

        u8 value = 0;
        stream_->read(reinterpret_cast<char*>(&value), 1);
        return value;
    }

    void SwfStreamReader::read_raw(void* dst, const usize count)
    {
        if (count == 0)
        {
            return;
        }

        if (memory_mode_)
        {
            const usize available = pos_ < size_ ? size_ - pos_ : 0;
            const usize copied = count < available ? count : available;
            if (copied != 0)
            {
                std::memcpy(dst, data_ + pos_, copied);
            }
            if (copied < count)
            {
                std::memset(static_cast<u8*>(dst) + copied, 0, count - copied);
            }
            pos_ += copied;
            return;
        }

        std::memset(dst, 0, count);
        stream_->read(static_cast<char*>(dst), static_cast<std::streamsize>(count));
    }

    bool SwfStreamReader::is_eof() const
    {
        if (memory_mode_)
        {
            return pos_ >= size_;
        }
        return stream_->peek() == EOF;
    }

    usize SwfStreamReader::position() const
    {
        if (memory_mode_)
        {
            return pos_;
        }
        return static_cast<usize>(stream_->tellg());
    }

    usize SwfStreamReader::bytes_left() const
    {
        if (memory_mode_)
        {
            return size_ - pos_;
        }
        return static_cast<size_t>(end_pos - stream_->tellg());
    }

    f32 SwfStreamReader::read_fixed8()
    {
        // SWF FIXED8 is 8.8 signed (the original C# used ReadUInt16).
        return read_si16() / 256.0f;
    }

    f32 SwfStreamReader::read_fixed()
    {
        // SWF FIXED is 16.16 signed.
        return read_si32() / 65536.0f;
    }

    f32 SwfStreamReader::read_fb(const u32 bits)
    {
        const i32 value = read_sb(bits);
        return value / 65536.0f;
    }

    u16 SwfStreamReader::read_ui16()
    {
        align_to_byte();
        u16 value;
        read_raw(&value, sizeof(value));
        return value;
    }

    i16 SwfStreamReader::read_si16()
    {
        align_to_byte();
        i16 value;
        read_raw(&value, sizeof(value));
        return value;
    }

    u32 SwfStreamReader::read_ui32()
    {
        align_to_byte();
        u32 value;
        read_raw(&value, sizeof(value));
        return value;
    }

    i32 SwfStreamReader::read_si32()
    {
        align_to_byte();
        i32 value;
        read_raw(&value, sizeof(value));
        return value;
    }

    u64 SwfStreamReader::read_ui64()
    {
        align_to_byte();
        u64 value;
        read_raw(&value, sizeof(value));
        return value;
    }

    u8 SwfStreamReader::read_byte()
    {
        align_to_byte();
        return read_raw_byte();
    }

    Vec<u8> SwfStreamReader::read_bytes(const usize count)
    {
        align_to_byte();
        Vec<u8> buffer(count);
        read_raw(buffer.data(), count);
        return buffer;
    }

    std::span<const u8> SwfStreamReader::read_span(const usize count)
    {
        align_to_byte();

        if (memory_mode_)
        {
            const usize available = pos_ < size_ ? size_ - pos_ : 0;
            const usize n = count < available ? count : available;
            if (n == 0)
            {
                return {};
            }
            const std::span<const u8> view(data_ + pos_, n);
            pos_ += n;
            return view;
        }

        scratch_ = read_bytes(count);
        return { scratch_.data(), scratch_.size() };
    }

    Vec<u8> SwfStreamReader::read_rest()
    {
        return read_bytes(bytes_left());
    }

    u32 SwfStreamReader::read_encoded_u32()
    {
        align_to_byte();
        u32 val = 0;

        auto read_byte_part = [this](u32& value, const int shift) -> bool {
            const u8 bt = read_byte();
            value |= (bt & 0x7fu) << shift;
            return (bt & 0x80) == 0;
            };

        if (read_byte_part(val, 0)) return val;
        if (read_byte_part(val, 7)) return val;
        if (read_byte_part(val, 14)) return val;
        if (read_byte_part(val, 21)) return val;

        const u8 bt = read_byte();
        val |= (bt & 0x7fu) << 28;
        return val;
    }

    std::string SwfStreamReader::read_string()
    {
        align_to_byte();
        std::string result;
        while (true)
        {
            const u8 bt = read_raw_byte();
            if (bt == 0)
            {
                break;
            }
            result.push_back(static_cast<char>(bt));
        }
        return result;
    }

    f32 SwfStreamReader::read_float()
    {
        align_to_byte();
        f32 value;
        read_raw(&value, sizeof(value));
        return value;
    }

    f64 SwfStreamReader::read_double()
    {
        const u32 high = read_ui32();
        const u32 low = read_ui32();
        const u64 combined = (static_cast<u64>(high) << 32) | low;

        // 安全的方式：使用 memcpy 避免未定义行为
        f64 result;
        std::memcpy(&result, &combined, sizeof(result));
        return result;
    }

    float SwfStreamReader::read_f16()
    {
        const u16 data = read_ui16();
        if (data == 0) return 0.0f;

        const i32 sign = data & 0x8000;
        const i32 exp = (data & 0x7c00) >> 10;
        i32 m = (data & 0x3ff) | 0x400;

        if (sign != 0) m = -m;
        const i32 k = 1 << exp;
        constexpr float bias = static_cast <f32>(1 << 25);

        return static_cast<f32>(m) * static_cast <f32>(k) / bias;
    }

    u32 SwfStreamReader::read_bits(const u32 count)
    {
        if (count == 0)
        {
            return 0;
        }

        while (bit_count_ < count)
        {
            // Memory-backed readers can refill 32 bits at once; bit_count_ is
            // below count (<= 32) here, so the buffer never overflows 64 bits.
            if (memory_mode_ && size_ - pos_ >= 4)
            {
                const u32 chunk =
                    (static_cast<u32>(data_[pos_]) << 24) |
                    (static_cast<u32>(data_[pos_ + 1]) << 16) |
                    (static_cast<u32>(data_[pos_ + 2]) << 8) |
                    static_cast<u32>(data_[pos_ + 3]);
                pos_ += 4;
                bit_buffer_ = (bit_buffer_ << 32) | chunk;
                bit_count_ = static_cast<u8>(bit_count_ + 32);
            }
            else
            {
                bit_buffer_ = (bit_buffer_ << 8) | read_raw_byte();
                bit_count_ = static_cast<u8>(bit_count_ + 8);
            }
        }

        bit_count_ = static_cast<u8>(bit_count_ - count);
        const u64 mask = (1ull << count) - 1ull;
        return static_cast<u32>((bit_buffer_ >> bit_count_) & mask);
    }

    void SwfStreamReader::unread_bytes(const u32 count)
    {
        if (count == 0)
        {
            return;
        }

        if (memory_mode_)
        {
            pos_ = pos_ >= count ? pos_ - count : 0;
            return;
        }

        // A failed read leaves eof/fail set; clear it before seeking back.
        stream_->clear();
        stream_->seekg(-static_cast<std::streamoff>(count), std::ios::cur);
    }

    bool SwfStreamReader::read_bit()
    {
        return read_bits(1) != 0;
    }

    i32 SwfStreamReader::read_sb(const u32 count)
    {
        if (count == 0)
        {
            return 0;
        }

        const u32 raw = read_bits(count);
        if (count >= 32)
        {
            return static_cast<i32>(raw);
        }

        const u32 sign_bit = 1u << (count - 1);
        return static_cast<i32>(raw ^ sign_bit) - static_cast<i32>(sign_bit);
    }

    u32 SwfStreamReader::read_ub(const u32 count)
    {
        return read_bits(count);
    }

    void SwfStreamReader::align_to_byte()
    {
        // Whole prefetched bytes are returned to the stream; the partial
        // current byte is simply dropped.
        unread_bytes(bit_count_ / 8);
        bit_buffer_ = 0;
        bit_count_ = 0;
    }
}