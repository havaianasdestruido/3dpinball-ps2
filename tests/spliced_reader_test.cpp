#include "../src/spliced_reader.h"
#include <cassert>
#include <cstring>

int main()
{
    // Start at an odd address. Three-byte pixels make subsequent depth and
    // run headers alternate between aligned and unaligned addresses.
    const uint8_t data[] = {
        0, // padding
        1, 0, 2, 0, 0x34, 0x12, 0x80, 0xcd, 0xab, 0x42,
        5, 0, 1, 0, 0xfe, 0xff, 0x7f,
        0xff, 0xff
    };
    char pixels[8];
    uint16_t depths[8];
    std::memset(pixels, 0xff, sizeof pixels);
    for (auto& depth : depths) depth = 0xffff;
    // A table width of 6 and sprite width of 4 turn the second skip of 5
    // into 3, placing its pixel at index 6.
    decode_spliced_bitmap(data + 1, pixels, depths, 4, 6);
    assert(static_cast<uint8_t>(pixels[0]) == 0xff && depths[0] == 0xffff);
    assert(static_cast<uint8_t>(pixels[1]) == 0x80 && depths[1] == 0x1234);
    assert(static_cast<uint8_t>(pixels[2]) == 0x42 && depths[2] == 0xabcd);
    assert(static_cast<uint8_t>(pixels[6]) == 0x7f && depths[6] == 0xfffe);
    assert(static_cast<uint8_t>(pixels[7]) == 0xff && depths[7] == 0xffff);
}
