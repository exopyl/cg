#include "deflate.h"

#include <algorithm>
#include <cstring>
#include <utility>

namespace
{

constexpr std::size_t kReach = 32768;           // distance maximale
constexpr std::size_t kWindow = 8 * kReach;
constexpr std::size_t kHashSize = 1 << 15;
constexpr std::size_t kLeastMatch = 3, kMostMatch = 258;
constexpr std::size_t kLookahead = kMostMatch + kLeastMatch + 1;
constexpr std::size_t kBlockSymbols = 32768;
constexpr std::size_t kMostStored = 65535;      // octets d'un bloc non compresse

// Effort de la recherche : positions essayees, longueur qui suffit, longueur qui dispense d'essayer la position suivante.
constexpr int         kChain = 32;
constexpr std::size_t kNice = 128, kLazy = 32;
constexpr std::size_t kFarForThree = 4096;      // au-dela, trois octets coutent moins en clair

struct Range { std::uint16_t base; std::uint8_t extra; };

constexpr Range kLengths[29] = {
	{3, 0}, {4, 0}, {5, 0}, {6, 0}, {7, 0}, {8, 0}, {9, 0}, {10, 0}, {11, 1}, {13, 1}, {15, 1}, {17, 1}, {19, 2}, {23, 2}, {27, 2},
	{31, 2}, {35, 3}, {43, 3}, {51, 3}, {59, 3}, {67, 4}, {83, 4}, {99, 4}, {115, 4}, {131, 5}, {163, 5}, {195, 5}, {227, 5}, {258, 0}};
constexpr Range kDistances[30] = {
	{1, 0}, {2, 0}, {3, 0}, {4, 0}, {5, 1}, {7, 1}, {9, 2}, {13, 2}, {17, 3}, {25, 3}, {33, 4}, {49, 4}, {65, 5}, {97, 5}, {129, 6},
	{193, 6}, {257, 7}, {385, 7}, {513, 8}, {769, 8}, {1025, 9}, {1537, 9}, {2049, 10}, {3073, 10}, {4097, 11}, {6145, 11}, {8193, 12},
	{12289, 12}, {16385, 13}, {24577, 13}};
constexpr unsigned char kCodeLengthOrder[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};

// Rang de `value` dans `table`, croissante.
template <std::size_t N>
std::size_t RangeOf (const Range (&table)[N], std::size_t value)
{
	return static_cast<std::size_t> (std::upper_bound (table, table + N, value, [] (std::size_t v, const Range &r) { return v < r.base; }) - table) - 1;
}

struct Code { std::uint16_t bits = 0; std::uint8_t length = 0; };

// Longueurs d'un code de Huffman complet, de `limit` bits au plus. Deux symboles au moins en recoivent une : certains
// lecteurs refusent un code d'un seul.
std::vector<Code> HuffmanOf (const std::uint32_t *counts, std::size_t n, unsigned limit)
{
	std::vector<std::pair<std::uint32_t, std::uint32_t>> leaves;   // (compte, symbole), du plus rare au plus frequent
	for (std::size_t s = 0; s < n; ++s)
		if (counts[s] > 0)
			leaves.emplace_back (counts[s], static_cast<std::uint32_t> (s));
	for (std::uint32_t s = 0; leaves.size () < 2; ++s)
		if (counts[s] == 0)
			leaves.emplace_back (1u, s);
	std::sort (leaves.begin (), leaves.end ());

	// Arbre par deux files : les feuilles, et les noeuds, crees par poids croissant.
	const std::size_t m = leaves.size ();
	std::vector<std::uint64_t> weight (m - 1);
	std::vector<std::size_t>   parent (2 * m - 1);
	std::size_t leaf = 0, node = 0;
	for (std::size_t made = 0; made + 1 < m; ++made)
	{
		std::uint64_t sum = 0;
		for (int k = 0; k < 2; ++k)
			if (leaf < m && (node >= made || leaves[leaf].first <= weight[node]))
			{
				sum += leaves[leaf].first;
				parent[leaf++] = made;
			}
			else
			{
				sum += weight[node];
				parent[m + node++] = made;
			}
		weight[made] = sum;
	}
	std::vector<unsigned> depth (m - 1);
	std::vector<std::uint32_t> perLength (std::max<std::size_t> (m, limit) + 1);
	for (std::size_t i = m - 1; i-- > 0;)
		depth[i] = i + 2 == m ? 0 : depth[parent[m + i]] + 1;
	for (std::size_t i = 0; i < m; ++i)
		++perLength[depth[parent[i]] + 1];

	// Codes trop longs ramenes a `limit`, puis somme de Kraft retablie en allongeant les plus longs des autres.
	for (std::size_t l = limit + 1; l < perLength.size (); ++l)
		perLength[limit] += std::exchange (perLength[l], 0);
	std::uint32_t total = 0;
	for (unsigned l = 1; l <= limit; ++l)
		total += perLength[l] << (limit - l);
	for (; total > 1u << limit; --total)
	{
		--perLength[limit];
		unsigned l = limit - 1;
		while (perLength[l] == 0)
			--l;
		--perLength[l];
		perLength[l + 1] += 2;
	}

	std::vector<Code> codes (n);
	std::size_t rarest = 0;
	for (unsigned l = limit; l > 0; --l)
		for (std::uint32_t k = 0; k < perLength[l]; ++k)
			codes[leaves[rarest++].second].length = static_cast<std::uint8_t> (l);

	// Codes canoniques, bits renverses : le flux commence par le bit de poids fort d'un code.
	std::vector<std::uint32_t> next (limit + 2);
	for (unsigned l = 1; l <= limit; ++l)
		next[l + 1] = (next[l] + perLength[l]) << 1;
	for (Code &c : codes)
	{
		if (c.length == 0)
			continue;
		const std::uint32_t code = next[c.length]++;
		for (unsigned b = 0; b < c.length; ++b)
			c.bits = static_cast<std::uint16_t> (c.bits | ((code >> b) & 1u) << (c.length - 1u - b));
	}
	return codes;
}

struct FixedCodes { std::vector<Code> litLen, dist; };

const FixedCodes &Fixed ()
{
	static const FixedCodes fixed = [] {
		const auto reversed = [] (unsigned code, unsigned length) {
			Code c;
			c.length = static_cast<std::uint8_t> (length);
			for (unsigned b = 0; b < length; ++b)
				c.bits = static_cast<std::uint16_t> (c.bits | ((code >> b) & 1u) << (length - 1u - b));
			return c;
		};
		FixedCodes f;
		for (unsigned s = 0; s < 286; ++s)
			f.litLen.push_back (s < 144 ? reversed (0x30 + s, 8) : s < 256 ? reversed (0x190 + s - 144, 9) : s < 280 ? reversed (s - 256, 7) : reversed (0xC0 + s - 280, 8));
		for (unsigned s = 0; s < 30; ++s)
			f.dist.push_back (reversed (s, 5));
		return f;
	}();
	return fixed;
}

// Un symbole du code des longueurs, et ses bits supplementaires.
struct LengthSymbol { std::uint8_t symbol, extra, extraBits; };

std::vector<LengthSymbol> RunsOf (const std::vector<std::uint8_t> &lengths)
{
	std::vector<LengthSymbol> runs;
	for (std::size_t i = 0; i < lengths.size ();)
	{
		std::size_t run = 1;
		while (i + run < lengths.size () && lengths[i + run] == lengths[i])
			++run;
		i += run;
		const std::uint8_t length = lengths[i - 1];
		const auto push = [&runs] (int symbol, std::size_t extra, int bits) {
			runs.push_back ({static_cast<std::uint8_t> (symbol), static_cast<std::uint8_t> (extra), static_cast<std::uint8_t> (bits)});
		};
		if (length == 0)
			for (; run >= 3; run -= std::min<std::size_t> (run, 138))
				run >= 11 ? push (18, std::min<std::size_t> (run, 138) - 11, 7) : push (17, run - 3, 3);
		else
		{
			push (length, 0, 0);
			for (--run; run >= 3; run -= std::min<std::size_t> (run, 6))
				push (16, std::min<std::size_t> (run, 6) - 3, 2);
		}
		for (; run > 0; --run)
			push (length, 0, 0);
	}
	return runs;
}

std::uint32_t HashOf (const unsigned char *p)
{
	return ((p[0] | std::uint32_t {p[1]} << 8 | std::uint32_t {p[2]} << 16) * 2654435761u) >> 17;
}

} // namespace

