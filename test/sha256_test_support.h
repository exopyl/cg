#pragma once

// SHA-256 (FIPS 180-4) des tests : empreinte incrementale, rendue en 64
// chiffres hexadecimaux minuscules. Registre :
// src/cgarchi/docs/temple_grammar_implementation.md, C-118.

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace test_sha256
{

class Sha256
{
public:
	void Update (const void *data, std::size_t size)
	{
		const unsigned char *p = static_cast<const unsigned char *> (data);
		m_length += size;
		while (size > 0)
		{
			const std::size_t take = std::min (size, m_block.size () - m_used);
			for (std::size_t k = 0; k < take; ++k)
				m_block[m_used + k] = p[k];
			m_used += take;
			p += take;
			size -= take;
			if (m_used == m_block.size ())
			{
				Compress (m_block.data ());
				m_used = 0;
			}
		}
	}

	void Update (std::string_view bytes) { Update (bytes.data (), bytes.size ()); }

	// Empreinte du message lu ; l'objet n'est plus utilisable ensuite.
	std::string Hex ()
	{
		const std::uint64_t bits = static_cast<std::uint64_t> (m_length) * 8u;
		const unsigned char one = 0x80, zero = 0;
		Update (&one, 1);
		while (m_used != 56)
			Update (&zero, 1);
		unsigned char length[8];
		for (int k = 0; k < 8; ++k)
			length[k] = static_cast<unsigned char> (bits >> (56 - 8 * k));
		Update (length, 8);
		static const char *const digits = "0123456789abcdef";
		std::string out;
		for (std::uint32_t h : m_state)
			for (int shift = 28; shift >= 0; shift -= 4)
				out += digits[(h >> shift) & 0xfu];
		return out;
	}

private:
	static std::uint32_t Rotr (std::uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }

	void Compress (const unsigned char *block)
	{
		static const std::uint32_t k[64] = {
			0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
			0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
			0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
			0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
			0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
			0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
			0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
			0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
		std::uint32_t w[64];
		for (int t = 0; t < 16; ++t)
			w[t] = (std::uint32_t (block[4 * t]) << 24) | (std::uint32_t (block[4 * t + 1]) << 16) |
			       (std::uint32_t (block[4 * t + 2]) << 8) | std::uint32_t (block[4 * t + 3]);
		for (int t = 16; t < 64; ++t)
		{
			const std::uint32_t s0 = Rotr (w[t - 15], 7) ^ Rotr (w[t - 15], 18) ^ (w[t - 15] >> 3);
			const std::uint32_t s1 = Rotr (w[t - 2], 17) ^ Rotr (w[t - 2], 19) ^ (w[t - 2] >> 10);
			w[t] = w[t - 16] + s0 + w[t - 7] + s1;
		}
		std::uint32_t a = m_state[0], b = m_state[1], c = m_state[2], d = m_state[3];
		std::uint32_t e = m_state[4], f = m_state[5], g = m_state[6], h = m_state[7];
		for (int t = 0; t < 64; ++t)
		{
			const std::uint32_t t1 = h + (Rotr (e, 6) ^ Rotr (e, 11) ^ Rotr (e, 25)) + ((e & f) ^ (~e & g)) + k[t] + w[t];
			const std::uint32_t t2 = (Rotr (a, 2) ^ Rotr (a, 13) ^ Rotr (a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
			h = g;
			g = f;
			f = e;
			e = d + t1;
			d = c;
			c = b;
			b = a;
			a = t1 + t2;
		}
		m_state[0] += a;
		m_state[1] += b;
		m_state[2] += c;
		m_state[3] += d;
		m_state[4] += e;
		m_state[5] += f;
		m_state[6] += g;
		m_state[7] += h;
	}

	std::array<std::uint32_t, 8> m_state = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
	                                        0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
	std::array<unsigned char, 64> m_block {};
	std::size_t                   m_used = 0;
	std::size_t                   m_length = 0;
};

inline std::string Sha256Hex (std::string_view bytes)
{
	Sha256 h;
	h.Update (bytes);
	return h.Hex ();
}

} // namespace test_sha256
