#pragma once

// ===========================================================================
//  ZipManager — écriture d'archives ZIP
// ===========================================================================
//
// Utilitaire GÉNÉRIQUE : il ne connaît ni maillage, ni image, ni géométrie. On
// lui donne une liste de (nom, octets), il rend les octets d'une archive valide.
//
// Sert à livrer en UN SEUL fichier des formats qui en comptent plusieurs :
//   - OBJ + son .mtl compagnon (MeshIO::export_obj_zip) ;
//   - le 3MF, qui EST une archive OPC (plusieurs parties XML ; mesh_io_3mf.h).
//
// Une entrée est « stored » (BuildStored, Writer::Store), ce qui suffit à l'OBJ, ou
// compressée par deflate.h (Writer::BeginDeflated). Aucune dépendance : zlib est
// vendored dans extern/ mais reste désactivé dans plusieurs configurations — dont la
// cible WebAssembly de maker — et le préfixage Z_PREFIX y est déjà une source de pièges.
//
// LIMITES, assumées : écriture seule (pas de lecture), pas de Zip64 — 4 Go par
// entrée et au total ; au-delà, refus.
// Pas d'entrées de répertoire : les sous-dossiers passent par le nom
// («3D/3dmodel.model»), ce que les lecteurs acceptent.
//
// EMPLACEMENT : dans cgmesh parce que c'est son seul consommateur aujourd'hui, et
// que le dépôt n'a pas de bibliothèque utilitaire. Si un deuxième module en a
// besoin (cgnet pour servir une archive, cgimg pour un lot d'images), c'est le
// signe qu'il doit descendre d'un niveau.
//
// ===========================================================================

#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

class Deflate;

class ZipManager
{
public:
	// Une entrée de l'archive. `data` est BINAIRE : std::string sert ici de
	// conteneur d'octets, pas de texte.
	struct Entry
	{
		std::string name;   // chemin dans l'archive, séparateurs '/'
		std::string data;
	};

	// Archive au-delà de ce qu'elle peut décrire sans Zip64, et non faute de mémoire.
	struct TooLarge : std::length_error
	{
		using std::length_error::length_error;
	};

	// Archive construite EN MÉMOIRE, entrée par entrée. Une entrée compressée se
	// donne par morceaux, sans que son contenu soit jamais entier en mémoire.
	//
	// Lève TooLarge au-delà de ce qu'une archive sans Zip64 peut décrire
	// (65535 entrées ; `limit` octets par entrée, compressée ou non, et au total),
	// std::logic_error si les appels ne se suivent pas dans l'ordre.
	class Writer
	{
	public:
		explicit Writer (std::uint64_t limit = 0xFFFFFFFFu);
		~Writer ();
		Writer (const Writer&) = delete;
		Writer& operator= (const Writer&) = delete;

		void Store (const std::string& name, const std::string& data);

		void BeginDeflated (const std::string& name);
		void Append (const void *data, size_t size);
		void EndDeflated ();

		// Rend les octets de l'archive ; le Writer est ensuite vide.
		std::string Finish ();

	private:
		struct Record
		{
			std::string  name;
			unsigned int method = 0, crc = 0, compressed = 0, size = 0, offset = 0;
		};
		void Check (std::uint64_t size) const;
		void Open (const std::string& name, unsigned int method);
		void Close (std::uint64_t size);

		std::uint64_t       m_limit;
		std::string         m_out;
		std::vector<Record> m_entries;
		size_t              m_start = 0;   // début des données de l'entrée en cours
		std::uint64_t       m_size = 0;    // octets reçus par l'entrée compressée en cours
		std::unique_ptr<Deflate> m_deflate;
	};

	// Construit l'archive EN MÉMOIRE et renvoie ses octets. Chaîne vide si
	// `entries` est vide, ou si l'archive dépasse les limites.
	//
	// Horodatage figé (1980-01-01) : la sortie est déterministe à contenu égal, ce
	// qui rend les archives reproductibles et les tests comparables.
	static std::string BuildStored (const std::vector<Entry>& entries);

	// Idem, écrit directement dans un fichier. 0 en cas de succès, -1 sinon.
	static int WriteStored (const char *filename, const std::vector<Entry>& entries);

	// CRC-32 (polynôme 0xEDB88320). Exposé parce que vérifier une archive suppose
	// de recalculer les CRC qu'elle déclare — c'est ce que font les tests.
	static unsigned int Crc32 (const void *data, size_t size);
};