Deflate::Deflate (std::string &out)
	: m_out (out), m_window (kWindow), m_head (kHashSize, -1), m_previous (kReach, -1)
{
	m_symbols.reserve (kBlockSymbols);
}

void Deflate::Write (const void *data, std::size_t size)
{
	const unsigned char *from = static_cast<const unsigned char *> (data);
	while (size > 0)
	{
		if (m_end == m_window.size ())
		{
			Compress (false);
			Slide ();
		}
		const std::size_t taken = std::min (size, m_window.size () - m_end);
		std::memcpy (m_window.data () + m_end, from, taken);
		m_end += taken;
		from += taken;
		size -= taken;
	}
}

void Deflate::Finish ()
{
	Compress (true);
	FlushBlock (true);
	if (m_bitCount > 0)
		Bits (0, 8 - m_bitCount);
}

// Fait de la place, sans perdre ni ce qu'une distance atteint, ni le bloc en cours s'il peut encore etre ecrit tel quel.
void Deflate::Slide ()
{
	std::size_t keep = m_at > kReach ? m_at - 1 - kReach : 0;
	if (m_blockSize <= kMostStored)
		keep = std::min (keep, m_at - (m_pending ? 1 : 0) - m_blockSize);
	const std::size_t shift = keep / kReach * kReach;
	std::memmove (m_window.data (), m_window.data () + shift, m_end - shift);
	m_at -= shift;
	m_end -= shift;
	for (std::vector<std::int32_t> *chain : {&m_head, &m_previous})
		for (std::int32_t &p : *chain)
			p = p >= static_cast<std::int32_t> (shift) ? p - static_cast<std::int32_t> (shift) : -1;
}

