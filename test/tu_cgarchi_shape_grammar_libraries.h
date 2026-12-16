#pragma once

// Bibliotheques de test des grammaires de formes, declarees hors du noyau :
//
//   - `boites`, celle de la specification (temple_grammar_language.md,
//     paragraphe 10) : boites.boite { cote m } emet un cube de sommets locaux
//     (0, 0, 0) a (float(cote), float(cote), float(cote)), 8 sommets, 12 faces,
//     et rend l'ancre dessus = double(float(cote)) + T.z ; boites.rangee(n, pas)
//     rend n reperes de translation (i * pas, 0, 0), de charge i (int).
//   - `essais`, les cas du noyau que `boites` n'a pas : toutes les formes
//     d'arguments nommes (piece), un argument positionnel de chaque genre
//     (marque, texte), le refus d'une primitive (refus), une piece non
//     triangulee (carre), un terminal sans piece (rien), une piece sans face
//     (nuage) ; et les fautes d'une bibliotheque : terminaux declares sans
//     implementation (muet, muette), champ d'ancre non declare (intrus), champ
//     d'ancre declare et non donne (oublieux). Formes admises [A-9] :
//     piece.cote expression ou manquant, divisions serie, section polygone,
//     compte expression ou serie (pour que le refus de l'unite 1 sur une liste
//     reste atteignable), absent manquant ; boites.boite.cote admet les quatre
//     formes, pour que les controles qui suivent celui des formes restent
//     atteignables.
//   - `objets`, l'exemple E14 de la specification [A-8] : objets.socle { cote m }
//     ne produit aucune piece et rend un objet de type socle (son cote float) ;
//     objets.pile(s : socle, n) emet n boites de ce cote, empilees en z ;
//     objets.rangs(s : socle) rend deux reperes (i * cote, 0, 0) dont la charge
//     porte l'objet ; objets.poser(p : frame) emet la boite du socle de la
//     charge ; objets.marque rend un objet de type marque. Fautes de
//     bibliotheque : fantome (objet declare non rendu), bavard (objet rendu sans
//     type declare), double (objet rendu deux fois), vide (objet vide).
//
// Chaque appel est consigne dans `calls` quand il est donne.

#include <any>
#include <cmath>
#include <memory>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

#include <cgarchi/shape_grammar_core_library.h>

#include "mesh.h"

