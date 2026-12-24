#include "max_file.h"

#include <algorithm>
#include <cstring>
#include <fstream>

namespace cgmax {

// ---------- Lecture bornee ----------------------------------------------------

static bool rd16 (const std::vector<uint8_t>& b, size_t off, uint16_t& v)
{
	if (off > b.size () || b.size () - off < 2)
		return false;
	v = (uint16_t)(b[off] | (b[off + 1] << 8));
	return true;
}

bool rd32 (const uint8_t* p, size_t size, size_t off, uint32_t& v)
{
	if (off > size || size - off < 4)
		return false;
	v = (uint32_t)p[off] | ((uint32_t)p[off + 1] << 8) | ((uint32_t)p[off + 2] << 16) | ((uint32_t)p[off + 3] << 24);
	return true;
}

static bool rd32 (const std::vector<uint8_t>& b, size_t off, uint32_t& v)
{
	return rd32 (b.data (), b.size (), off, v);
}

static bool rd64 (const uint8_t* p, size_t size, size_t off, uint64_t& v)
{
	uint32_t lo, hi;
	if (!rd32 (p, size, off, lo) || !rd32 (p, size, off + 4, hi))
		return false;
	v = ((uint64_t)hi << 32) | lo;
	return true;
}

float asFloat (uint32_t u)
{
	float f;
	std::memcpy (&f, &u, 4);
	return f;
}

// ---------- Compound File Binary ----------------------------------------------

namespace {

class CompoundFile
{
public:
	bool open (const char* filename, std::string& err)
	{
		std::ifstream in (filename, std::ios::binary);
		if (!in)
		{
			err = "cannot open file";
			return false;
		}
		in.seekg (0, std::ios::end);
		const std::streamoff length = in.tellg ();
		in.seekg (0, std::ios::beg);
		if (length > 0)
		{
			data_.resize ((size_t)length);
			in.read (reinterpret_cast<char*> (data_.data ()), length);
			data_.resize ((size_t)in.gcount ());
		}

		static const uint8_t kSig[8] = { 0xD0, 0xCF, 0x11, 0xE0, 0xA1, 0xB1, 0x1A, 0xE1 };
		if (data_.size () < 512 || std::memcmp (data_.data (), kSig, 8) != 0)
		{
			err = "not a Compound File (OLE2) container";
			return false;
		}
		uint16_t sshift, mshift;
		rd16 (data_, 0x1E, sshift);
		rd16 (data_, 0x20, mshift);
		if ((sshift != 9 && sshift != 12) || mshift != 6)
		{
			err = "unsupported sector size";
			return false;
		}
		ssz_ = (size_t)1 << sshift;
		mssz_ = (size_t)1 << mshift;

		uint32_t nFat, firstDir, cutoff, firstMiniFat, nMiniFat, firstDifat, nDifat;
		rd32 (data_, 0x2C, nFat);
		rd32 (data_, 0x30, firstDir);
		rd32 (data_, 0x38, cutoff);
		rd32 (data_, 0x3C, firstMiniFat);
		rd32 (data_, 0x40, nMiniFat);
		rd32 (data_, 0x44, firstDifat);
		rd32 (data_, 0x48, nDifat);
		cutoff_ = cutoff;

		// DIFAT : 109 entrees dans l'en-tete, puis une chaine de secteurs.
		std::vector<uint32_t> fatSectors;
		for (size_t i = 0; i < 109; ++i)
		{
			uint32_t s;
			rd32 (data_, 0x4C + 4 * i, s);
			if (s < kMaxRegSect)
				fatSectors.push_back (s);
		}
		uint32_t s = firstDifat;
		for (uint32_t k = 0; k < nDifat && k < sectorCount () && s < kMaxRegSect; ++k)
		{
			const size_t base = offsetOf (s);
			const size_t perSector = ssz_ / 4;
			for (size_t i = 0; i + 1 < perSector; ++i)
			{
				uint32_t v;
				if (!rd32 (data_, base + 4 * i, v))
				{
					err = "truncated DIFAT";
					return false;
				}
				if (v < kMaxRegSect)
					fatSectors.push_back (v);
			}
			if (!rd32 (data_, base + ssz_ - 4, s))
			{
				err = "truncated DIFAT";
				return false;
			}
		}
		// Une FAT n'a pas plus de secteurs que le fichier : au-dela, la DIFAT boucle.
		const size_t maxFat = std::min ((size_t)nFat, sectorCount ());
		if (fatSectors.size () > maxFat)
			fatSectors.resize (maxFat);

		for (uint32_t fs : fatSectors)
		{
			const size_t base = offsetOf (fs);
			for (size_t i = 0; i < ssz_ / 4; ++i)
			{
				uint32_t v;
				if (!rd32 (data_, base + 4 * i, v))
				{
					err = "truncated FAT";
					return false;
				}
				fat_.push_back (v);
			}
		}

		std::vector<uint8_t> dir;
		if (!chain (fat_, firstDir, dir, err))
			return false;
		for (size_t off = 0; off + 128 <= dir.size (); off += 128)
		{
			Entry e;
			uint16_t nameLen;
			rd16 (dir, off + 0x40, nameLen);
			for (size_t i = 0; i + 2 < nameLen && i < 64; i += 2)
				e.name.push_back ((char16_t)(dir[off + i] | (dir[off + i + 1] << 8)));
			e.type = dir[off + 0x42];
			rd32 (dir, off + 0x44, e.left);
			rd32 (dir, off + 0x48, e.right);
			rd32 (dir, off + 0x4C, e.child);
			rd32 (dir, off + 0x74, e.start);
			uint64_t size;
			rd64 (dir.data (), dir.size (), off + 0x78, size);
			e.size = ssz_ == 512 ? (size & 0xFFFFFFFFu) : size;
			entries_.push_back (e);
		}
		if (entries_.empty () || entries_[0].type != 5)
		{
			err = "missing root entry";
			return false;
		}

		if (nMiniFat > 0)
		{
			std::vector<uint8_t> mf;
			if (!chain (fat_, firstMiniFat, mf, err))
				return false;
			miniFat_.resize (mf.size () / 4);
			for (size_t i = 0; i < miniFat_.size (); ++i)
				rd32 (mf, 4 * i, miniFat_[i]);
		}
		if (entries_[0].size > 0)
		{
			if (!chain (fat_, entries_[0].start, miniStream_, err))
				return false;
			if (miniStream_.size () > entries_[0].size)
				miniStream_.resize ((size_t)entries_[0].size);
		}
		return true;
	}

