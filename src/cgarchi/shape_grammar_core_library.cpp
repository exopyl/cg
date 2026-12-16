// Noyau des grammaires de formes : declarations des bibliotheques. Contrat :
// shape_grammar_core_library.h.

#include <cgarchi/shape_grammar_core_library.h>

#include <set>
#include <stdexcept>

#include <cgarchi/shape_grammar_core_language.h>

namespace cgarchi::shape_grammar
{

bool IsArgumentUnit (const std::string &unit) { return unit == "m" || unit == "1" || unit == "ratio" || unit == "deg"; }

Frame Compose (const Frame &current, const Translation &t)
{
	Frame out;
	out.identity = false;
	if (current.identity)
		out.t = t;
	else
		out.t = {current.t.x + t.x, current.t.y + t.y, current.t.z + t.z};
	return out;
}

bool NamedParameter::Admits (ArgumentForm form) const
{
	for (const ArgumentForm f : forms)
		if (f == form) return true;
	return false;
}

const NamedParameter *TerminalDeclaration::FindNamed (const std::string &key) const
{
	for (const NamedParameter &p : named)
		if (p.key == key) return &p;
	return nullptr;
}

bool TerminalDeclaration::HasAnchorField (const std::string &field) const
{
	for (const std::string &f : anchorFields)
		if (f == field) return true;
	return false;
}

const TerminalDeclaration *LibraryDeclaration::Find (const std::string &terminal) const
{
	for (const TerminalDeclaration &t : terminals)
		if (t.name == terminal) return &t;
	return nullptr;
}

namespace
{

// IDENT de la specification (paragraphe 2), hors des mots reserves.
bool IsDeclarableName (const std::string &s)
{
	if (s.empty () || IsReservedWord (s))
		return false;
	const auto letter = [] (char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_'; };
	if (!letter (s[0]))
		return false;
	for (char c : s)
		if (!letter (c) && !(c >= '0' && c <= '9'))
			return false;
	return true;
}

[[noreturn]] void Refuse (const std::string &library, const std::string &motif)
{
	throw std::invalid_argument ("bibliotheque '" + library + "' : " + motif);
}

void Validate (const LibraryDeclaration &l)
{
	if (!IsDeclarableName (l.name))
		Refuse (l.name, "nom invalide");
	std::set<std::string> terminals, types;
	for (const TerminalDeclaration &t : l.terminals)
		if (!t.object.empty ())
			types.insert (t.object);
	for (const TerminalDeclaration &t : l.terminals)
	{
		if (!IsDeclarableName (t.name))
			Refuse (l.name, "nom de terminal invalide '" + t.name + "'");
		if (!terminals.insert (t.name).second)
			Refuse (l.name, "terminal '" + t.name + "' repete");
		const bool sequence = t.kind == TerminalDeclaration::Kind::Sequence;
		if (sequence && (!t.named.empty () || !t.anchorFields.empty () || !t.object.empty () || t.pieces))
			Refuse (l.name, "terminal de suite '" + t.name + "' : ni argument nomme, ni ancre, ni objet, ni implementation de pieces");
		if (!sequence && t.sequence)
			Refuse (l.name, "terminal de pieces '" + t.name + "' : implementation de suite");
		if (!t.object.empty () && !IsDeclarableName (t.object))
			Refuse (l.name, "terminal '" + t.name + "' : type d'objet invalide '" + t.object + "'");
		for (std::size_t i = 0; i < t.positional.size (); ++i)
		{
			const PositionalParameter &p = t.positional[i];
			const std::string at = "terminal '" + t.name + "', argument " + std::to_string (i + 1);
			if (p.genre != Genre::Object && !p.object.empty ())
				Refuse (l.name, at + " : type d'objet sur un argument non objet");
			if (p.genre == Genre::Object && !types.count (p.object))
				Refuse (l.name, at + " : type d'objet '" + p.object + "' rendu par aucun terminal de la bibliotheque");
		}
		std::set<std::string> keys;
		for (const NamedParameter &p : t.named)
		{
			if (!IsDeclarableName (p.key) || !keys.insert (p.key).second)
				Refuse (l.name, "terminal '" + t.name + "' : cle invalide ou repetee '" + p.key + "'");
			if (!IsArgumentUnit (p.unit))
				Refuse (l.name, "terminal '" + t.name + "' : cle '" + p.key + "', unite '" + p.unit + "' hors de m, 1, ratio, deg");
			std::set<ArgumentForm> forms (p.forms.begin (), p.forms.end ());
			if (forms.empty () || forms.size () != p.forms.size ())
				Refuse (l.name, "terminal '" + t.name + "' : cle '" + p.key + "' sans forme admise ou a forme repetee");
		}
		std::set<std::string> fields;
		for (const std::string &f : t.anchorFields)
			if (!IsDeclarableName (f) || !fields.insert (f).second)
				Refuse (l.name, "terminal '" + t.name + "' : champ d'ancre invalide ou repete '" + f + "'");
	}
}

} // namespace

void LibraryRegistry::Add (LibraryDeclaration library)
{
	Validate (library);
	if (m_libraries.count (library.name))
		Refuse (library.name, "deja enregistree");
	std::string name = library.name;
	m_libraries.emplace (std::move (name), std::move (library));
}

const LibraryDeclaration *LibraryRegistry::Find (const std::string &library) const
{
	const auto it = m_libraries.find (library);
	return it == m_libraries.end () ? nullptr : &it->second;
}

const TerminalDeclaration *LibraryRegistry::FindTerminal (const std::string &qualified) const
{
	const std::size_t dot = qualified.find ('.');
	if (dot == std::string::npos)
		return nullptr;
	const LibraryDeclaration *l = Find (qualified.substr (0, dot));
	return l ? l->Find (qualified.substr (dot + 1)) : nullptr;
}

} // namespace cgarchi::shape_grammar
