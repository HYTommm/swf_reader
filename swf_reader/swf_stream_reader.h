/**
 * @file    swf_stream_reader.h
 *
 * Original C# implementation: Copyright (c) 2018 Sergey Savchuk
 * C++ port: Copyright (c) 2025 HYTomZ
 *
 * Licensed under the MIT License.
 */
#pragma once

#include "i_swf_stream_reader.h"

namespace swf_reader
{
    class SwfStreamReader final : public ISwfStreamReader
    {
    public:
        explicit SwfStreamReader(std::istream& stream);
        // Reads from a borrowed memory buffer; the buffer must outlive the reader.
        // Avoids the std::istream virtual layer for per-tag parsing.
        SwfStreamReader(const u8* data, usize size);

        ~SwfStreamReader() override = default;
        SwfStreamReader(const SwfStreamReader&) = delete;
        SwfStreamReader& operator=(const SwfStreamReader&) = delete;

        SwfStreamReader(SwfStreamReader&&) = default;
        SwfStreamReader& operator=(SwfStreamReader&&) = default;

        [[nodiscard]] bool is_eof() const override;
        [[nodiscard]] usize position() const override;
        [[nodiscard]] usize bytes_left() const override;

        f32 read_fixed8() override;
        f32 read_fixed() override;
        f32 read_fb(u32 bits) override;

        u16 read_ui16() override;
        i16 read_si16() override;

        u32  read_ui32() override;
        i32 read_si32() override;

        u64 read_ui64() override;
        u32 read_encoded_u32() override;

        u8 read_byte() override;
        Vec<u8> read_bytes(usize count) override;
        std::span<const u8> read_span(usize count) override;
        Vec<u8> read_rest() override;

        std::string read_string() override;

        f32 read_float() override;
        f64 read_double() override;
        f32 read_f16() override;

        bool read_bit() override;
        i32 read_sb(u32 count) override;
        u32 read_ub(u32 count) override;
        void align_to_byte() override;

    private:
        [[nodiscard]] u8 read_raw_byte();
        void read_raw(void* dst, usize count);
        [[nodiscard]] u32 read_bits(u32 count);
        void unread_bytes(u32 count);

        std::istream* stream_ = nullptr;
        const u8* data_ = nullptr;
        usize size_ = 0;
        usize pos_ = 0;
        bool memory_mode_ = false;

        // MSB-first bit stream: valid bits sit in the low bit_count_ bits.
        u64 bit_buffer_ = 0;
        u8 bit_count_ = 0;
        Vec<u8> scratch_; // backing store for read_span on stream-backed readers
        std::streampos end_pos{};

        //Vec<u8> my_buffer = Vec<u8>(buffer_size);
    };
}