namespace shape_grammar_test
{

using namespace cgarchi::shape_grammar;

using CallLog = std::shared_ptr<std::vector<TerminalCall>>;

// Sommets locaux d'une boite de cote c, dans cet ordre.
inline std::vector<float> BoxVertices (float c)
{
	return {0, 0, 0, c, 0, 0, c, c, 0, 0, c, 0, 0, 0, c, c, 0, c, c, c, c, 0, c, c};
}

inline std::vector<unsigned> BoxTriangles ()
{
	return {0, 2, 1, 0, 3, 2, 4, 5, 6, 4, 6, 7, 0, 1, 5, 0, 5, 4,
	        3, 7, 6, 3, 6, 2, 0, 4, 7, 0, 7, 3, 1, 2, 6, 1, 6, 5};
}

inline std::unique_ptr<Mesh> TriangleMesh (std::vector<float> vertices, std::vector<unsigned> triangles)
{
	auto m = std::make_unique<Mesh> ();
	m->SetVertices (std::move (vertices));
	m->SetTriangleFaces (std::move (triangles));
	return m;
}

inline double NamedNumber (const TerminalCall &call, const std::string &key)
{
	const auto it = call.named.find (key);
	if (it == call.named.end () || it->second.values.empty ())
		throw std::invalid_argument (call.terminal + " : '" + key + "' sans valeur");
	return it->second.values[0];
}

inline const Frame &FrameOfCall (const TerminalCall &call) { return std::get<Volume> (call.shape).frame; }

const std::vector<ArgumentForm> kAllForms = {ArgumentForm::Expr, ArgumentForm::Missing, ArgumentForm::Series,
                                             ArgumentForm::Polygon};

inline LibraryDeclaration Boxes (CallLog calls)
{
	LibraryDeclaration l;
	l.name = "boites";

	TerminalDeclaration boite;
	boite.name = "boite";
	boite.named = {{"cote", "m", true, kAllForms}};
	boite.anchorFields = {"dessus"};
	boite.pieces = [calls] (const TerminalCall &call, PieceOutput &out) {
		if (calls) calls->push_back (call);
		const float c = static_cast<float> (NamedNumber (call, "cote"));
		out.Piece (*TriangleMesh (BoxVertices (c), BoxTriangles ()), std::string ("boite"));
		out.Anchor ("dessus", static_cast<double> (c) + FrameOfCall (call).t.z);
	};
	l.terminals.push_back (std::move (boite));

	TerminalDeclaration rangee;
	rangee.name = "rangee";
	rangee.kind = TerminalDeclaration::Kind::Sequence;
	rangee.positional = {Genre::Num, Genre::Num};
	rangee.sequence = [calls] (const TerminalCall &call) {
		if (calls) calls->push_back (call);
		const double n = call.positional[0].number, pas = call.positional[1].number;
		if (n < 0.0 || n != std::floor (n))
			throw std::invalid_argument ("boites.rangee : nombre de reperes entier positif attendu");
		std::vector<SequenceElement> out;
		for (int i = 0; i < static_cast<int> (n); ++i)
			out.push_back ({{i * pas, 0.0, 0.0}, std::any (i)});
		return out;
	};
	l.terminals.push_back (std::move (rangee));
	return l;
}

inline LibraryDeclaration Trials (CallLog calls)
{
	LibraryDeclaration l;
	l.name = "essais";
	const auto log = [calls] (const TerminalCall &call) {
		if (calls) calls->push_back (call);
	};

	TerminalDeclaration piece;
	piece.name = "piece";
	piece.named = {{"cote", "m", true, {ArgumentForm::Expr, ArgumentForm::Missing}},
	               {"divisions", "m", false, {ArgumentForm::Series}},
	               {"section", "m", false, {ArgumentForm::Polygon}},
	               {"compte", "1", false, {ArgumentForm::Expr, ArgumentForm::Series}},
	               {"absent", "m", false, {ArgumentForm::Missing}}};
	piece.anchorFields = {"dessus"};
	piece.pieces = [log] (const TerminalCall &call, PieceOutput &out) {
		log (call);
		out.Anchor ("dessus", NamedNumber (call, "cote"));
	};
	l.terminals.push_back (std::move (piece));

	TerminalDeclaration marque;
	marque.name = "marque";
	marque.positional = {Genre::Frame};
	marque.pieces = [log] (const TerminalCall &call, PieceOutput &out) {
		log (call);
		out.Piece (*TriangleMesh (BoxVertices (1.0f), BoxTriangles ()), call.positional[0].frame.payload);
	};
	l.terminals.push_back (std::move (marque));

	TerminalDeclaration texte;
	texte.name = "texte";
	texte.positional = {Genre::Str, Genre::Num};
	texte.pieces = [log] (const TerminalCall &call, PieceOutput &) { log (call); };
	l.terminals.push_back (std::move (texte));

	TerminalDeclaration refus;
	refus.name = "refus";
	refus.pieces = [] (const TerminalCall &, PieceOutput &) { throw std::invalid_argument ("essais.refus : refus d'essai"); };
	l.terminals.push_back (std::move (refus));

	TerminalDeclaration carre;
	carre.name = "carre";
	carre.pieces = [] (const TerminalCall &, PieceOutput &out) {
		Mesh m;
		m.SetVertices (std::vector<float> {0, 0, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0});
		unsigned quad[4] = {0, 1, 2, 3};
		m.SetFaces (1, 4, quad);
		out.Piece (m, std::any ());
	};
	l.terminals.push_back (std::move (carre));

	TerminalDeclaration rien;
	rien.name = "rien";
	rien.pieces = [] (const TerminalCall &, PieceOutput &) {};
	l.terminals.push_back (std::move (rien));

	TerminalDeclaration nuage;
	nuage.name = "nuage";
	nuage.named = {{"points", "1", true}};
	nuage.pieces = [] (const TerminalCall &call, PieceOutput &out) {
		const std::size_t n = static_cast<std::size_t> (NamedNumber (call, "points"));
		out.Piece (*TriangleMesh (std::vector<float> (3 * n, 0.0f), {}), std::any ());
	};
	l.terminals.push_back (std::move (nuage));

	TerminalDeclaration muet;
	muet.name = "muet";
	l.terminals.push_back (std::move (muet));

	TerminalDeclaration muette;
	muette.name = "muette";
	muette.kind = TerminalDeclaration::Kind::Sequence;
	l.terminals.push_back (std::move (muette));

	TerminalDeclaration intrus;
	intrus.name = "intrus";
	intrus.anchorFields = {"dessus"};
	intrus.pieces = [] (const TerminalCall &, PieceOutput &out) {
		out.Anchor ("dessus", 1.0);
		out.Anchor ("autre", 2.0);
	};
	l.terminals.push_back (std::move (intrus));

	TerminalDeclaration oublieux;
	oublieux.name = "oublieux";
	oublieux.anchorFields = {"dessus", "dessous"};
	oublieux.pieces = [] (const TerminalCall &, PieceOutput &out) { out.Anchor ("dessus", 1.0); };
	l.terminals.push_back (std::move (oublieux));
	return l;
}

// Objet de type socle : son cote, arrondi en float.
struct Socle
{
	float cote = 0.0f;
};

// Charge d'un element de objets.rangs : l'objet du socle.
struct SocleElement
{
	std::shared_ptr<const Socle> socle;
};

inline std::shared_ptr<const Socle> SocleOf (const std::any &object)
{
	const auto *socle = std::any_cast<std::shared_ptr<const Socle>> (&object);
	if (!socle || !*socle)
		throw std::invalid_argument ("objets : objet socle attendu");
	return *socle;
}

inline LibraryDeclaration Objects (CallLog calls)
{
	LibraryDeclaration l;
	l.name = "objets";
	const auto log = [calls] (const TerminalCall &call) {
		if (calls) calls->push_back (call);
	};

	TerminalDeclaration socle;
	socle.name = "socle";
	socle.named = {{"cote", "m", true}};
	socle.object = "socle";
	socle.pieces = [log] (const TerminalCall &call, PieceOutput &out) {
		log (call);
		auto s = std::make_shared<Socle> ();
		s->cote = static_cast<float> (NamedNumber (call, "cote"));
		out.Object (std::shared_ptr<const Socle> (std::move (s)));
	};
	l.terminals.push_back (std::move (socle));

	TerminalDeclaration pile;
	pile.name = "pile";
	pile.positional = {ObjectParameter ("socle"), Genre::Num};
	pile.pieces = [log] (const TerminalCall &call, PieceOutput &out) {
		log (call);
		const float c = SocleOf (call.positional[0].object)->cote;
		for (int k = 0; k < static_cast<int> (call.positional[1].number); ++k)
		{
			std::vector<float> v = BoxVertices (c);
			for (std::size_t i = 2; i < v.size (); i += 3)
				v[i] += static_cast<float> (k) * c;
			out.Piece (*TriangleMesh (std::move (v), BoxTriangles ()), k);
		}
	};
	l.terminals.push_back (std::move (pile));

	TerminalDeclaration rangs;
	rangs.name = "rangs";
	rangs.kind = TerminalDeclaration::Kind::Sequence;
	rangs.positional = {ObjectParameter ("socle")};
	rangs.sequence = [log] (const TerminalCall &call) {
		log (call);
		const std::shared_ptr<const Socle> s = SocleOf (call.positional[0].object);
		std::vector<SequenceElement> out;
		for (int i = 0; i < 2; ++i)
			out.push_back ({{i * static_cast<double> (s->cote), 0.0, 0.0}, std::any (SocleElement {s})});
		return out;
	};
	l.terminals.push_back (std::move (rangs));

	TerminalDeclaration poser;
	poser.name = "poser";
	poser.positional = {Genre::Frame};
	poser.pieces = [log] (const TerminalCall &call, PieceOutput &out) {
		log (call);
		const auto *element = std::any_cast<SocleElement> (&call.positional[0].frame.payload);
		if (!element)
			throw std::invalid_argument ("objets.poser : element de objets.rangs attendu");
		out.Piece (*TriangleMesh (BoxVertices (element->socle->cote), BoxTriangles ()), std::any ());
	};
	l.terminals.push_back (std::move (poser));

	TerminalDeclaration marque;
	marque.name = "marque";
	marque.object = "marque";
	marque.pieces = [] (const TerminalCall &, PieceOutput &out) { out.Object (std::make_shared<const int> (1)); };
	l.terminals.push_back (std::move (marque));

	TerminalDeclaration fantome;
	fantome.name = "fantome";
	fantome.object = "socle";
	fantome.pieces = [] (const TerminalCall &, PieceOutput &) {};
	l.terminals.push_back (std::move (fantome));

	TerminalDeclaration bavard;
	bavard.name = "bavard";
	bavard.pieces = [] (const TerminalCall &, PieceOutput &out) { out.Object (std::make_shared<const int> (1)); };
	l.terminals.push_back (std::move (bavard));

	TerminalDeclaration twice;
	twice.name = "double";
	twice.object = "marque";
	twice.pieces = [] (const TerminalCall &, PieceOutput &out) {
		out.Object (std::make_shared<const int> (1));
		out.Object (std::make_shared<const int> (2));
	};
	l.terminals.push_back (std::move (twice));

	TerminalDeclaration vide;
	vide.name = "vide";
	vide.object = "marque";
	vide.pieces = [] (const TerminalCall &, PieceOutput &out) { out.Object (std::any ()); };
	l.terminals.push_back (std::move (vide));
	return l;
}

// Registre des trois bibliotheques de test.
inline std::shared_ptr<const LibraryRegistry> TestLibraries (CallLog calls = nullptr)
{
	auto r = std::make_shared<LibraryRegistry> ();
	r->Add (Boxes (calls));
	r->Add (Trials (calls));
	r->Add (Objects (calls));
	return r;
}

} // namespace shape_grammar_test
