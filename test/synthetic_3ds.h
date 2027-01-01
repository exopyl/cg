#pragma once

// Construction de petits fichiers 3DS pour les tests : chaque fonction rend les octets
// d'un bloc complet, en-tete compris. Octets d'une machine petit-boutiste.

#include <cstdint>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

namespace synthetic_3ds {

template <typename T>
std::string Raw (T value)
{
	std::string bytes (sizeof (T), '\0');
	std::memcpy (&bytes[0], &value, sizeof (T));
	return bytes;
}

inline std::string Chunk (std::uint16_t id, const std::string& body)
{
	return Raw (id) + Raw (static_cast<std::uint32_t> (6 + body.size ())) + body;
}

inline std::string Name (const std::string& s)
{
	return s + '\0';
}

inline std::string Color (std::uint16_t id, unsigned char r, unsigned char g, unsigned char b)
{
	return Chunk (id, Chunk (0x0011, { static_cast<char> (r), static_cast<char> (g), static_cast<char> (b) }));
}

// Materiau uni : ambiant et diffus de la meme couleur.
inline std::string MaterialEntry (const std::string& name, unsigned char r, unsigned char g, unsigned char b)
{
	return Chunk (0xAFFF, Chunk (0xA000, Name (name)) + Color (0xA010, r, g, b) + Color (0xA020, r, g, b));
}

inline std::string Vertices (const std::vector<float>& xyz)
{
	std::string body = Raw (static_cast<std::uint16_t> (xyz.size () / 3));
	for (float v : xyz)
		body += Raw (v);
	return Chunk (0x4110, body);
}

inline std::string TexCoords (const std::vector<float>& uv)
{
	std::string body = Raw (static_cast<std::uint16_t> (uv.size () / 2));
	for (float v : uv)
		body += Raw (v);
	return Chunk (0x4140, body);
}

// Les faces `faces` d'un bloc de faces qui portent le materiau `material`.
inline std::string MaterialGroup (const std::string& material, const std::vector<std::uint16_t>& faces)
{
	std::string body = Name (material) + Raw (static_cast<std::uint16_t> (faces.size ()));
	for (std::uint16_t f : faces)
		body += Raw (f);
	return Chunk (0x4130, body);
}

// `abc` : trois indices de sommet par face.
inline std::string Faces (const std::vector<std::uint16_t>& abc, const std::string& groups)
{
	std::string body = Raw (static_cast<std::uint16_t> (abc.size () / 3));
	for (std::size_t i = 0; i + 2 < abc.size (); i += 3)
		body += Raw (abc[i]) + Raw (abc[i + 1]) + Raw (abc[i + 2]) + Raw<std::uint16_t> (7);
	return Chunk (0x4120, body + groups);
}

inline std::string Object (const std::string& name, const std::string& trimesh)
{
	return Chunk (0x4000, Name (name) + Chunk (0x4100, trimesh));
}

// `content` : materiaux et objets.
inline bool WriteFile (const std::string& path, const std::string& content)
{
	std::ofstream out (path, std::ios::binary);
	out << Chunk (0x4D4D, Chunk (0x3D3D, content));
	return out.good ();
}

} // namespace synthetic_3ds
