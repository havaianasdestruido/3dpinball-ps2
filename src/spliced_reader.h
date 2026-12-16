#pragma once

#include <cstdint>

// Full Tilt stores words little-endian in a byte stream. A pixel is a
// two-byte depth followed by one byte of colour, so words may be unaligned.
inline uint16_t read_spliced_word(const uint8_t*& src)
{
	const uint16_t value = static_cast<uint16_t>(src[0]) |
		(static_cast<uint16_t>(src[1]) << 8);
	src += 2;
	return value;
}

// Decode into tightly packed buffers, which the caller has already filled
// with the transparent colour and depth. The terminator is a negative stride.
inline void decode_spliced_bitmap(const uint8_t* src, char* pixels, uint16_t* depths,
                                 int width, int tableWidth)
{
	for (int dst = 0;;)
	{
		int stride = static_cast<int16_t>(read_spliced_word(src));
		if (stride < 0)
			break;
		if (stride > width)
			stride += width - tableWidth;
		// A backwards step is not valid, even in builds without assertions.
		if (stride < 0)
			break;
		dst += stride;
		for (auto count = read_spliced_word(src); count; --count)
		{
			depths[dst] = read_spliced_word(src);
			pixels[dst++] = static_cast<char>(*src++);
		}
	}
}
