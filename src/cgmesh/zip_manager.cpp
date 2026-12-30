#include "zip_manager.h"

#include <cstdio>
#include <stdexcept>
#include <utility>

#include "deflate.h"

namespace {

// Table CRC-32 construite une fois. Le calcul bit a bit sur plusieurs Mo serait
// inutilement lent.
const unsigned int* crcTable ()
{
	static unsigned int table[256];
	static bool built = false;
	if (!built)
	{
		for (unsigned int n = 0; n < 256; ++n)
		{
			unsigned int c = n;
			for (int k = 0; k < 8; ++k)
				c = (c & 1u) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
			table[n] = c;
		}
		built = true;
	}
	return table;
}

// Ecriture petit-boutiste explicite : le format ZIP l'impose, et s'appuyer sur
// l'endianness de la machine casserait sur une cible big-endian.
void put16 (std::string& out, unsigned int v)
{
	out += (char)(v & 0xFF);
	out += (char)((v >> 8) & 0xFF);
}

void put32 (std::string& out, unsigned int v)
{
	out += (char)(v & 0xFF);
	out += (char)((v >> 8) & 0xFF);
	out += (char)((v >> 16) & 0xFF);
	out += (char)((v >> 24) & 0xFF);
}

} // namespace

namespace {

unsigned int crcUpdate (unsigned int c, const void *data, size_t size)
{
	const unsigned int* t = crcTable();
	const unsigned char* p = (const unsigned char*)data;
	for (size_t i = 0; i < size; ++i)
		c = t[(c ^ p[i]) & 0xFF] ^ (c >> 8);
	return c;
}

void patch32 (std::string& out, size_t at, unsigned int v)
{
	for (int k = 0; k < 4; ++k)
		out[at + k] = (char)((v >> (8 * k)) & 0xFF);
}

// Date/heure MS-DOS figees au 1980-01-01 00:00 : sortie deterministe.
const unsigned int kDosTime = 0x0000;
const unsigned int kDosDate = 0x0021;
const unsigned int kStored = 0, kDeflated = 8;
const size_t kLocalCrc = 14;   // rang du CRC, puis des deux tailles, dans un en-tete local

} // namespace

unsigned int ZipManager::Crc32 (const void *data, size_t size)
{
	return crcUpdate (0xFFFFFFFFu, data, size) ^ 0xFFFFFFFFu;
}

ZipManager::Writer::Writer (std::uint64_t limit) : m_limit (limit) {}
ZipManager::Writer::~Writer () = default;

void ZipManager::Writer::Check (std::uint64_t size) const
{
	if (size > m_limit)
		throw TooLarge ("archive ZIP : plus de " + std::to_string (m_limit) + " octets, il faudrait Zip64");
}

void ZipManager::Writer::Open (const std::string& name, unsigned int method)
{
	if (m_deflate)
		throw std::logic_error ("archive ZIP : entree precedente non fermee");
	if (name.size() > 0xFFFF || m_entries.size() == 0xFFFF)
		throw TooLarge ("archive ZIP : nom trop long, ou plus de 65535 entrees");
	Check (m_out.size());
	Record e;
	e.name   = name;
	e.method = method;
	e.offset = (unsigned int)m_out.size();
	e.crc    = 0xFFFFFFFFu;
	m_entries.push_back (e);

	put32 (m_out, 0x04034b50u);               // signature en-tete local
	put16 (m_out, 20);                        // version requise (2.0)
	put16 (m_out, 0);                         // aucun drapeau
	put16 (m_out, method);
	put16 (m_out, kDosTime);
	put16 (m_out, kDosDate);
	put32 (m_out, 0);                         // CRC et tailles : ecrits par Close
	put32 (m_out, 0);
	put32 (m_out, 0);
	put16 (m_out, (unsigned int)name.size());
	put16 (m_out, 0);                         // pas de champ extra
	m_out += name;
	m_start = m_out.size();
}