	bool has (const char* name) const
	{
		const Entry* e = findChild (entries_[0].child, name);
		return e && e->type == 2;
	}

	// Flux de premier niveau, par nom (ASCII).
	bool read (const char* name, std::vector<uint8_t>& out, std::string& err) const
	{
		const Entry* e = findChild (entries_[0].child, name);
		if (!e || e->type != 2)
		{
			err = std::string ("missing stream ") + name;
			return false;
		}
		bool ok;
		if (e->size < cutoff_)
			ok = miniChain (e->start, out, err);
		else
			ok = chain (fat_, e->start, out, err);
		if (!ok)
			return false;
		if (out.size () < e->size)
		{
			err = std::string ("truncated stream ") + name;
			return false;
		}
		out.resize ((size_t)e->size);
		return true;
	}

private:
	static constexpr uint32_t kMaxRegSect = 0xFFFFFFFAu;
	static constexpr uint32_t kNone       = 0xFFFFFFFFu;

	struct Entry
	{
		std::u16string name;
		uint8_t type = 0;
		uint32_t left = kNone, right = kNone, child = kNone, start = 0;
		uint64_t size = 0;
	};

	// Secteurs du fichier, un dernier secteur incomplet compris.
	size_t sectorCount () const { return data_.size () / ssz_ + 1; }

	size_t offsetOf (uint32_t sector) const
	{
		return ((size_t)sector + 1) * ssz_;
	}