void Deflate::Insert (std::size_t at)
{
	if (at + kLeastMatch > m_end)
		return;
	std::int32_t &head = m_head[HashOf (m_window.data () + at)];
	m_previous[at % kReach] = head;
	head = static_cast<std::int32_t> (at);
}

// Code les octets recus. Tant que d'autres peuvent venir, il en reste assez pour que leur arrivee ne change aucun choix.
void Deflate::Compress (bool finishing)
{
	const unsigned char *const w = m_window.data ();
	while (m_at < m_end && (finishing || m_end - m_at >= kLookahead))
	{
		std::size_t length = 0, distance = 0;
		Insert (m_at);
		const std::size_t most = std::min (m_end - m_at, kMostMatch);
		if (most >= kLeastMatch && !(m_pending && m_pendingLength >= kLazy))
		{
			std::size_t best = kLeastMatch - 1;
			std::int32_t last = static_cast<std::int32_t> (m_at), c = m_previous[m_at % kReach];
			for (int tried = 0; tried < kChain && c >= 0 && c < last && m_at - static_cast<std::size_t> (c) <= kReach; ++tried)
			{
				const unsigned char *const p = w + c, *const q = w + m_at;
				if (p[best] == q[best] && p[0] == q[0])
				{
					std::size_t l = 1;
					while (l < most && p[l] == q[l])
						++l;
					if (l > best && !(l == kLeastMatch && m_at - static_cast<std::size_t> (c) > kFarForThree))
					{
						best = length = l;
						distance = m_at - static_cast<std::size_t> (c);
						if (l >= kNice || l == most)
							break;
					}
				}
				last = c;
				c = m_previous[static_cast<std::size_t> (c) % kReach];
			}
		}
		if (m_pending && m_pendingLength >= kLeastMatch && m_pendingLength >= length)
		{
			const std::size_t past = m_at - 1 + m_pendingLength;
			while (++m_at < past)
				Insert (m_at);
			m_pending = false;
			Match (m_pendingLength, m_pendingDistance);
			continue;
		}
		if (m_pending)
			Literal (w[m_at - 1]);
		m_pending = true;
		m_pendingLength = length;
		m_pendingDistance = distance;
		++m_at;
	}
	if (finishing && m_pending)
	{
		m_pending = false;
		Literal (w[m_at - 1]);
	}
}

void Deflate::Literal (unsigned char value)
{
	m_symbols.push_back (static_cast<std::uint32_t> (value) << 16);
	++m_litLenCount[value];
	++m_blockSize;
	if (m_symbols.size () == kBlockSymbols)
		FlushBlock (false);
}

void Deflate::Match (std::size_t length, std::size_t distance)
{
	m_symbols.push_back (static_cast<std::uint32_t> ((length - kLeastMatch) << 16 | distance));
	++m_litLenCount[257 + RangeOf (kLengths, length)];
	++m_distCount[RangeOf (kDistances, distance)];
	m_blockSize += length;
	if (m_symbols.size () == kBlockSymbols)
		FlushBlock (false);
}

void Deflate::Bits (std::uint32_t value, unsigned count)
{
	m_bits |= std::uint64_t {value} << m_bitCount;
	m_bitCount += count;
	for (; m_bitCount >= 8; m_bitCount -= 8, m_bits >>= 8)
		m_out += static_cast<char> (m_bits & 0xFF);
}

