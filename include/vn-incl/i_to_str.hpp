/*
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Nihilai Collective Corp
 * https://github.com/nihilai-collective/void-numerics
 * include/vn-incl/i_to_str.hpp
 */

#pragma once

#include <vn-incl/utility.hpp>

namespace vn {

	namespace detail {

		struct digit_writer {
			VN_INLINE static constexpr void write_four(char* __restrict buf, const uint32_t value) noexcept {
				pow2_memcpy_wrapper<4ULL>(buf, four_digit_data + value);
			}

			VN_INLINE static constexpr char* write_one_or_two(char* __restrict buf VN_LIFETIME_BOUND, const uint32_t value) noexcept {
				pow2_memcpy_wrapper<2ULL>(buf, one_or_two_digit_data + value);
				return buf + 1 + static_cast<uint64_t>(value >= 10U);
			}

			VN_INLINE static constexpr char* write_one_to_four(char* __restrict buf VN_LIFETIME_BOUND, const uint32_t value) noexcept {
				const uint32_t zeros = static_cast<uint32_t>(value < 10U) + static_cast<uint32_t>(value < 100U) + static_cast<uint32_t>(value < 1000U);
				if consteval {
					const uint32_t shift   = zeros * 8U;
					const uint32_t shifted = std::endian::native == std::endian::little ? four_digit_data[value] >> shift : four_digit_data[value] << shift;
					pow2_memcpy_wrapper<4ULL>(buf, &shifted);
				} else {
					pow2_memcpy_wrapper<4ULL>(buf, std::bit_cast<const char*>(four_digit_data + value) + zeros);
				}
				return buf + 4 - zeros;
			}

			VN_INLINE static constexpr void write_eight(char* __restrict buf, const uint32_t value) noexcept {
				const uint32_t high = static_cast<uint32_t>((static_cast<uint64_t>(value) * 109951163ULL) >> 40);
				write_four(buf, high);
				write_four(buf + 4, value - high * 10000U);
			}

			VN_INLINE static constexpr char* write_one_to_four_exact(char* __restrict buf VN_LIFETIME_BOUND, const uint32_t value) noexcept {
				if (value < 10U) {
					buf[0] = static_cast<char>('0' + value);
					return buf + 1;
				}
				if (value < 100U) {
					pow2_memcpy_wrapper<2ULL>(buf, one_or_two_digit_data + value);
					return buf + 2;
				}
				if (value < 1000U) {
					const uint32_t high = value / 10U;
					pow2_memcpy_wrapper<2ULL>(buf, one_or_two_digit_data + high);
					buf[2] = static_cast<char>('0' + (value - high * 10U));
					return buf + 3;
				}
				write_four(buf, value);
				return buf + 4;
			}

			VN_INLINE static constexpr char* write_below_1e8(char* __restrict buf VN_LIFETIME_BOUND, const uint32_t value) noexcept {
				if (value < 10000U) {
					return write_one_to_four_exact(buf, value);
				}
				const uint32_t high = static_cast<uint32_t>((static_cast<uint64_t>(value) * 109951163ULL) >> 40);
				buf					= write_one_to_four(buf, high);
				write_four(buf, value - high * 10000U);
				return buf + 4;
			}
		};

		template<typename v_type> struct to_chars_unchecked;

		template<uint64_types v_type> struct to_chars_unchecked<v_type> {
			static constexpr uint64_t max_write{ 20ULL };

			VN_INLINE static constexpr char* impl(char* __restrict buf VN_LIFETIME_BOUND, const v_type value) noexcept {
				if (value < 100000000ULL) {
					return digit_writer::write_below_1e8(buf, static_cast<uint32_t>(value));
				}
				const uint64_t high = value / 100000000ULL;
				const uint32_t low	= static_cast<uint32_t>(value - high * 100000000ULL);
				if (high < 100ULL) {
					buf = digit_writer::write_one_or_two(buf, static_cast<uint32_t>(high));
				} else if (high < 100000000ULL) {
					buf = digit_writer::write_below_1e8(buf, static_cast<uint32_t>(high));
				} else {
					const uint64_t top = high / 100000000ULL;
					buf				   = digit_writer::write_one_to_four(buf, static_cast<uint32_t>(top));
					digit_writer::write_eight(buf, static_cast<uint32_t>(high - top * 100000000ULL));
					buf += 8;
				}
				digit_writer::write_eight(buf, low);
				return buf + 8;
			}
		};

		template<uint32_types v_type> struct to_chars_unchecked<v_type> {
			static constexpr uint64_t max_write{ 10ULL };

			VN_INLINE static constexpr char* impl(char* __restrict buf VN_LIFETIME_BOUND, const v_type value) noexcept {
				if (value < 100000000U) {
					return digit_writer::write_below_1e8(buf, static_cast<uint32_t>(value));
				}
				const uint32_t high = static_cast<uint32_t>(value / 100000000ULL);
				buf					= digit_writer::write_one_or_two(buf, high);
				digit_writer::write_eight(buf, static_cast<uint32_t>(value) - high * 100000000U);
				return buf + 8;
			}
		};

