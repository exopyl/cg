#pragma once

// Compression deflate (RFC 1951), sans en-tete : ce que contient une entree de methode 8 d'une archive ZIP.
//
// Autonome : la cible WebAssembly n'a pas zlib (ENABLE_ZLIB). Les octets arrivent par morceaux ; la memoire de travail
// ne depend pas de leur nombre. La sortie ne depend que des octets : ni du decoupage en morceaux, ni de la plateforme
// (aucun calcul flottant, aucun ordre laisse a la bibliotheque standard).

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

class Deflate
{
public:
	// La sortie s'ajoute a `out`, qui doit rester en vie.
	explicit Deflate (std::string &out);

	void Write (const void *data, std::size_t size);

	// Ecrit ce qui reste et le bloc final. Rien ne peut plus etre ecrit ensuite.
	void Finish ();

private:
	static constexpr std::size_t kLitLen = 286, kDist = 30;

	void Compress (bool finishing);
	void Slide ();
	void Insert (std::size_t at);
	void Match (std::size_t length, std::size_t distance);
	void Literal (unsigned char value);
	void FlushBlock (bool last);
	void Bits (std::uint32_t value, unsigned count);

	std::string &m_out;
	std::uint64_t m_bits = 0;
	unsigned      m_bitCount = 0;

	std::vector<unsigned char> m_window;            // octets deja vus, puis a venir
	std::size_t                m_at = 0;            // position courante dans m_window
	std::size_t                m_end = 0;           // fin des octets recus
	std::vector<std::int32_t>  m_head, m_previous;  // chaines des positions de meme empreinte

	// Position precedente, dont le codage attend de savoir si la suivante fait mieux.
	bool        m_pending = false;
	std::size_t m_pendingLength = 0, m_pendingDistance = 0;

	std::vector<std::uint32_t> m_symbols;           // (longueur - 3) << 16 | distance ; ou octet, distance nulle
	std::size_t                m_blockSize = 0;     // octets que codent m_symbols
	std::array<std::uint32_t, kLitLen> m_litLenCount {};
	std::array<std::uint32_t, kDist>   m_distCount {};
};
