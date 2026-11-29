/*
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Nihilai Collective Corp
 * https://github.com/nihilai-collective/void-numerics
 * include/vn-incl/utility.hpp
 */

#pragma once

#include <vn-incl/concepts.hpp>

namespace vn {

	namespace detail {

		template<integer_types v_type> inline constexpr uint64_t max_digits_v{ []<integer_types v_type_local>() consteval {
			if constexpr (integral8_types<v_type_local>) {
				return 3ULL;
			} else if constexpr (integral16_types<v_type_local>) {
				return 5ULL;
			} else if constexpr (integral32_types<v_type_local>) {
				return 10ULL;
			} else if constexpr (int64_types<v_type_local>) {
				return 19ULL;
			} else if constexpr (uint64_types<v_type_local>) {
				return 20ULL;
			} else {
				static_assert(sizeof(v_type_local) != 0, "Unsupported integer type being passed.");
			}
		}.template operator()<v_type>() };

		template<integer_types v_type> using next_higher_int_t = decltype([]<integer_types v_type_local>() consteval {
			if constexpr (uint8_types<v_type_local>) {
				return uint16_t{};
			} else if constexpr (uint16_types<v_type_local>) {
				return uint32_t{};
			} else if constexpr (uint32_types<v_type_local>) {
				return uint64_t{};
			} else if constexpr (int8_types<v_type_local>) {
				return int16_t{};
			} else if constexpr (int16_types<v_type_local>) {
				return int32_t{};
			} else if constexpr (int32_types<v_type_local>) {
				return int64_t{};
			} else {
				static_assert(sizeof(v_type_local) != 0, "Unsupported integer type being passed.");
			}
		}.template operator()<v_type>());

		template<uint8_types auto repeat, uint_types v_type> inline constexpr uint64_t repeat_bytes_v = static_cast<v_type>(0x0101010101010101ull) * static_cast<v_type>(repeat);

		template<bool negative> inline constexpr uint64_t comp_val_addition{ []() consteval {
			if constexpr (negative) {
				return 1ULL;
			} else {
				return 0ULL;
			}
		}() };

		template<typename v_type, bool negative> consteval std::array<std::make_unsigned_t<v_type>, 256> gen_raw_comp_vals() noexcept {
			static constexpr auto max_value{ static_cast<std::make_unsigned_t<v_type>>(std::numeric_limits<base_t<v_type>>::max()) + comp_val_addition<negative> };
			std::array<std::make_unsigned_t<v_type>, 256> return_values_interna{};
			return_values_interna['0'] = (max_value - 0) / 10;
			return_values_interna['1'] = (max_value - 1) / 10;
			return_values_interna['2'] = (max_value - 2) / 10;
			return_values_interna['3'] = (max_value - 3) / 10;
			return_values_interna['4'] = (max_value - 4) / 10;
			return_values_interna['5'] = (max_value - 5) / 10;
			return_values_interna['6'] = (max_value - 6) / 10;
			return_values_interna['7'] = (max_value - 7) / 10;
			return_values_interna['8'] = (max_value - 8) / 10;
			return_values_interna['9'] = (max_value - 9) / 10;
			return return_values_interna;
		};

		template<typename v_type, bool negative> alignas(64) inline constexpr std::array<std::make_unsigned_t<v_type>, 256> raw_comp_vals{ gen_raw_comp_vals<v_type, negative>() };

		template<typename v_type, bool negative> alignas(64) inline constexpr const std::make_unsigned_t<v_type>* __restrict comp_vals{ raw_comp_vals<v_type, negative>.data() };

		template<uint8_types v_type> VN_INLINE constexpr bool is_digit(v_type c) noexcept {
			return c - static_cast<uint8_t>('0') < 10;
		}

		consteval std::array<uint16_t, 100> gen_one_or_two_digit_table() noexcept {
			std::array<uint16_t, 100> result{};
			for (uint64_t i = 0; i < 100; ++i) {
				const uint16_t first  = static_cast<uint16_t>(static_cast<uint8_t>('0') + (i < 10 ? i : i / 10));
				const uint16_t second = static_cast<uint16_t>(i < 10 ? 0 : static_cast<uint8_t>('0') + i % 10);
				result[i]			  = std::endian::native == std::endian::little ? static_cast<uint16_t>(first | (second << 8)) : static_cast<uint16_t>((first << 8) | second);
			}
			return result;
		}

		consteval std::array<uint32_t, 256> gen_three_digit_table() noexcept {
			std::array<uint32_t, 256> result{};
			for (uint32_t i = 0; i < 256; ++i) {
				const uint32_t d0	 = static_cast<uint8_t>('0') + (i / 100);
				const uint32_t d1	 = static_cast<uint8_t>('0') + (i / 10 % 10);
				const uint32_t d2	 = static_cast<uint8_t>('0') + (i % 10);
				const uint32_t len	 = i > 99u ? 3u : i > 9u ? 2u : 1u;
				const uint32_t shift = 8u * (3u - len);
				if constexpr (std::endian::native == std::endian::little) {
					result[i] = ((d0 | (d1 << 8) | (d2 << 16)) >> shift) | (len << 24);
				} else {
					result[i] = ((d0 << 24) | (d1 << 16) | (d2 << 8)) << shift;
				}
			}
			return result;
		}

		consteval std::array<uint32_t, 10000> gen_four_digit_table() noexcept {
			std::array<uint32_t, 10000> result{};
			for (uint64_t i = 0; i < 10000; ++i) {
				uint64_t divisor = 1000;
				for (uint64_t j = 0; j < sizeof(uint32_t); ++j) {
					const auto digit	 = static_cast<uint32_t>(static_cast<uint8_t>('0') + (i / divisor % 10));
					const uint64_t shift = (std::endian::native == std::endian::little ? j : sizeof(uint32_t) - 1 - j) * 8;
					result[i] |= static_cast<uint32_t>(digit << shift);
					divisor /= 10;
				}
			}
			return result;
		}

		alignas(64) inline constexpr auto one_or_two_digit_table{ gen_one_or_two_digit_table() };
		inline constexpr const auto* __restrict one_or_two_digit_data = one_or_two_digit_table.data();
		alignas(64) inline constexpr auto three_digit_table{ gen_three_digit_table() };
		inline constexpr const auto* __restrict three_digit_data = three_digit_table.data();
		alignas(64) inline constexpr auto four_digit_table{ gen_four_digit_table() };
		inline constexpr const auto* __restrict four_digit_data = four_digit_table.data();

		template<uint_types v_type> VN_INLINE v_type min(v_type val_01, v_type val_02) noexcept {
			return val_01 < val_02 ? val_01 : val_02;
		}

	}

}