		template<uint16_types v_type> struct to_chars_unchecked<v_type> {
			static constexpr uint64_t max_write{ 5ULL };

			VN_INLINE static constexpr char* impl(char* __restrict buf VN_LIFETIME_BOUND, const v_type value) noexcept {
				return digit_writer::write_below_1e8(buf, static_cast<uint32_t>(value));
			}
		};

		template<uint8_types v_type> struct to_chars_unchecked<v_type> {
			static constexpr uint64_t max_write{ 4ULL };

			VN_INLINE static constexpr char* impl(char* __restrict buf VN_LIFETIME_BOUND, const v_type value) noexcept {
				return digit_writer::write_one_to_four_exact(buf, static_cast<uint32_t>(value));
			}
		};

		template<int_types v_type> struct to_chars_unchecked<v_type> {
			using unsigned_type = std::make_unsigned_t<v_type>;

			static constexpr uint64_t max_write{ to_chars_unchecked<unsigned_type>::max_write + 1ULL };

			VN_INLINE static constexpr char* impl(char* __restrict buf VN_LIFETIME_BOUND, const v_type value) noexcept {
				const bool negative			  = value < 0;
				const unsigned_type magnitude = negative ? static_cast<unsigned_type>(unsigned_type{ 0 } - static_cast<unsigned_type>(value)) : static_cast<unsigned_type>(value);
				if (negative) {
					*buf = '-';
					++buf;
				}
				return to_chars_unchecked<unsigned_type>::impl(buf, magnitude);
			}
		};

		template<typename v_type> struct to_chars_impl {
			static constexpr uint64_t max_write{ to_chars_unchecked<v_type>::max_write };

			inline static constexpr char* impl_short(char* __restrict buf VN_LIFETIME_BOUND, char* __restrict end, const v_type value) noexcept {
				char scratch[max_write]{};
				const uint64_t length = static_cast<uint64_t>(to_chars_unchecked<v_type>::impl(scratch, value) - scratch);
				if (length > static_cast<uint64_t>(end - buf)) {
					return nullptr;
				}
				for (uint64_t x = 0; x < length; ++x) {
					buf[x] = scratch[x];
				}
				return buf + length;
			}

			VN_INLINE static constexpr char* impl(char* __restrict buf VN_LIFETIME_BOUND, char* __restrict end, const v_type value) noexcept {
				return static_cast<uint64_t>(end - buf) >= max_write ? to_chars_unchecked<v_type>::impl(buf, value) : impl_short(buf, end, value);
			}
		};

		template<uint8_types v_type> struct to_chars_impl<v_type> {
			VN_INLINE static constexpr char* impl(char* __restrict buf VN_LIFETIME_BOUND, char* __restrict last, const v_type value) noexcept {
				uint32_t packed;
				pow2_memcpy_wrapper<4ULL>(&packed, &three_digit_data[static_cast<uint8_t>(value)]);
				const uint32_t len{ packed >> 24 };
				if (static_cast<uint64_t>(last - buf) < static_cast<uint64_t>(len)) {
					return nullptr;
				}
				if (len == 3u) {
					pow2_memcpy_wrapper<2ULL>(buf, &packed);
					buf[2] = static_cast<char>(packed >> 16);
				} else if (len == 2u) {
					pow2_memcpy_wrapper<2ULL>(buf, &packed);
				} else {
					buf[0] = static_cast<char>(packed);
				}
				return buf + len;
			}
		};

		template<int8_types v_type> struct to_chars_impl<v_type> {
			VN_INLINE static constexpr char* impl(char* __restrict buf VN_LIFETIME_BOUND, char* __restrict last, const v_type value) noexcept {
				const uint8_t negative = static_cast<uint8_t>(value < 0);
				if (static_cast<uint64_t>(last - buf) < negative) {
					return nullptr;
				}
				const uint8_t magnitude = negative ? static_cast<uint8_t>(uint8_t{ 0 } - static_cast<uint8_t>(value)) : static_cast<uint8_t>(value);
				if (negative) {
					*buf = '-';
				}
				return to_chars_impl<uint8_t>::impl(buf + negative, last, magnitude);
			}
		};
	}

	template<detail::integer_types v_type> VN_INLINE constexpr std::to_chars_result to_chars(char* first, char* last, v_type value, int32_t base = 10) noexcept {
		if (base == 10) {
			char* end = detail::to_chars_impl<v_type>::impl(first, last, value);
			return (end != nullptr) ? std::to_chars_result{ end, std::errc{} } : std::to_chars_result{ last, std::errc::value_too_large };
		} else {
			auto r = std::to_chars(first, last, value, base);
			return { r.ptr, r.ec };
		}
	}

}
