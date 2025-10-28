#pragma once
#include "include.h"

namespace support
{
	__forceinline uint64_t rdrand64() noexcept
	{
		uint64_t val = 0;
		while (!_rdrand64_step(&val)) _mm_pause();
		return val;
	}

	template <uint64_t Min, uint64_t Max>
	__forceinline uint64_t random_int() noexcept
	{
		static_assert(Min <= Max, "invalid range");
		constexpr uint64_t range = Max - Min + 1ULL;
		if constexpr (range == 0ULL)
		{
			return Min + rdrand64();
		}
		else
		{
			constexpr uint64_t max_u64 = std::numeric_limits<uint64_t>::max();
			constexpr uint64_t bound = (max_u64 / range) * range;
			uint64_t r;
			do { r = rdrand64(); } while (r >= bound);
			return Min + (r % range);
		}
	}

	template <typename CharT>
	__forceinline std::basic_string<CharT> random_str(size_t len) noexcept
	{
		using StrT = std::basic_string<CharT>;
		StrT out;
		if (len == 0) return out;
		out.resize(len);

		if constexpr (std::is_same_v<CharT, char>)
		{
			static constexpr std::array<char, 62> charset = {
				'0', '1', '2', '3', '4', '5', '6', '7', '8', '9',
				'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L', 'M', 'N', 'O', 'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z',
				'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h', 'i', 'j', 'k', 'l', 'm', 'n', 'o', 'p', 'q', 'r', 's', 't', 'u', 'v', 'w', 'x', 'y', 'z'
			};
			constexpr size_t N = charset.size();
			for (size_t i = 0; i < len; ++i)
			{
				const uint64_t idx = random_int<0, N - 1>();
				out[i] = charset[static_cast<size_t>(idx)];
			}
		}
		else if constexpr (std::is_same_v<CharT, wchar_t>)
		{
			static constexpr std::array<wchar_t, 62> charset = {
				L'0', L'1', L'2', L'3', L'4', L'5', L'6', L'7', L'8', L'9',
				L'A', L'B', L'C', L'D', L'E', L'F', L'G', L'H', L'I', L'J', L'K', L'L', L'M', L'N', L'O', L'P', L'Q', L'R', L'S', L'T', L'U', L'V', L'W', L'X', L'Y', L'Z',
				L'a', L'b', L'c', L'd', L'e', L'f', L'g', L'h', L'i', L'j', L'k', L'l', L'm', L'n', L'o', L'p', L'q', L'r', L's', L't', L'u', L'v', L'w', L'x', L'y', L'z'
			};
			constexpr size_t N = charset.size();
			for (size_t i = 0; i < len; ++i)
			{
				const uint64_t idx = random_int<0, N - 1>();
				out[i] = charset[static_cast<size_t>(idx)];
			}
		}
		else return {};

		return out;
	}
}