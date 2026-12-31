/*
    *  Flybrix Flight Controller -- Copyright 2018 Flying Selfie Inc. d/b/a Flybrix
    *
    *  http://www.flybrix.com
*/

#include "cobs.h"

size_t cobsEncode(uint8_t* dst_ptr, const uint8_t* src_begin, const uint8_t* src_end) {
    uint8_t* dst_counter{dst_ptr++};
    uint8_t* dst_begin{dst_ptr};
    *dst_counter = 0;
    while (src_begin != src_end) {
        if (*dst_counter == 0xFE) {
            *dst_counter = 0xFF;
            dst_counter = dst_ptr++;
            *dst_counter = 0;
        }

        uint8_t val{*src_begin++};
        ++*dst_counter;

        if (val) {
            *dst_ptr++ = val;
        } else {
            dst_counter = dst_ptr++;
            *dst_counter = 0;
        }
    }
    return dst_ptr - dst_begin + 1;
}

std::size_t cobsDecode(uint8_t* dst_ptr, const uint8_t* src_ptr,
                       std::size_t src_length) {
    std::size_t dst_length = 0;
    std::size_t src_offset = 0;

    while (src_offset < src_length) {
        const uint8_t code = src_ptr[src_offset++];
        if (!code) {
            return 0;
        }

        const std::size_t block_length = code - 1;
        if (block_length > src_length - src_offset) {
            return 0;
        }
        for (std::size_t i = 0; i < block_length; ++i) {
            dst_ptr[dst_length++] = src_ptr[src_offset++];
        }
        if (code < 0xFF && src_offset < src_length) {
            dst_ptr[dst_length++] = 0;
        }
    }

    return dst_length;
}