	bool chain (const std::vector<uint32_t>& fat, uint32_t s, std::vector<uint8_t>& out, std::string& err) const
	{
		out.clear ();
		size_t guard = 0;
		while (s < kMaxRegSect)
		{
			const size_t off = offsetOf (s);
			if (s >= fat.size () || off > data_.size () || ++guard > sectorCount ())
			{
				err = "corrupt sector chain";
				return false;
			}
			const size_t n = std::min (ssz_, data_.size () - off);
			out.insert (out.end (), data_.begin () + off, data_.begin () + off + n);
			s = fat[s];
		}
		return true;
	}

	bool miniChain (uint32_t s, std::vector<uint8_t>& out, std::string& err) const
	{
		out.clear ();
		size_t guard = 0;
		while (s < kMaxRegSect)
		{
			const size_t off = (size_t)s * mssz_;
			if (s >= miniFat_.size () || off + mssz_ > miniStream_.size () || ++guard > miniFat_.size ())
			{
				err = "corrupt mini sector chain";
				return false;
			}
			out.insert (out.end (), miniStream_.begin () + off, miniStream_.begin () + off + mssz_);
			s = miniFat_[s];
		}
		return true;
	}

	// Parcours de l'arbre rouge-noir des freres (gauche / droite), chaque entree
	// visitee au plus une fois : un arbre corrompu peut boucler.
	const Entry* findChild (uint32_t root, const char* name) const
	{
		std::vector<uint32_t> stack { root };
		std::vector<char> seen (entries_.size (), 0);
		while (!stack.empty ())
		{
			const uint32_t idx = stack.back ();
			stack.pop_back ();
			if (idx >= entries_.size () || seen[idx])
				continue;
			seen[idx] = 1;
			const Entry& e = entries_[idx];
			bool same = e.name.size () == std::strlen (name);
			for (size_t i = 0; same && i < e.name.size (); ++i)
				same = e.name[i] == (char16_t)(unsigned char)name[i];
			if (same)
				return &e;
			stack.push_back (e.right);
			stack.push_back (e.left);
		}
		return nullptr;
	}