void ZipManager::Writer::Close (std::uint64_t size)
{
	Record& e = m_entries.back();
	Check (size);
	Check (m_out.size() - m_start);
	e.crc ^= 0xFFFFFFFFu;
	e.size = (unsigned int)size;
	e.compressed = (unsigned int)(m_out.size() - m_start);
	patch32 (m_out, e.offset + kLocalCrc, e.crc);
	patch32 (m_out, e.offset + kLocalCrc + 4, e.compressed);
	patch32 (m_out, e.offset + kLocalCrc + 8, e.size);
}

void ZipManager::Writer::Store (const std::string& name, const std::string& data)
{
	Open (name, kStored);
	m_entries.back().crc = crcUpdate (m_entries.back().crc, data.data(), data.size());
	m_out += data;
	Close (data.size());
}

void ZipManager::Writer::BeginDeflated (const std::string& name)
{
	Open (name, kDeflated);
	m_size = 0;
	m_deflate = std::make_unique<Deflate> (m_out);
}

void ZipManager::Writer::Append (const void *data, size_t size)
{
	if (!m_deflate)
		throw std::logic_error ("archive ZIP : aucune entree ouverte");
	m_size += size;
	Check (m_size);
	m_entries.back().crc = crcUpdate (m_entries.back().crc, data, size);
	m_deflate->Write (data, size);
}

void ZipManager::Writer::EndDeflated ()
{
	if (!m_deflate)
		throw std::logic_error ("archive ZIP : aucune entree ouverte");
	m_deflate->Finish();
	m_deflate.reset();
	Close (m_size);
}

std::string ZipManager::Writer::Finish ()
{
	if (m_deflate)
		throw std::logic_error ("archive ZIP : entree non fermee");
	Check (m_out.size());

	// --- repertoire central ---
	const size_t centralStart = m_out.size();
	for (const Record& e : m_entries)
	{
		put32 (m_out, 0x02014b50u);               // signature entree centrale
		put16 (m_out, 20);                        // version d'origine
		put16 (m_out, 20);                        // version requise
		put16 (m_out, 0);
		put16 (m_out, e.method);
		put16 (m_out, kDosTime);
		put16 (m_out, kDosDate);
		put32 (m_out, e.crc);
		put32 (m_out, e.compressed);
		put32 (m_out, e.size);
		put16 (m_out, (unsigned int)e.name.size());
		put16 (m_out, 0);                         // extra
		put16 (m_out, 0);                         // commentaire
		put16 (m_out, 0);                         // n0 de disque
		put16 (m_out, 0);                         // attributs internes
		put32 (m_out, 0);                         // attributs externes
		put32 (m_out, e.offset);                  // offset de l'en-tete local
		m_out += e.name;
	}
	const size_t centralSize = m_out.size() - centralStart;
	Check (centralSize);

	// --- fin d'archive (EOCD) ---
	put32 (m_out, 0x06054b50u);
	put16 (m_out, 0);                                 // n0 de disque
	put16 (m_out, 0);                                 // disque du repertoire central
	put16 (m_out, (unsigned int)m_entries.size());    // entrees sur ce disque
	put16 (m_out, (unsigned int)m_entries.size());    // entrees au total
	put32 (m_out, (unsigned int)centralSize);
	put32 (m_out, (unsigned int)centralStart);
	put16 (m_out, 0);                                 // longueur du commentaire

	m_entries.clear();
	return std::exchange (m_out, std::string());
}

std::string ZipManager::BuildStored (const std::vector<Entry>& entries)
{
	if (entries.empty())
		return std::string();
	try
	{
		Writer writer;
		for (const Entry& e : entries)
			writer.Store (e.name, e.data);
		return writer.Finish();
	}
	catch (const TooLarge&)
	{
		return std::string();
	}
}

int ZipManager::WriteStored (const char *filename, const std::vector<Entry>& entries)
{
	if (!filename)
		return -1;
	const std::string bytes = BuildStored (entries);
	if (bytes.empty())
		return -1;

	FILE *fp = fopen (filename, "wb");
	if (!fp)
		return -1;
	const size_t written = fwrite (bytes.data(), 1, bytes.size(), fp);
	fclose (fp);
	return (written == bytes.size()) ? 0 : -1;
}