// Le bloc finit a m_at.
void Deflate::FlushBlock (bool last)
{
	++m_litLenCount[256];
	const std::vector<Code> litLen = HuffmanOf (m_litLenCount.data (), kLitLen, 15), dist = HuffmanOf (m_distCount.data (), kDist, 15);
	std::size_t litLenUsed = kLitLen, distUsed = kDist;
	while (litLen[litLenUsed - 1].length == 0)
		--litLenUsed;
	while (dist[distUsed - 1].length == 0)
		--distUsed;
	std::vector<std::uint8_t> lengths;
	for (std::size_t s = 0; s < litLenUsed; ++s)
		lengths.push_back (litLen[s].length);
	for (std::size_t s = 0; s < distUsed; ++s)
		lengths.push_back (dist[s].length);
	const std::vector<LengthSymbol> runs = RunsOf (lengths);
	std::uint32_t runCount[19] = {};
	for (const LengthSymbol &r : runs)
		++runCount[r.symbol];
	const std::vector<Code> runCode = HuffmanOf (runCount, 19, 7);
	std::size_t runUsed = 19;
	while (runCode[kCodeLengthOrder[runUsed - 1]].length == 0)
		--runUsed;

	// Le plus court des trois codages du bloc.
	std::uint64_t dynamicBits = 5 + 5 + 4 + 3 * runUsed, fixedBits = 0;
	for (const LengthSymbol &r : runs)
		dynamicBits += runCode[r.symbol].length + r.extraBits;
	for (std::size_t s = 0; s < kLitLen; ++s)
	{
		dynamicBits += std::uint64_t {m_litLenCount[s]} * litLen[s].length;
		fixedBits += std::uint64_t {m_litLenCount[s]} * Fixed ().litLen[s].length;
	}
	for (std::size_t s = 0; s < kDist; ++s)
	{
		dynamicBits += std::uint64_t {m_distCount[s]} * dist[s].length;
		fixedBits += std::uint64_t {m_distCount[s]} * Fixed ().dist[s].length;
	}
	std::uint64_t extraBits = 0;
	for (const std::uint32_t symbol : m_symbols)
		if (const std::size_t distance = symbol & 0xFFFF)
			extraBits += kLengths[RangeOf (kLengths, (symbol >> 16) + kLeastMatch)].extra + kDistances[RangeOf (kDistances, distance)].extra;
	const std::uint64_t coded = std::min (dynamicBits, fixedBits) + extraBits;

	if (m_blockSize <= kMostStored && 8 * std::uint64_t {m_blockSize} + 32 + 7 < coded)
	{
		Bits (last ? 1 : 0, 3);
		if (m_bitCount > 0)
			Bits (0, 8 - m_bitCount);
		const auto size = static_cast<std::uint32_t> (m_blockSize);
		Bits (size, 16);
		Bits (~size & 0xFFFF, 16);
		m_out.append (reinterpret_cast<const char *> (m_window.data ()) + (m_at - m_blockSize), m_blockSize);
	}
	else
	{
		const bool fixed = fixedBits <= dynamicBits;
		Bits ((last ? 1 : 0) | (fixed ? 2 : 4), 3);
		if (!fixed)
		{
			Bits (static_cast<std::uint32_t> (litLenUsed - 257), 5);
			Bits (static_cast<std::uint32_t> (distUsed - 1), 5);
			Bits (static_cast<std::uint32_t> (runUsed - 4), 4);
			for (std::size_t i = 0; i < runUsed; ++i)
				Bits (runCode[kCodeLengthOrder[i]].length, 3);
			for (const LengthSymbol &r : runs)
			{
				Bits (runCode[r.symbol].bits, runCode[r.symbol].length);
				Bits (r.extra, r.extraBits);
			}
		}
		const std::vector<Code> &l = fixed ? Fixed ().litLen : litLen, &d = fixed ? Fixed ().dist : dist;
		for (const std::uint32_t symbol : m_symbols)
		{
			const std::size_t distance = symbol & 0xFFFF, value = symbol >> 16;
			if (distance == 0)
			{
				Bits (l[value].bits, l[value].length);
				continue;
			}
			const std::size_t length = value + kLeastMatch, a = RangeOf (kLengths, length), b = RangeOf (kDistances, distance);
			Bits (l[257 + a].bits, l[257 + a].length);
			Bits (static_cast<std::uint32_t> (length - kLengths[a].base), kLengths[a].extra);
			Bits (d[b].bits, d[b].length);
			Bits (static_cast<std::uint32_t> (distance - kDistances[b].base), kDistances[b].extra);
		}
		Bits (l[256].bits, l[256].length);
	}
	m_symbols.clear ();
	m_blockSize = 0;
	m_litLenCount.fill (0);
	m_distCount.fill (0);
}