	std::vector<uint8_t> data_;
	size_t ssz_ = 512, mssz_ = 64;
	uint32_t cutoff_ = 4096;
	std::vector<uint32_t> fat_, miniFat_;
	std::vector<uint8_t> miniStream_;
	std::vector<Entry> entries_;
};

} // namespace

// ---------- Blocs ---------------------------------------------------------------
bool Chunk::f32 (size_t off, size_t n, float* v) const
{
	if (off > size || (size - off) / 4 < n)
		return false;
	for (size_t i = 0; i < n; ++i)
	{
		uint32_t u = 0;
		u32 (off + 4 * i, u);
		v[i] = asFloat (u);
	}
	return true;
}

static bool parseChunks (const uint8_t* p, size_t size, std::vector<Chunk>& out, int depth)
{
	if (depth > 64)
		return false;
	size_t off = 0;
	while (off < size)
	{
		if (size - off < 6)
			return false;
		Chunk c;
		c.id = (uint16_t)(p[off] | (p[off + 1] << 8));
		uint32_t sz32;
		rd32 (p, size, off + 2, sz32);
		uint64_t sz;
		size_t hdr = 6;
		if (sz32 == 0)
		{
			if (!rd64 (p, size, off + 6, sz))
				return false;
			hdr = 14;
			c.container = (sz >> 63) != 0;
			sz &= ~(1ull << 63);
		}
		else
		{
			c.container = (sz32 & 0x80000000u) != 0;
			sz = sz32 & 0x7FFFFFFFu;
		}
		if (sz < hdr || sz > size - off)
			return false;
		if (c.container)
		{
			if (!parseChunks (p + off + hdr, (size_t)sz - hdr, c.children, depth + 1))
				return false;
		}
		else
		{
			c.data = p + off + hdr;
			c.size = (size_t)sz - hdr;
		}
		out.push_back (std::move (c));
		off += (size_t)sz;
	}
	return true;
}

std::string utf16ToUtf8 (const Chunk* c)
{
	std::string s;
	if (!c || c->container)
		return s;
	for (size_t i = 0; i + 1 < c->size; i += 2)
	{
		uint32_t u = c->data[i] | (c->data[i + 1] << 8);
		if (u == 0)
			break;
		if (u >= 0xD800 && u < 0xDC00 && i + 3 < c->size)
		{
			const uint32_t lo = c->data[i + 2] | (c->data[i + 3] << 8);
			if (lo >= 0xDC00 && lo < 0xE000)
			{
				u = 0x10000 + ((u - 0xD800) << 10) + (lo - 0xDC00);
				i += 2;
			}
		}
		if (u < 0x80)
			s += (char)u;
		else if (u < 0x800)
		{
			s += (char)(0xC0 | (u >> 6));
			s += (char)(0x80 | (u & 0x3F));
		}
		else if (u < 0x10000)
		{
			s += (char)(0xE0 | (u >> 12));
			s += (char)(0x80 | ((u >> 6) & 0x3F));
			s += (char)(0x80 | (u & 0x3F));
		}
		else
		{
			s += (char)(0xF0 | (u >> 18));
			s += (char)(0x80 | ((u >> 12) & 0x3F));
			s += (char)(0x80 | ((u >> 6) & 0x3F));
			s += (char)(0x80 | (u & 0x3F));
		}
	}
	return s;
}
// Liste de references 0x2034 : index d'objet par emplacement (-1 = vide).
std::vector<int32_t> refList (const Chunk& o)
{
	std::vector<int32_t> r;
	if (const Chunk* c = o.find (0x2034))
		for (size_t off = 0; off + 4 <= c->size; off += 4)
		{
			uint32_t v;
			c->u32 (off, v);
			r.push_back ((int32_t)v);
		}
	return r;
}

// Liste de references creuse 0x2035 : [nb emplacements, (emplacement, index)...].
std::map<uint32_t, int32_t> refMap (const Chunk& o)
{
	std::map<uint32_t, int32_t> r;
	if (const Chunk* c = o.find (0x2035))
		for (size_t off = 4; off + 8 <= c->size; off += 8)
		{
			uint32_t slot, idx;
			c->u32 (off, slot);
			c->u32 (off + 4, idx);
			r[slot] = (int32_t)idx;
		}
	return r;
}

bool loadScene (const char* filename, Scene& scene, std::string& err)
{
	CompoundFile cf;
	if (!cf.open (filename, err))
		return false;

	const char* directory = "ClassDirectory3";
	uint16_t rootId = 0x2023;
	scene.release = Release::modern;
	if (!cf.has (directory))
	{
		if (cf.has ("ClassDirectory2"))
		{
			directory = "ClassDirectory2";
			rootId = 0x2003;
			scene.release = Release::r2;
		}
		else if (cf.has ("ClassDirectory"))
		{
			directory = "ClassDirectory";
			rootId = 0x2001;
			scene.release = Release::r1;
		}
	}

	std::vector<uint8_t> dir;
	if (!cf.read (directory, dir, err))
		return false;
	std::vector<Chunk> entries;
	if (!parseChunks (dir.data (), dir.size (), entries, 0))
	{
		err = std::string ("corrupt ") + directory;
		return false;
	}
	for (const Chunk& e : entries)
	{
		ClassKey k;
		const Chunk* hdr = e.find (0x2060);
		uint32_t dll;
		if (!hdr || !hdr->u32 (0, dll) || !hdr->u32 (4, k.a) || !hdr->u32 (8, k.b) || !hdr->u32 (12, k.super))
		{
			err = "corrupt class entry";
			return false;
		}
		k.name = utf16ToUtf8 (e.find (0x2042));
		scene.classes.push_back (k);
	}

	if (!cf.read ("Scene", scene.stream, err))
		return false;
	std::vector<Chunk> top;
	if (!parseChunks (scene.stream.data (), scene.stream.size (), top, 0) || top.size () != 1
	    || top[0].id != rootId || !top[0].container)
	{
		// Certaines versions compressent le flux Scene : non gere.
		err = "unsupported or compressed Scene stream";
		return false;
	}
	scene.objects = std::move (top[0].children);
	return true;
}

} // namespace cgmax
