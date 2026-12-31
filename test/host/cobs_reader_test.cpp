#include <cassert>
#include <cstdint>
#include <iostream>
#include <vector>

#include "cobs.h"

namespace {
std::vector<uint8_t> frame(uint32_t value) {
    CobsPayload<16> payload;
    payload.Append(value);
    const auto package = payload.Encode();
    return {package.data, package.data + package.length};
}

template <std::size_t N>
void feed(CobsReader<N>& reader, const std::vector<uint8_t>& bytes) {
    for (uint8_t byte : bytes) {
        reader.AppendToBuffer(static_cast<char>(byte));
    }
}

template <std::size_t N>
void expect(CobsReader<N>& reader, uint32_t wanted) {
    assert(reader.IsDone());
    uint32_t actual = 0;
    assert(reader.ParseInto(actual));
    assert(actual == wanted);
}
}  // namespace

int main() {
    constexpr uint32_t first = 0x12003456;
    constexpr uint32_t second = 0x89abcdef;
    const auto good = frame(first);
    const auto next = frame(second);

    CobsReader<64> reader;
    feed(reader, good);
    expect(reader, first);

    auto bad_checksum = good;
    bad_checksum[2] ^= 0x40;
    feed(reader, bad_checksum);
    assert(!reader.IsDone());
    feed(reader, next);
    expect(reader, second);

    std::vector<uint8_t> truncated(good.begin(), good.begin() + good.size() / 2);
    truncated.push_back(0);
    feed(reader, truncated);
    assert(!reader.IsDone());
    feed(reader, next);
    expect(reader, second);

    std::vector<uint8_t> missing_delimiter(good.begin(), good.end() - 1);
    missing_delimiter.insert(missing_delimiter.end(), next.begin(), next.end());
    feed(reader, missing_delimiter);
    feed(reader, good);
    expect(reader, first);

    feed(reader, {0, 0, 0});
    assert(!reader.IsDone());
    feed(reader, good);
    expect(reader, first);

    CobsReader<12> small;
    feed(small, std::vector<uint8_t>(32, 0x55));
    small.AppendToBuffer(0);
    assert(!small.IsDone());
    feed(small, good);
    expect(small, first);

    std::vector<uint8_t> malformed{8, 1, 2, 0};
    feed(reader, malformed);
    assert(!reader.IsDone());
    feed(reader, next);
    expect(reader, second);

    const uint8_t malformed_block[]{5, 1, 2};
    uint8_t bounded_output[]{0xa5, 0xa5, 0xa5, 0xa5};
    assert(cobsDecode(bounded_output, malformed_block,
                      sizeof(malformed_block)) == 0);
    for (uint8_t byte : bounded_output) {
        assert(byte == 0xa5);
    }

    std::vector<uint8_t> payload(300);
    for (std::size_t i = 0; i < payload.size(); ++i) {
        payload[i] = i % 31 == 0 ? 0 : static_cast<uint8_t>(i);
    }
    std::vector<uint8_t> encoded(packageFromPayloadSize(payload.size()));
    std::vector<uint8_t> terminated = payload;
    terminated.push_back(0);
    const std::size_t length = cobsEncode(encoded.data(), terminated.data(),
                                          terminated.data() + terminated.size());
    encoded.resize(length);
    std::vector<uint8_t> decoded(payload.size());
    assert(cobsDecode(decoded.data(), encoded.data(), encoded.size() - 1) ==
           payload.size());
    assert(decoded == payload);

    std::cout << "cobs reader recovery tests passed\n";
}
