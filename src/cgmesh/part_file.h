#pragma once
#include <cerrno>
#include <cstdio>
#include <filesystem>
#include <string>
#include <system_error>

#include "io_path_guard.h"

// ===========================================================================
//  Ecriture d'un fichier par remplacement (interne a cgmesh)
// ===========================================================================
//
// Le contenu va dans un fichier temporaire pose a cote de la destination, sous un nom
// libre et en creation exclusive : aucun fichier deja present n'est touche. Il prend la
// place de la destination par renommage, une fois ecrit et ferme sans erreur. Un echec,
// disque plein compris, laisse la destination intacte ; le temporaire est supprime a la
// destruction.
//
// Usage : ecrire (file ou write), close, puis replace. Toute erreur est retenue, les
// appels suivants ne font rien, et why la rend. file est NUL si la creation a echoue.
//
// La destination est REMPLACEE et non reecrite : un lien symbolique devient un fichier
// ordinaire, et le repertoire doit etre accessible en ecriture.
class PartFile
{
public:
	enum class Mode { binary, text };   // text : fins de ligne de la plateforme

	explicit PartFile (const std::string& filename, Mode mode = Mode::binary) : m_target (filename)
	{
		for (int i = 0; i < 1000 && m_file == nullptr; ++i) {
			m_name = filename + "." + std::to_string (i) + ".part";
			errno = 0;
			m_file = fopen (m_name.c_str(), mode == Mode::text ? "wx" : "wbx");
			if (m_file == nullptr && errno != EEXIST)
				break;
		}
		m_created = m_file != nullptr;
		if (!m_created)
			failed();
	}
	~PartFile()
	{
		if (m_file != nullptr)
			fclose (m_file);
		if (m_created)
			std::remove (m_name.c_str());
	}
	PartFile (const PartFile&) = delete;
	PartFile& operator= (const PartFile&) = delete;

	FILE* file() const { return m_file; }

	void write (const std::string& bytes)
	{
		if (m_why)
			return;
		errno = 0;
		if (fwrite (bytes.data(), 1, bytes.size(), m_file) != bytes.size())
			failed();
	}

	// Vide les tampons et ferme. Une ecriture refusee depuis l'ouverture est retenue
	// ici, meme si l'appelant n'a controle aucun de ses fprintf ou fwrite.
	void close()
	{
		if (m_file == nullptr)
			return;
		errno = 0;
		if (fflush (m_file) != 0 && !m_why)
			failed();
		if (ferror (m_file) && !m_why)
			failed();
		FILE* file = m_file;
		m_file = nullptr;
		errno = 0;
		if (fclose (file) != 0 && !m_why)
			failed();
	}

	// Refuse une destination existante qui ne pourra pas etre remplacee : protegee, ou
	// ouverte ailleurs sous Windows. Ne la modifie pas : la renommer en elle-meme est
	// sans effet, mais demande le meme acces que la remplacer.
	void checkTarget()
	{
		if (m_why)
			return;
		errno = 0;
		if (FILE* existing = fopen (m_target.c_str(), "r+b")) {
			fclose (existing);
			rename (m_target);
		}
		else if (errno != ENOENT)
			failed();
	}

	void replace()
	{
		close();
		if (m_why)
			return;
		rename (m_name);
		if (!m_why)
			m_created = false;
	}

	const std::error_code& why() const { return m_why; }

	// Phrase d'echec, en UTF-8 : la destination et la cause.
	std::string failureText() const
	{
		return "ecriture impossible : " + io_guard::logText (m_target) + " : " + io_guard::logText (m_why.message());
	}

private:
	// std::filesystem::path lit un nom etroit dans la meme page de code que fopen, UTF-8
	// comprise ; la conversion leve si le nom n'y est pas valide.
	void rename (const std::string& from)
	{
		try {
			std::filesystem::rename (std::filesystem::path (from), std::filesystem::path (m_target), m_why);
		}
		catch (const std::system_error& e) {
			m_why = e.code();
		}
	}

	void failed() { m_why.assign (errno != 0 ? errno : EIO, std::generic_category()); }

	std::string m_target, m_name;
	FILE* m_file = nullptr;
	bool m_created = false;
	std::error_code m_why;
};
