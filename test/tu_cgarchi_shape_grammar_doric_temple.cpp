// Grammaire du temple dorique en langage .grammar (data/grammar_doric_temple.grammar,
// doric-temple/v2) : mutations du plan (N1 a N7, N9, marque d'angle, ordre des
// ornements, nu des metopes, nu du tympan, colonnes des porches, seuil de la
// cella, C-87, C-89, C-97, C-98, C-105, C-106) comparees, P1 a P3 separes, a la
// derivation du texte embarque (C-127) ; F-data des `let` et des blocs contre
// les documents figes (C-77, C-81, C-86, C-96, C-104, C-128 a) ; egalite au bit
// des cumuls de la krepis, des axes interieurs (C-79) et du pied de
// l'entablement, du fronton et de la cella (C-85, C-95, C-103) aux dispositions
// du document adapte (C-128 b) ; refus P5 sur R et N8 (C-108), validation de la
// cella par son constructeur (C-107).
//
// Deux suites (C-110) : TEST_cgarchi_shape_grammar_doric_temple_long porte les
// tests qui derivent des maillages et les comparent a la reference (mutations) ;
// TEST_cgarchi_shape_grammar_doric_temple, le reste. Registre :
// src/cgarchi/docs/temple_grammar_implementation.md, C-69 a C-111, C-127, C-128.

#include <gtest/gtest.h>

#include <algorithm>
#include <any>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

#include <cgarchi/classical_krepis.h>
#include <cgarchi/classical_monument.h>
#include <cgarchi/classical_peristyle.h>
#include <cgarchi/classical_temple.h>
#include <cgarchi/shape_grammar_core.h>
#include <cgarchi/shape_grammar_temple.h>

#include "../src/cgmesh/mesh.h"

#include "tu_cgarchi_doric_temple_documents.h"
#include "tu_cgarchi_frozen_platform.h"
#include "tu_cgarchi_temple_grammar_refusals.h"

using namespace cgarchi::classical;
using namespace cgarchi::shape_grammar;

namespace
{

// ---------------------------------------------------------------------------
// Corpus admis : M puis K, dans l'ordre des rangs des documents figes (C-121)
// ---------------------------------------------------------------------------

struct Case
{
	int         columns = 6;
	std::string module = "0.5";
	std::string cella = "in_antis";
};

std::string Text17 (double x)
{
	char buffer[40];
	std::snprintf (buffer, sizeof buffer, "%.17g", x);
	return buffer;
}

std::vector<Case> AdmittedCases ()
{
	const std::vector<std::string> m = {"0.1", "0.37", "0.5", "1", "3"};
	const std::vector<std::string> k = {Text17 (std::nextafter (0.1, 1.0)), Text17 (std::nextafter (3.0, 0.0)), "0.13", "0.25",
	                                    "0.42", "0.7", "1.15", "1.9", "2.45"};
	std::vector<Case> out;
	for (const std::vector<std::string> *modules : {&m, &k})
		for (int c : {4, 6, 8, 10, 12})
			for (const std::string &module : *modules)
				for (const char *cella : {"in_antis", "aucune"})
					out.push_back ({c, module, cella});
	return out;
}

// Cas des mutations : chaque nombre de colonnes, deux modules, sans cella (C-76)
// ou avec la cella in antis (C-105).
std::vector<Case> MutationCasesOf (const char *cella)
{
	std::vector<Case> out;
	for (int c : {4, 6, 8, 10, 12})
		for (const char *module : {"0.37", "2.45"})
			out.push_back ({c, module, cella});
	return out;
}

std::vector<Case> MutationCases () { return MutationCasesOf ("aucune"); }

std::vector<Case> CellaMutationCases () { return MutationCasesOf ("in_antis"); }

std::string NameOf (const Case &c) { return std::to_string (c.columns) + " / " + c.module + " / " + c.cella; }

GrammarParameters ParametersOf (const Case &c)
{
	return {{"ordre", "dorique"}, {"colonnes", std::to_string (c.columns)}, {"module", c.module},
	        {"entrecolonnement", "monotriglyphe"}, {"cella", c.cella}};
}

// Document fige du cas (C-121, C-128 a), lu une fois par cas pour toute la suite
// (C-80) ; references a la plateforme de la table seulement (C-122). Les
// references rendues restent valides : les noeuds d'une std::map ne bougent pas.
const MonumentData &FrozenDocumentOf (const Case &c)
{
	static std::map<std::string, MonumentData> cache;
	const std::string name = NameOf (c);
	auto it = cache.find (name);
	if (it == cache.end ())
	{
		const std::string file = doric_temple_documents::FileNameOf (AdmittedCases (), c);
		it = cache.emplace (name, ParseMonument (doric_temple_documents::Read (file))).first;
	}
	return it->second;
}

// ---------------------------------------------------------------------------
// Grammaire v2
// ---------------------------------------------------------------------------

const std::string &V2Text ()
{
	static const std::string text (DoricTempleGrammarV2Text ());
	return text;
}

// Terminaux de l'entablement, du fronton et de la cella dont le dernier argument
// positionnel est le pied.
const std::set<std::string> &FootTerminals ()
{
	static const std::set<std::string> names = {"ring", "triglyph", "regula", "mutule", "rakingCornice", "roofPocket", "cellaPieces"};
	return names;
}

// Bibliotheque `temple` ; avec `constructors`, les appels des constructeurs y
// sont releves, et les terminaux de pieces qui ne rendent ni objet ni ancre
// n'emettent rien : les blocs ne lisent que les appels des constructeurs, les
// pieces sont comparees par la parite (C-80). Avec `feet` en plus, le pied de
// chaque terminal de FootTerminals () y est releve (C-85, C-103) ; un terminal
// qui rend un objet (cellaPieces) s'execute apres le releve.
std::shared_ptr<const LibraryRegistry> Temple (std::shared_ptr<std::vector<TerminalCall>> constructors = nullptr,
                                               std::shared_ptr<std::vector<double>> feet = nullptr)
{
	LibraryDeclaration l = TempleLibrary ();
	if (constructors)
		for (TerminalDeclaration &t : l.terminals)
		{
			static const std::set<std::string> names = {"krepis", "peristyle", "columns", "entablature", "pediment", "cella"};
			if (!names.count (t.name))
			{
				const bool silent = t.kind == TerminalDeclaration::Kind::Pieces && t.pieces && t.object.empty () && t.anchorFields.empty ();
				const bool foot = feet && FootTerminals ().count (t.name);
				PiecesFunction f = t.pieces;
				if (silent && foot)
					t.pieces = [feet] (const TerminalCall &call, PieceOutput &) { feet->push_back (call.positional.back ().number); };
				else if (silent)
					t.pieces = [] (const TerminalCall &, PieceOutput &) {};
				else if (foot)
					t.pieces = [f, feet] (const TerminalCall &call, PieceOutput &out) {
						feet->push_back (call.positional.back ().number);
						f (call, out);
					};
				continue;
			}
			PiecesFunction f = t.pieces;
			t.pieces = [f, constructors] (const TerminalCall &call, PieceOutput &out) {
				constructors->push_back (call);
				f (call, out);
			};
		}
	auto r = std::make_shared<LibraryRegistry> ();
	r->Add (std::move (l));
	return r;
}

std::shared_ptr<const GrammarTree> Load (const std::string &text, std::shared_ptr<std::vector<TerminalCall>> constructors = nullptr,
                                         std::shared_ptr<std::vector<double>> feet = nullptr)
{
	return LoadGrammar (text, "embedded:grammar_doric_temple.grammar", Temple (constructors, feet));
}

const std::shared_ptr<const GrammarTree> &V2 ()
{
	static const std::shared_ptr<const GrammarTree> tree = Load (V2Text ());
	return tree;
}

// Texte dont chaque fin de ligne CR LF devient LF : la specification admet les
// deux (paragraphe 2), les motifs de mutation s'ecrivent en LF (C-78).
std::string LfText (std::string_view text)
{
	std::string out;
	out.reserve (text.size ());
	for (std::size_t i = 0; i < text.size (); ++i)
		if (!(text[i] == '\r' && i + 1 < text.size () && text[i + 1] == '\n'))
			out += text[i];
	return out;
}

// Texte v2 en fins de ligne LF, dont `from`, present exactement `count` fois,
// est remplace par `to`.
std::string Mutated (std::string_view source, const std::string &from, const std::string &to, int count)
{
	std::string text = LfText (source);
	int found = 0;
	for (std::size_t at = text.find (from); at != std::string::npos; at = text.find (from, at + to.size ()))
	{
		text.replace (at, from.size (), to);
		++found;
	}
	EXPECT_EQ(found, count) << "motif de mutation : " << from;
	return text;
}

// ---------------------------------------------------------------------------
// Reference des mutations (C-76, C-102, C-127)
// ---------------------------------------------------------------------------

// Maillage de reference, ou ses parties de tete (Head) : parties, sommets et
// faces.
struct Reference
{
	std::vector<TempleMeshPart> parts;
	std::vector<float>          vertices;
	std::vector<unsigned>       faces;
};

// Parties des familles 1 a 4 (table de T0).
std::size_t EntablatureParts (int columns) { return static_cast<std::size_t> (54 * columns - 9); }

// Parties des familles 1 a 5 : familles 1 a 4, puis les deux corniches rampantes
// et le comble (table de T0).
std::size_t PedimentParts (int columns) { return EntablatureParts (columns) + 3; }

// Parties du maillage entier (table de T0) : familles 1 a 5, puis, avec la cella
// in antis, ses 15 pieces et les 4 colonnes des porches.
std::size_t MeshParts (const Case &c) { return PedimentParts (c.columns) + (c.cella == "in_antis" ? 19 : 0); }

// Motifs des refus de ReferenceOf.
const char *const kPartsNotContiguous = "reference : parties non contigues";
const char *const kPartsNotCovering = "reference : parties qui ne couvrent pas le maillage";

// Maillage entier : toutes les parties, tous les sommets (x, y, z) et toutes les
// faces (3 indices). Les parties couvrent le maillage sans reste ni
// recouvrement : la premiere commence a 0, chacune commence ou finit la
// precedente, sommets et faces (C-106 b).
Reference ReferenceOf (std::vector<float> vertices, std::vector<unsigned> faces, std::vector<TempleMeshPart> parts)
{
	unsigned vertexCount = 0, faceCount = 0;
	for (const TempleMeshPart &part : parts)
	{
		if (part.firstVertex != vertexCount || part.firstFace != faceCount)
			throw std::logic_error (kPartsNotContiguous);
		vertexCount += part.vertexCount;
		faceCount += part.faceCount;
	}
	if (3 * static_cast<std::size_t> (vertexCount) != vertices.size () || 3 * static_cast<std::size_t> (faceCount) != faces.size ())
		throw std::logic_error (kPartsNotCovering);
	Reference p;
	p.parts = std::move (parts);
	p.vertices = std::move (vertices);
	p.faces = std::move (faces);
	return p;
}

// Reference du cas (C-127) : derivation du texte embarque dans un puits ; chaque
// partie porte l'adresse TempleAddress de son etiquette.
Reference ReferenceMesh (const Case &c)
{
	MeshSink sink;
	Derive (Instantiate (V2 (), ParametersOf (c)), sink);
	std::vector<TempleMeshPart> parts;
	parts.reserve (sink.Parts ().size ());
	for (const MeshPart &part : sink.Parts ())
	{
		const TempleAddress *address = std::any_cast<TempleAddress> (&part.tag);
		if (!address)
			throw std::logic_error ("reference : partie sans adresse du temple (" + part.terminal + ")");
		parts.push_back ({*address, part.firstVertex, part.vertexCount, part.firstFace, part.faceCount});
	}
	return ReferenceOf (sink.Vertices (), sink.Faces (), std::move (parts));
}

// Parties des familles 1 et 2 (degres, colonnes) : 4 + (6c - 2) (table de T0).
std::size_t ColumnParts (int columns) { return static_cast<std::size_t> (6 * columns + 2); }

// Les `parts` premieres parties de `p`, leurs sommets et leurs faces.
Reference Head (const Reference &p, std::size_t parts)
{
	Reference out;
	out.parts.assign (p.parts.begin (), p.parts.begin () + static_cast<std::ptrdiff_t> (std::min (parts, p.parts.size ())));
	const unsigned vertexCount = out.parts.empty () ? 0 : out.parts.back ().firstVertex + out.parts.back ().vertexCount;
	const unsigned faceCount = out.parts.empty () ? 0 : out.parts.back ().firstFace + out.parts.back ().faceCount;
	out.vertices.assign (p.vertices.begin (), p.vertices.begin () + 3 * vertexCount);
	out.faces.assign (p.faces.begin (), p.faces.begin () + 3 * faceCount);
	return out;
}

// References gardees par CachedReference, videes a la fin de la suite longue.
std::map<std::string, Reference> &ReferenceCache ()
{
	static std::map<std::string, Reference> cache;
	return cache;
}

const Reference &CachedReference (const Case &c)
{
	std::map<std::string, Reference> &cache = ReferenceCache ();
	auto it = cache.find (NameOf (c));
	if (it == cache.end ())
	{
		Reference ref = ReferenceMesh (c);
		if (ref.parts.size () != MeshParts (c))
			throw std::logic_error ("reference de " + NameOf (c) + " : " + std::to_string (ref.parts.size ()) + " parties au lieu de " +
			                        std::to_string (MeshParts (c)));
		it = cache.emplace (NameOf (c), std::move (ref)).first;
	}
	return it->second;
}

// P1, P2, P3 : vide si egal, sinon la premiere difference.
struct Parity
{
	std::string p1, p2, p3;

	bool Equal () const { return p1.empty () && p2.empty () && p3.empty (); }
};

// P1 quand la derivation a autant de sommets que la reference et qu'au moins un
// differe.
const char *const kVerticesDiffer = "sommets differents";

// P1 rouge a nombre de sommets egal.
bool VerticesMoved (const Parity &p) { return p.p1 == kVerticesDiffer; }

// Sommets deplaces, faces et parties egales.
bool OnlyVerticesMoved (const Parity &p) { return VerticesMoved (p) && p.p2.empty () && p.p3.empty (); }

Parity Compare (const MeshSink &sink, const Reference &ref)
{
	Parity out;
	if (sink.Vertices ().size () != ref.vertices.size ())
		out.p1 = "sommets : " + std::to_string (sink.VertexCount ()) + " au lieu de " + std::to_string (ref.vertices.size () / 3);
	else if (!ref.vertices.empty () && std::memcmp (sink.Vertices ().data (), ref.vertices.data (), ref.vertices.size () * sizeof (float)) != 0)
		out.p1 = kVerticesDiffer;
	if (sink.Faces () != ref.faces)
		out.p2 = "faces : " + std::to_string (sink.FaceCount ()) + " contre " + std::to_string (ref.faces.size () / 3) + ", ou indices differents";
	const std::vector<MeshPart> &parts = sink.Parts ();
	if (parts.size () != ref.parts.size ())
		out.p3 = "parties : " + std::to_string (parts.size ()) + " au lieu de " + std::to_string (ref.parts.size ());
	else
		for (std::size_t k = 0; k < parts.size () && out.p3.empty (); ++k)
		{
			const TempleAddress *a = std::any_cast<TempleAddress> (&parts[k].tag);
			const TempleMeshPart &e = ref.parts[k];
			if (!a || a->element != e.address.element || a->side != e.address.side || a->index != e.address.index)
				out.p3 = "partie " + std::to_string (k) + " : adresse";
			else if (parts[k].firstVertex != e.firstVertex || parts[k].vertexCount != e.vertexCount || parts[k].firstFace != e.firstFace ||
			         parts[k].faceCount != e.faceCount)
				out.p3 = "partie " + std::to_string (k) + " : plages";
		}
	return out;
}

Parity Derived (const std::shared_ptr<const GrammarTree> &tree, const Case &c, const Reference &ref)
{
	MeshSink sink;
	Derive (Instantiate (tree, ParametersOf (c)), sink);
	return Compare (sink, ref);
}

std::string Describe (const Parity &p) { return "P1 [" + p.p1 + "] P2 [" + p.p2 + "] P3 [" + p.p3 + "]"; }

// Controle d'un cas : vrai si la mutation y est vue.
using CaseCheck = std::function<bool (const Case &, const Parity &)>;

// Parties de tete de la reference d'un temple de `columns` colonnes en facade.
using HeadParts = std::function<std::size_t (int)>;

// Nombre de cas de `cases` dont le controle `red` rougit sur l'arbre `tree`,
// contre la reference du cas, ou ses `parts (c.columns)` premieres parties.
int RedCasesOfTree (const std::shared_ptr<const GrammarTree> &tree, const std::vector<Case> &cases, const CaseCheck &red,
                    const HeadParts &parts = nullptr)
{
	int n = 0;
	for (const Case &c : cases)
	{
		const Reference &ref = CachedReference (c);
		if (red (c, parts ? Derived (tree, c, Head (ref, parts (c.columns))) : Derived (tree, c, ref)))
			++n;
	}
	return n;
}

// Nombre de cas de `cases` dont le controle `red`, qui lit le cas, rougit sur le
// texte `text` (C-98).
int RedCasesByCase (const std::string &text, const std::vector<Case> &cases, const CaseCheck &red)
{
	return RedCasesOfTree (Load (text), cases, red);
}

CaseCheck AnyCase (const std::function<bool (const Parity &)> &red)
{
	return [red] (const Case &, const Parity &p) { return red (p); };
}

// Nombre de cas de MutationCases () dont le controle `red` rougit sur le texte `text`.
int RedCases (const std::string &text, const std::function<bool (const Parity &)> &red)
{
	return RedCasesByCase (text, MutationCases (), AnyCase (red));
}

// Texte dont l'axiome n'appelle plus AnneauEtOrnements, RampantsEtComble ni
// MursEtPorches : les constructeurs de l'entablement, du fronton et de la cella
// s'executent (validations), aucune de leurs pieces n'est emise.
std::string WithoutEntablaturePieces (std::string_view text)
{
	return Mutated (text, " Peristasis AnneauEtOrnements RampantsEtComble MursEtPorches\n", " Peristasis\n", 1);
}

// Texte dont l'axiome n'appelle plus RampantsEtComble ni MursEtPorches : les
// constructeurs du fronton et de la cella s'executent, aucune de leurs pieces
// n'est emise.
std::string WithoutPedimentPieces (std::string_view text)
{
	return Mutated (text, " AnneauEtOrnements RampantsEtComble MursEtPorches\n", " AnneauEtOrnements\n", 1);
}

// Texte dont l'axiome n'appelle plus MursEtPorches : le constructeur de la cella
// s'execute, aucune piece de la cella ni colonne de porche n'est emise.
std::string WithoutCellaPieces (std::string_view text)
{
	return Mutated (text, " RampantsEtComble MursEtPorches\n", " RampantsEtComble\n", 1);
}

// RedCases restreint aux familles 1 et 2 : texte sans les pieces de
// l'entablement, du fronton ni de la cella, reference reduite a ses degres et a
// ses colonnes (C-89).
int RedCasesOnColumns (const std::string &text, const std::function<bool (const Parity &)> &red)
{
	return RedCasesOfTree (Load (WithoutEntablaturePieces (text)), MutationCases (), AnyCase (red), ColumnParts);
}

// RedCases restreint aux familles 1 a 4 : texte sans les pieces du fronton ni de
// la cella, reference reduite a ses 54c - 9 premieres parties (C-94).
int RedCasesOnEntablature (const std::string &text, const std::function<bool (const Parity &)> &red)
{
	return RedCasesOfTree (Load (WithoutPedimentPieces (text)), MutationCases (), AnyCase (red), EntablatureParts);
}

// Controle `red` sur les cas de CellaMutationCases (), restreint aux familles 1
// a 5 : texte sans les pieces de la cella, reference reduite a ses 54c - 6
// premieres parties (C-102, C-105).
int RedCellaCasesOnPediment (const std::string &text, const std::function<bool (const Parity &)> &red)
{
	return RedCasesOfTree (Load (WithoutCellaPieces (text)), CellaMutationCases (), AnyCase (red), PedimentParts);
}

// ---------------------------------------------------------------------------
// F-data (C-77)
// ---------------------------------------------------------------------------

using FieldOf = std::function<const MonumentValue & (const MonumentData &)>;

#define CG_FIELD(block, key) [] (const MonumentData &d) -> const MonumentValue & { return d.block.key; }

// La cle vaut `factor * let`, un seul produit arrondi ; `factor` 1 est l'identite
// exacte (la cle est le `let`).
struct LetKey
{
	const char *let;
	const char *key;
	FieldOf     field;
	bool        cella;
	double      factor = 1.0;
};

// Les 23 `let` de PO-7 et la cle du document que chacun porte.
const std::vector<LetKey> &LetKeys ()
{
	static const std::vector<LetKey> keys = {
		{"hauteurColonne", "columns.height", CG_FIELD (columns, height), false},
		{"hauteurArchitrave", "entablature.architraveHeight", CG_FIELD (entablature, architraveHeight), false},
		{"hauteurTenia", "entablature.taeniaHeight", CG_FIELD (entablature, taeniaHeight), false},
		{"hauteurRegula", "entablature.regulaHeight", CG_FIELD (entablature, regulaHeight), false},
		{"hauteurGouttes", "entablature.guttaeHeight", CG_FIELD (entablature, guttaeHeight), false},
		{"hauteurFrise", "entablature.friezeHeight", CG_FIELD (entablature, friezeHeight), false},
		{"hauteurListelTriglyphe", "entablature.triglyphCapitalListelHeight", CG_FIELD (entablature, triglyphCapitalListelHeight), false},
		{"hauteurBandeTriglyphe", "entablature.triglyphCapitalBandHeight", CG_FIELD (entablature, triglyphCapitalBandHeight), false},
		{"hauteurPlaqueMutules", "entablature.mutulePlateHeight", CG_FIELD (entablature, mutulePlateHeight), false},
		{"hauteurBec", "entablature.dripHeight", CG_FIELD (entablature, dripHeight), false},
		{"hauteurLarmier", "entablature.coronaHeight", CG_FIELD (entablature, coronaHeight), false},
		{"hauteurFilet", "entablature.filletHeight", CG_FIELD (entablature, filletHeight), false},
		{"hauteurCouronnement", "entablature.crownHeight", CG_FIELD (entablature, crownHeight), false},
		{"saillieCouronnement", "entablature.crownProjection", CG_FIELD (entablature, crownProjection), false},
		{"penteRampant", "pediment.rakingRun", CG_FIELD (pediment, rakingRun), false},
		{"longueurStylobate", "krepis.stylobateLength", CG_FIELD (krepis, stylobateLength), false},
		{"hauteurToichobate", "cella.toichobateRise", CG_FIELD (cella, toichobateRise), true},
		{"porteeMur", "cella.longWallSpan", CG_FIELD (cella, longWallSpan), true},
		{"hautMur", "cella.wallTop", CG_FIELD (cella, wallTop), true},
		{"epaisseurRefendEst", "cella.eastCrossWallThickness", CG_FIELD (cella, eastCrossWallThickness), true},
		{"largeurPorte", "cella.doorWidth", CG_FIELD (cella, doorWidth), true},
		{"hauteurSolNaos", "cella.naosFloorHeight", CG_FIELD (cella, naosFloorHeight), true},
		{"profondeurEntablementPorche", "cella.porchEntablatureDepth", CG_FIELD (cella, porchEntablatureDepth), true},
	};
	return keys;
}

// Les `let` lus par le seul bloc cella, et les cles du document qui les lisent
// (C-81) : `pteronAvant` et `pteronArriere` tels quels, `longueurToichobate` par
// les deux produits des positions des refends.
const std::vector<LetKey> &CellaLetKeys ()
{
	static const std::vector<LetKey> keys = {
		{"pteronAvant", "cella.pteronEast", CG_FIELD (cella, pteronEast), true},
		{"pteronArriere", "cella.pteronWest", CG_FIELD (cella, pteronWest), true},
		{"longueurToichobate", "cella.eastCrossWallPosition", CG_FIELD (cella, eastCrossWallPosition), true, 0.223},
		{"longueurToichobate", "cella.westCrossWallPosition", CG_FIELD (cella, westCrossWallPosition), true, 0.169},
	};
	return keys;
}

// Les 125 cles scalaires des blocs krepis, peristyle, columns, entablature,
// pediment et cella ; les series triglyphDivisions et rakingHeights et le
// polygone rakingSection sont compares a part.
const std::vector<std::pair<const char *, FieldOf>> &BlockKeys ()
{
#define CG_KEY(block, key) {#block "." #key, CG_FIELD (block, key)}
	static const std::vector<std::pair<const char *, FieldOf>> keys = {
		CG_KEY (krepis, stylobateWidth), CG_KEY (krepis, stylobateLength), CG_KEY (krepis, stepCount),
		CG_KEY (krepis, stylobateHeight), CG_KEY (krepis, secondStepHeight), CG_KEY (krepis, thirdStepHeight),
		CG_KEY (krepis, secondStepTread), CG_KEY (krepis, thirdStepTread), CG_KEY (krepis, cornerMargin),
		CG_KEY (krepis, euthynteriaHeight), CG_KEY (krepis, euthynteriaTread),
		CG_KEY (peristyle, frontColumns), CG_KEY (peristyle, flankColumns), CG_KEY (peristyle, frontSpacing),
		CG_KEY (peristyle, flankSpacing), CG_KEY (peristyle, frontCornerSpacing), CG_KEY (peristyle, flankCornerSpacing),
		CG_KEY (columns, lowerDiameter), CG_KEY (columns, cornerLowerDiameter), CG_KEY (columns, upperDiameter),
		CG_KEY (columns, height), CG_KEY (columns, fluteCount), CG_KEY (columns, fluteDepth),
		CG_KEY (columns, entasisSagitta), CG_KEY (columns, entasisHeight), CG_KEY (columns, abacusHeight),
		CG_KEY (columns, abacusHalfWidth), CG_KEY (columns, echinusHeight), CG_KEY (columns, echinusJunctionDepth),
		CG_KEY (columns, echinusJunctionRetreat), CG_KEY (columns, echinusTopRetreat), CG_KEY (columns, echinusLipRadius),
		CG_KEY (columns, annuletCount), CG_KEY (columns, annuletsHeight), CG_KEY (columns, annuletsTopRetreat),
		CG_KEY (columns, annuletsBottomRetreat), CG_KEY (columns, hypotrachelionHeight), CG_KEY (columns, grooveHeight),
		CG_KEY (columns, grooveDepth),
		CG_KEY (entablature, taeniaHeight), CG_KEY (entablature, regulaHeight), CG_KEY (entablature, guttaeHeight),
		CG_KEY (entablature, architraveHeight), CG_KEY (entablature, architraveFaceHeight), CG_KEY (entablature, friezeHeight),
		CG_KEY (entablature, triglyphCapitalListelHeight), CG_KEY (entablature, triglyphCapitalBandHeight),
		CG_KEY (entablature, triglyphCapitalHeight), CG_KEY (entablature, mutulePlateHeight), CG_KEY (entablature, dripHeight),
		CG_KEY (entablature, coronaHeight), CG_KEY (entablature, filletHeight), CG_KEY (entablature, crownHeight),
		CG_KEY (entablature, corniceHeight), CG_KEY (entablature, architraveTopProjection),
		CG_KEY (entablature, architraveFootProjection), CG_KEY (entablature, taeniaProjection), CG_KEY (entablature, triglyphFace),
		CG_KEY (entablature, triglyphCapitalBandProjection), CG_KEY (entablature, triglyphCapitalListelProjection),
		CG_KEY (entablature, metopeFace), CG_KEY (entablature, mutulePlateProjection), CG_KEY (entablature, dripProjection),
		CG_KEY (entablature, coronaProjection), CG_KEY (entablature, filletProjection), CG_KEY (entablature, crownProjection),
		CG_KEY (entablature, innerFace), CG_KEY (entablature, triglyphWidth), CG_KEY (entablature, metopeWidth),
		CG_KEY (entablature, channelDepth), CG_KEY (entablature, regulaProjection), CG_KEY (entablature, regulaGuttaCount),
		CG_KEY (entablature, regulaGuttaDiameter), CG_KEY (entablature, regulaGuttaGap),
		CG_KEY (entablature, regulaGuttaTopProjection), CG_KEY (entablature, regulaGuttaFootProjection),
		CG_KEY (entablature, mutuleWidth), CG_KEY (entablature, mutuleDepth), CG_KEY (entablature, soffitSlope),
		CG_KEY (entablature, mutuleGuttaFrontDiameter), CG_KEY (entablature, mutuleGuttaMiddleDiameter),
		CG_KEY (entablature, mutuleGuttaRearDiameter), CG_KEY (entablature, mutuleGuttaFrontGap),
		CG_KEY (entablature, mutuleGuttaRearGap), CG_KEY (entablature, mutuleGuttaHeight),
		CG_KEY (entablature, mutuleGuttaEdgeAxis), CG_KEY (entablature, mutuleGuttaPerRow),
		CG_KEY (entablature, mutuleGuttaFootFlare),
		CG_KEY (pediment, rakingRun), CG_KEY (pediment, apexRise), CG_KEY (pediment, rakingProjection),
		CG_KEY (pediment, tympanumFace), CG_KEY (pediment, sima),
		CG_KEY (cella, toichobateRise), CG_KEY (cella, pteronEast), CG_KEY (cella, pteronWest),
		CG_KEY (cella, toichobateOverhang), CG_KEY (cella, longWallThickness), CG_KEY (cella, longWallSpan),
		CG_KEY (cella, wallTop), CG_KEY (cella, eastCrossWallPosition), CG_KEY (cella, eastCrossWallThickness),
		CG_KEY (cella, westCrossWallPosition), CG_KEY (cella, westCrossWallThickness), CG_KEY (cella, doorWidth),
		CG_KEY (cella, lintelHeight), CG_KEY (cella, doorJambOffset), CG_KEY (cella, thresholdLength),
		CG_KEY (cella, thresholdProjection), CG_KEY (cella, thresholdDepth), CG_KEY (cella, naosFloorHeight),
		CG_KEY (cella, eastAntaRetreat), CG_KEY (cella, westAntaRetreat), CG_KEY (cella, antaInnerProjection),
		CG_KEY (cella, antaOuterProjection), CG_KEY (cella, antaHeadLength), CG_KEY (cella, porchColumnDiameter),
		CG_KEY (cella, porchColumnHeight), CG_KEY (cella, porchColumnOffset), CG_KEY (cella, pronaosColumnAxis),
		CG_KEY (cella, opisthodomosColumnAxis), CG_KEY (cella, porchArchitraveHeight), CG_KEY (cella, porchFriezeHeight),
		CG_KEY (cella, porchEntablatureDepth), CG_KEY (cella, porchEntablatureFront),
	};
#undef CG_KEY
	return keys;
}

#undef CG_FIELD

bool SameBits (double a, double b) { return std::memcmp (&a, &b, sizeof a) == 0; }

bool SameValue (const MonumentValue &a, const MonumentValue &b)
{
	return a.value.has_value () == b.value.has_value () && (!a.value || SameBits (*a.value, *b.value)) && a.unit == b.unit &&
	       a.status == b.status && a.sources == b.sources;
}

bool SameNumbers (const std::vector<double> &a, const std::vector<double> &b)
{
	if (a.size () != b.size ())
		return false;
	for (std::size_t i = 0; i < a.size (); ++i)
		if (!SameBits (a[i], b[i]))
			return false;
	return true;
}

// Suite (MonumentDivisions, MonumentRakingHeights) : valeurs au bit, mots,
// unite, statut, sources.
template <typename Series>
bool SameSeries (const Series &a, const Series &b)
{
	return SameNumbers (a.values, b.values) && a.kinds == b.kinds && a.unit == b.unit && a.status == b.status && a.sources == b.sources;
}

// Polygone : u et h au bit, unite, statut, sources.
bool SamePolygon (const MonumentPolygon &a, const MonumentPolygon &b)
{
	return SameNumbers (a.u, b.u) && SameNumbers (a.h, b.h) && a.unit == b.unit && a.status == b.status && a.sources == b.sources;
}

// `let` de PO-7 (C-77) et `let` lus par la cella (C-81) differents de leur
// cle dans le document du cas.
std::vector<std::string> LetDifferences (const std::shared_ptr<const GrammarTree> &tree, const Case &c, const MonumentData &document)
{
	const Instance instance = Instantiate (tree, ParametersOf (c));
	std::vector<std::string> out;
	for (const std::vector<LetKey> *table : {&LetKeys (), &CellaLetKeys ()})
		for (const LetKey &k : *table)
		{
			if (k.cella && !document.present.cella)
				continue;
			const auto it = instance.globals.find (k.let);
			const MonumentValue &v = k.field (document);
			if (it == instance.globals.end () || it->second.isString || !v.value || !SameBits (k.factor * it->second.number, *v.value))
				out.push_back (std::string (k.let) + " (" + k.key + ")");
		}
	return out;
}

// Grammaire chargee avec la bibliotheque qui releve les appels des constructeurs
// et les pieds de l'entablement, du fronton et de la cella, sans emettre de
// pieces hormis celles de cellaPieces, qui rend l'objet des axes des porches
// (C-80, C-85, C-95, C-103).
struct RecordingGrammar
{
	std::shared_ptr<std::vector<TerminalCall>> calls = std::make_shared<std::vector<TerminalCall>> ();
	std::shared_ptr<std::vector<double>>       feet = std::make_shared<std::vector<double>> ();
	std::shared_ptr<const GrammarTree>         tree;

	explicit RecordingGrammar (const std::string &text) : tree (Load (text, calls, feet)) {}

	// Derivation du cas ; appels et pieds de cette seule derivation.
	void Derived (const Case &c) const
	{
		calls->clear ();
		feet->clear ();
		MeshSink sink;
		Derive (Instantiate (tree, ParametersOf (c)), sink);
	}
};

// Cles des six blocs differentes du document, et drapeaux, apres
// grammar.Derived du cas ; six constructeurs avec la cella, cinq sans.
std::vector<std::string> BlockDifferences (const RecordingGrammar &grammar, const MonumentData &document)
{
	const std::vector<TerminalCall> &calls = *grammar.calls;
	MonumentData adapted;
	for (const TerminalCall &call : calls)
		TempleMonumentBlock (call, adapted);
	std::vector<std::string> out;
	if (calls.size () != (document.present.cella ? 6u : 5u))
		out.push_back ("constructeurs : " + std::to_string (calls.size ()));
	for (const auto &[name, field] : BlockKeys ())
		if (!SameValue (field (adapted), field (document)))
			out.push_back (name);
	if (!SameSeries (adapted.entablature.triglyphDivisions, document.entablature.triglyphDivisions))
		out.push_back ("entablature.triglyphDivisions");
	if (!SameSeries (adapted.pediment.rakingHeights, document.pediment.rakingHeights))
		out.push_back ("pediment.rakingHeights");
	if (!SamePolygon (adapted.pediment.rakingSection, document.pediment.rakingSection))
		out.push_back ("pediment.rakingSection");
	const MonumentBlocks &a = adapted.present, &e = document.present;
	if (a.krepis != e.krepis || a.peristyle != e.peristyle || a.columns != e.columns || a.controls != e.controls ||
	    a.entablature != e.entablature || a.pediment != e.pediment || a.pedimentControls != e.pedimentControls ||
	    a.cella != e.cella || a.cellaControls != e.cellaControls)
		out.push_back ("present");
	return out;
}

// Document adapte du cas (C-128 b) : MonumentData rempli par TempleMonumentBlock
// depuis les appels des constructeurs du texte embarque (derivation sans
// pieces), calcule une fois par cas pour toute la suite. Les references rendues
// restent valides : les noeuds d'une std::map ne bougent pas.
const MonumentData &AdaptedDocumentOf (const Case &c)
{
	static std::map<std::string, MonumentData> cache;
	const std::string name = NameOf (c);
	auto it = cache.find (name);
	if (it == cache.end ())
	{
		static const RecordingGrammar grammar {std::string (V2Text ())};
		grammar.Derived (c);
		MonumentData adapted;
		for (const TerminalCall &call : *grammar.calls)
			TempleMonumentBlock (call, adapted);
		it = cache.emplace (name, std::move (adapted)).first;
	}
	return it->second;
}

// Pieds de l'entablement, du fronton et de la cella passes par la grammaire
// differents, au bit, du pied de LayoutTemple sur les reglages du document
// (C-85, C-95, C-103), et nombre de pieds releves autre que 48c - 8 (anneau,
// triglyphes, regulae, mutules, deux corniches rampantes, comble), plus un avec
// la cella (cellaPieces), apres grammar.Derived (c).
std::vector<std::string> FootDifferences (const RecordingGrammar &grammar, const Case &c, const MonumentData &document)
{
	const double expected = LayoutTemple (MonumentTempleSettings (document)).entablatureFoot;
	std::vector<std::string> out;
	const std::size_t count = static_cast<std::size_t> (48 * c.columns - 8 + (c.cella == "in_antis" ? 1 : 0));
	if (grammar.feet->size () != count)
		out.push_back ("pieds : " + std::to_string (grammar.feet->size ()) + " au lieu de " + std::to_string (count));
	std::size_t apart = 0;
	for (double foot : *grammar.feet)
		apart += !SameBits (foot, expected);
	if (apart)
		out.push_back (std::to_string (apart) + " pieds differents de entablatureFoot");
	return out;
}

// Sortie qui releve les champs d'ancre avant de les transmettre.
class Recording : public PieceOutput
{
public:
	Recording (PieceOutput &inner, std::map<std::string, double> &anchors) : m_inner (inner), m_anchors (anchors) {}

	void Piece (const Mesh &piece, std::any tag) override { m_inner.Piece (piece, std::move (tag)); }
	void Anchor (const std::string &field, double value) override
	{
		m_anchors[field] = value;
		m_inner.Anchor (field, value);
	}
	void Object (std::any object) override { m_inner.Object (std::move (object)); }

private:
	PieceOutput                   &m_inner;
	std::map<std::string, double> &m_anchors;
};

// Sortie qui remplace la valeur des champs d'ancre presents dans `values`.
class Substituting : public PieceOutput
{
public:
	Substituting (PieceOutput &inner, const std::map<std::string, double> &values) : m_inner (inner), m_values (values) {}

	void Piece (const Mesh &piece, std::any tag) override { m_inner.Piece (piece, std::move (tag)); }
	void Anchor (const std::string &field, double value) override
	{
		const auto it = m_values.find (field);
		m_inner.Anchor (field, it == m_values.end () ? value : it->second);
	}
	void Object (std::any object) override { m_inner.Object (std::move (object)); }

private:
	PieceOutput                         &m_inner;
	const std::map<std::string, double> &m_values;
};

// ---------------------------------------------------------------------------
// Egalite au bit des cumuls de la krepis et des axes interieurs (C-79)
// ---------------------------------------------------------------------------

// Plus grands indices d'axe interieur : colonnes 12 au plus, flanc 25.
constexpr int kMaxFrontInterior = 10;
constexpr int kMaxFlankInterior = 23;

// Texte suivi d'un `let` par axe interieur : sondeAxeFacade<i> = axeFacade(i),
// i de 1 a kMaxFrontInterior, et sondeAxeFlanc<j> = axeFlanc(j), j de 1 a
// kMaxFlankInterior. L'Instance les evalue par les fonctions de la grammaire.
std::string WithAxisProbes (std::string text)
{
	if (!text.empty () && text.back () != '\n')
		text += '\n';
	for (int i = 1; i <= kMaxFrontInterior; ++i)
		text += "let sondeAxeFacade" + std::to_string (i) + " = axeFacade(" + std::to_string (i) + ")\n";
	for (int j = 1; j <= kMaxFlankInterior; ++j)
		text += "let sondeAxeFlanc" + std::to_string (j) + " = axeFlanc(" + std::to_string (j) + ")\n";
	return text;
}

// Valeurs globales de l'Instance differentes, au bit, de LayoutKrepis et de
// LayoutPeristyle des reglages du document : demi-cotes et cotes des assises
// (celles que la regle Degres passe a temple.krepisCourse), axes interieurs de
// chaque rangee (ceux que la regle Peristasis passe a temple.column). `tree`
// porte les sondes de WithAxisProbes.
std::vector<std::string> LayoutDifferences (const std::shared_ptr<const GrammarTree> &tree, const Case &c, const MonumentData &document)
{
	const Instance instance = Instantiate (tree, ParametersOf (c));
	std::vector<std::string> out;
	const auto compare = [&] (const std::string &name, double expected) {
		const auto it = instance.globals.find (name);
		if (it == instance.globals.end () || it->second.isString || !SameBits (it->second.number, expected))
			out.push_back (name);
	};

	const KrepisLayout krepis = LayoutKrepis (MonumentKrepisSettings (document));
	const char *const courses[] = {"Stylobate", "DeuxiemeDegre", "TroisiemeDegre", "Euthynteria"};
	constexpr std::size_t kCourses = sizeof courses / sizeof courses[0];
	if (krepis.steps.size () != kCourses)
		return {"assises : " + std::to_string (krepis.steps.size ())};
	for (std::size_t k = 0; k < kCourses; ++k)
	{
		compare (std::string ("demiLargeur") + courses[k], krepis.steps[k].halfWidth);
		compare (std::string ("demiProfondeur") + courses[k], krepis.steps[k].halfDepth);
		compare (std::string ("dessus") + courses[k], krepis.steps[k].zTop);
		if (k + 1 < kCourses)
			compare (std::string ("dessus") + courses[k + 1], krepis.steps[k].zBottom);
		else if (!SameBits (krepis.steps[k].zBottom, 0.0))
			out.push_back ("pied de l'euthynteria");
	}
	compare ("dessusStylobate", krepis.stylobateTop);

	// Colonnes de LayoutPeristyle : Front de 0 a front - 2, puis Right de 0 a
	// flank - 2 ; Back et Left reprennent les memes axes.
	const PeristyleLayout peristyle = LayoutPeristyle (MonumentPeristyleSettings (document));
	if (peristyle.front - 2 > kMaxFrontInterior || peristyle.flank - 2 > kMaxFlankInterior ||
	    peristyle.columns.size () != static_cast<std::size_t> (2 * (peristyle.front + peristyle.flank) - 4))
		return {"peristyle hors des sondes"};
	for (int i = 1; i <= peristyle.front - 2; ++i)
	{
		const PeristyleColumn &column = peristyle.columns[static_cast<std::size_t> (i)];
		if (column.side != PeristyleSide::Front || column.corner)
			out.push_back ("colonne Front " + std::to_string (i));
		compare ("sondeAxeFacade" + std::to_string (i), column.x);
	}
	for (int j = 1; j <= peristyle.flank - 2; ++j)
	{
		const PeristyleColumn &column = peristyle.columns[static_cast<std::size_t> (peristyle.front - 1 + j)];
		if (column.side != PeristyleSide::Right || column.corner)
			out.push_back ("colonne Right " + std::to_string (j));
		compare ("sondeAxeFlanc" + std::to_string (j), column.y);
	}
	return out;
}

// N7a (C-75) : cumuls de la krepis reassocies, memes termes.
std::string ReassociatedKrepisText ()
{
	std::string text = Mutated (V2Text (), "let dessusDeuxiemeDegre = dessusTroisiemeDegre + hauteurDeuxiemeDegre\n",
	                            "let dessusDeuxiemeDegre = hauteurEuthynteria + (hauteurTroisiemeDegre + hauteurDeuxiemeDegre)\n", 1);
	text = Mutated (text, "let dessusStylobate = dessusDeuxiemeDegre + hauteurStylobate\n",
	                "let dessusStylobate = hauteurEuthynteria + (hauteurTroisiemeDegre + (hauteurDeuxiemeDegre + hauteurStylobate))\n", 1);
	text = Mutated (text, "let demiLargeurTroisiemeDegre = demiLargeurDeuxiemeDegre + gironTroisiemeDegre\n",
	                "let demiLargeurTroisiemeDegre = demiLargeurStylobate + (gironDeuxiemeDegre + gironTroisiemeDegre)\n", 1);
	text = Mutated (text, "let demiLargeurEuthynteria = demiLargeurTroisiemeDegre + gironEuthynteria\n",
	                "let demiLargeurEuthynteria = demiLargeurStylobate + (gironDeuxiemeDegre + (gironTroisiemeDegre + gironEuthynteria))\n", 1);
	text = Mutated (text, "let demiProfondeurTroisiemeDegre = demiProfondeurDeuxiemeDegre + gironTroisiemeDegre\n",
	                "let demiProfondeurTroisiemeDegre = demiProfondeurStylobate + (gironDeuxiemeDegre + gironTroisiemeDegre)\n", 1);
	text = Mutated (text, "let demiProfondeurEuthynteria = demiProfondeurTroisiemeDegre + gironEuthynteria\n",
	                "let demiProfondeurEuthynteria = demiProfondeurStylobate + (gironDeuxiemeDegre + (gironTroisiemeDegre + gironEuthynteria))\n", 1);
	return text;
}

std::string Joined (const std::vector<std::string> &v)
{
	std::string out;
	for (const std::string &s : v)
		out += (out.empty () ? "" : ", ") + s;
	return out;
}

// Pied de l'entablement, du fronton et de la cella sans l'arrondi float de la
// hauteur des colonnes (N6, C-87, C-95, C-103) : aux huit sites du pied.
std::string WithoutFloatFoot () { return Mutated (V2Text (), "co.sommet", "hauteurColonne + kr.dessus", 8); }

// Appels des corniches rampantes (pour N9).
const char *const kFrontRaking = "    temple.rakingCornice(pd, \"Front\", co.sommet)\n";
const char *const kBackRaking = "    temple.rakingCornice(pd, \"Back\", co.sommet)\n";

// N9 (C-97) : corniches rampantes Front et Back echangees.
std::string SwappedRakingCornicesText ()
{
	return Mutated (V2Text (), std::string (kFrontRaking) + kBackRaking, std::string (kBackRaking) + kFrontRaking, 1);
}

// Axiome de la grammaire et ses variantes de N1 (C-97, C-105).
const char *const kAxiom = "Temple --> Krepis Peristyle Colonnes Entablement Fronton Cella Degres Peristasis AnneauEtOrnements "
                           "RampantsEtComble MursEtPorches\n";

// N1a : pieces du fronton emises avant celles de l'entablement.
std::string PedimentPiecesFirstText ()
{
	return Mutated (V2Text (), kAxiom,
	                "Temple --> Krepis Peristyle Colonnes Entablement Fronton Cella Degres Peristasis RampantsEtComble "
	                "AnneauEtOrnements MursEtPorches\n",
	                1);
}

// N1b : constructeur du fronton appele avant celui de l'entablement.
std::string PedimentBuiltFirstText ()
{
	return Mutated (V2Text (), kAxiom,
	                "Temple --> Krepis Peristyle Colonnes Fronton Entablement Cella Degres Peristasis AnneauEtOrnements "
	                "RampantsEtComble MursEtPorches\n",
	                1);
}

// N1c (C-105) : pieces de la cella emises avant celles du fronton.
std::string CellaPiecesFirstText ()
{
	return Mutated (V2Text (), kAxiom,
	                "Temple --> Krepis Peristyle Colonnes Entablement Fronton Cella Degres Peristasis AnneauEtOrnements "
	                "MursEtPorches RampantsEtComble\n",
	                1);
}

// Colonnes des porches (C-105 b) : la boucle retiree.
const char *const kPorchLoop = "    each p in temple.porchAxes(cl) : temple.porchColumn(ce, p) @ p\n";

std::string WithoutPorchColumnsText () { return Mutated (V2Text (), kPorchLoop, "", 1); }

// Motif P3 d'une adresse differente a la partie `k`.
std::string AddressAt (std::size_t k) { return "partie " + std::to_string (k) + " : adresse"; }

// Motif P3 de `n` parties au lieu de `expected`.
std::string PartsInsteadOf (std::size_t n, std::size_t expected)
{
	return "parties : " + std::to_string (n) + " au lieu de " + std::to_string (expected);
}

// Sortie qui ne transmet pas la piece d'adresse `dropped`.
class Dropping : public PieceOutput
{
public:
	Dropping (PieceOutput &inner, const TempleAddress &dropped) : m_inner (inner), m_dropped (dropped) {}

	void Piece (const Mesh &piece, std::any tag) override
	{
		const TempleAddress *a = std::any_cast<TempleAddress> (&tag);
		if (a && a->element == m_dropped.element && a->side == m_dropped.side && a->index == m_dropped.index)
			return;
		m_inner.Piece (piece, std::move (tag));
	}
	void Anchor (const std::string &field, double value) override { m_inner.Anchor (field, value); }
	void Object (std::any object) override { m_inner.Object (std::move (object)); }

private:
	PieceOutput        &m_inner;
	const TempleAddress m_dropped;
};

// Colonne de porche retiree (C-105 c) : le langage ne designe pas un element
// d'un `each` ; la bibliotheque ne transmet pas la colonne de rang 1 du porche
// Front.
std::shared_ptr<const GrammarTree> WithoutOnePorchColumn (const std::string &text)
{
	LibraryDeclaration l = TempleLibrary ();
	for (TerminalDeclaration &t : l.terminals)
		if (t.name == "porchColumn")
		{
			PiecesFunction f = t.pieces;
			t.pieces = [f] (const TerminalCall &call, PieceOutput &out) {
				Dropping dropping (out, TempleAddress {TempleElement::PorchColumn, PeristyleSide::Front, 1});
				f (call, dropping);
			};
		}
	auto registry = std::make_shared<LibraryRegistry> ();
	registry->Add (std::move (l));
	return LoadGrammar (text, "embedded:grammar_doric_temple.grammar", registry);
}

// Seuil de la porte, cle lue par la seule cella (C-101, C-105).
const char *const kThresholdProjectionKey = "    thresholdProjection  ";
const char *const kThresholdProjectionValue = "0.726 * M";
// Denominateur de l'ecart de la mutation propre a la cella (C-105).
const char *const kThresholdProjectionOffset = "262144";

// Linteau de la porte (C-104) : l'expression de la grammaire, puis distribuee.
const char *const kLintelHeight = "= 0.767 * (hautMur - hauteurSolNaos) ";
const char *const kDistributedLintelHeight = "= 0.767 * hautMur - 0.767 * hauteurSolNaos ";

// Nu du tympan, cle lue par le seul fronton (C-93, C-97).
const char *const kTympanumFaceKey = "    tympanumFace         ";
const char *const kTympanumFaceValue = "0.79 * M";
// Denominateur de l'ecart de la mutation propre au fronton (C-98).
const char *const kTympanumFaceOffset = "2097152";
const char *const kApexRiseKey = "    apexRise             ";
const char *const kApexRiseValue = "0.995 * (demiFacade + saillieCouronnement) / penteRampant";
// Cle non lue par la conversion (C-93) : temoin de l'instrument.
const char *const kRakingProjectionKey = "    rakingProjection     ";
const char *const kRakingProjectionValue = "1.0425 * M";

// Boucles de la frise et des regulae (pour l'ordre des ornements).
const char *const kFriezeLoop = "    each p in temple.frieze(en) : temple.triglyph(p, co.sommet)\n";
const char *const kRegulaeLoop = "    each p in temple.regulae(en) : temple.regula(p, co.sommet)\n";

// Regulae emises avant les triglyphes (C-87).
std::string RegulaeFirstText ()
{
	return Mutated (V2Text (), std::string (kFriezeLoop) + kRegulaeLoop, std::string (kRegulaeLoop) + kFriezeLoop, 1);
}

// N3 (C-87) : `let metope` decale d'1 ulp float relatif ; atteint la frise et
// les colonnes par l'entraxe.
std::string MetopeOffsetText () { return Mutated (V2Text (), "let metope = 1.5 * M\n", "let metope = 1.5 * M * (1 + 1 / 8388608)\n", 1); }

// Cle de bloc `key`, ecrite `key = valeur`, multipliee par (1 + 1 / `denominator`).
std::string KeyOffsetText (const std::string &key, const std::string &value, const std::string &denominator)
{
	return Mutated (V2Text (), key + " = " + value + " ", key + " = " + value + " * (1 + 1 / " + denominator + ") ", 1);
}

// Nu des metopes, cle lue par l'anneau seul et hors de l'entraxe, decale (C-89).
const char *const kMetopeFaceKey = "    metopeFace           ";
const char *const kMetopeFaceValue = "0.829 * M";
// Denominateur de l'ecart de la mutation propre a l'entablement (C-98).
const char *const kMetopeFaceOffset = "262144";
const char *const kRegulaProjectionKey = "    regulaProjection     ";
const char *const kRegulaProjectionValue = "1.032 * M";

// Textes des boucles du peristyle (pour N2).
const char *const kRightLoop = "    for j in 0 .. flanc - 2 : temple.column(co, if j == 0 then \"angle\" else \"courante\", \"Right\", j) @ (\n"
                               "        pe.axeXmax, if j == 0 then pe.axeYmin else axeFlanc(j), kr.dessus)\n";
const char *const kLeftLoop = "    for j in 0 .. flanc - 2 : temple.column(co, if j == 0 then \"angle\" else \"courante\", \"Left\", j) @ (\n"
                              "        pe.axeXmin, if j == 0 then pe.axeYmax else axeFlanc(flanc - 1 - j), kr.dessus)\n";

// Motif de ReferenceOf sur les sommets et les faces de `ref` et sur `parts`, ""
// si admises.
std::string ReferenceRefusal (const Reference &ref, const std::vector<TempleMeshPart> &parts)
{
	try
	{
		ReferenceOf (ref.vertices, ref.faces, parts);
	}
	catch (const std::logic_error &e)
	{
		return e.what ();
	}
	return {};
}

// ---------------------------------------------------------------------------
// Refus (P5, C-107, C-108)
// ---------------------------------------------------------------------------

// Issue d'un cas de R sur la voie .grammar (instanciation, puis derivation dans
// un puits) : "" si refuse dans la categorie et sur le sujet du cas, "accepte" si
// admis, sinon la difference.
std::string GrammarRefusalDifference (const std::shared_ptr<const GrammarTree> &tree, const temple_refusals::RefusedCase &r)
{
	try
	{
		MeshSink sink;
		Derive (Instantiate (tree, {{r.parameter, r.value}}), sink);
	}
	catch (const GrammarError &e)
	{
		const std::string expected = temple_refusals::CategoryName (r.category);
		if (CategoryId (e.Category ()) != expected || e.Subject () != r.subject)
			return std::string (CategoryId (e.Category ())) + " '" + e.Subject () + "' au lieu de " + expected + " '" + r.subject +
			       "' (" + e.what () + ")";
		return {};
	}
	catch (const std::exception &e)
	{
		return std::string ("exception hors de GrammarError : ") + e.what ();
	}
	return "accepte";
}

// Contrainte des colonnes paires (N8).
const char *const kEvenColumnsRequirement =
	"require colonnes % 2 == 0 : colonnes \"colonnes : nombre pair attendu (une colonne dans l'axe boucherait la porte)\"\n";

// Debord du toichobate (C-107) : la valeur de la grammaire, puis une valeur qui
// porte le toichobate au contact des colonnes de flanc (2,3 m au module 0,5).
const char *const kToichobateOverhang = "toichobateOverhang    = 0.193 * M ";
const char *const kWideToichobateOverhang = "toichobateOverhang    = 4.6 * M ";
const double      kWideToichobateOverhangValue = 4.6 * 0.5;

// Appel du constructeur de la cella.
const char *const kCellaCall = "Cella : cella == \"in_antis\" --> temple.cella(co) {\n";

// Ligne (depuis 1) de la premiere occurrence de `line` dans `text`, 0 si absente.
int LineOf (const std::string &text, const std::string &line)
{
	const std::size_t at = text.find (line);
	return at == std::string::npos ? 0 : 1 + static_cast<int> (std::count (text.begin (), text.begin () + static_cast<std::ptrdiff_t> (at), '\n'));
}

} // namespace

// Suite longue (C-110) : les references gardees par CachedReference servent a
// tous ses tests et sont liberees a sa fin, pas a la sortie du processus.
class TEST_cgarchi_shape_grammar_doric_temple_long : public ::testing::Test
{
protected:
	static void TearDownTestSuite () { ReferenceCache ().clear (); }
};

// ---------------------------------------------------------------------------
// Reference des mutations (C-127)
// ---------------------------------------------------------------------------

// La reference refuse des parties non contigues, sommets ou faces, meme quand
// la derniere partie finit le maillage (C-106 b).
TEST(TEST_cgarchi_shape_grammar_doric_temple, the_reference_refuses_parts_that_are_not_contiguous)
{
	const Reference ref = ReferenceMesh (Case {});
	ASSERT_GE(ref.parts.size (), 3u);
	ASSERT_GE(ref.parts[1].vertexCount, 1u);
	ASSERT_GE(ref.parts[1].faceCount, 1u);
	EXPECT_EQ(ReferenceRefusal (ref, ref.parts), "");
	std::vector<TempleMeshPart> vertexGap = ref.parts;
	++vertexGap[1].firstVertex;
	--vertexGap[1].vertexCount;
	EXPECT_EQ(ReferenceRefusal (ref, vertexGap), kPartsNotContiguous);
	std::vector<TempleMeshPart> faceGap = ref.parts;
	++faceGap[1].firstFace;
	--faceGap[1].faceCount;
	EXPECT_EQ(ReferenceRefusal (ref, faceGap), kPartsNotContiguous);
	std::vector<TempleMeshPart> shorter = ref.parts;
	shorter.pop_back ();
	EXPECT_EQ(ReferenceRefusal (ref, shorter), kPartsNotCovering);
}

// ---------------------------------------------------------------------------
// Mutations : chacune rouge (plan §9, critere de T4)
// ---------------------------------------------------------------------------

// Texte non mute, en fins de ligne LF comme les textes mutes (C-78).
TEST_F(TEST_cgarchi_shape_grammar_doric_temple_long, the_mutation_cases_are_green_on_the_grammar)
{
	EXPECT_EQ(RedCases (LfText (V2Text ()), [] (const Parity &p) { return !p.Equal (); }), 0);
}

// N2 : cotes Right et Left echanges.
TEST_F(TEST_cgarchi_shape_grammar_doric_temple_long, swapped_right_and_left_sides_are_red)
{
	std::string text = Mutated (V2Text (), kRightLoop, "@RIGHT@", 1);
	text = Mutated (text, kLeftLoop, kRightLoop, 1);
	text = Mutated (text, "@RIGHT@", kLeftLoop, 1);
	EXPECT_EQ(RedCases (text, [] (const Parity &p) { return !p.p1.empty (); }), 10);
}

// Marque d'angle sur le dernier element de chaque cote, et non le premier.
TEST_F(TEST_cgarchi_shape_grammar_doric_temple_long, a_corner_mark_on_the_last_column_of_each_side_is_red)
{
	std::string text = Mutated (V2Text (), "if i == 0 then \"angle\"", "if i == colonnes - 2 then \"angle\"", 2);
	text = Mutated (text, "if j == 0 then \"angle\"", "if j == flanc - 2 then \"angle\"", 2);
	EXPECT_EQ(RedCases (text, [] (const Parity &p) { return !p.p1.empty (); }), 10);
}

// N4 : une colonne retiree.
TEST_F(TEST_cgarchi_shape_grammar_doric_temple_long, a_missing_column_is_red)
{
	const std::string text = Mutated (V2Text (), "for i in 0 .. colonnes - 2 : temple.column(co, if i == 0 then \"angle\" else \"courante\", \"Front\"",
	                                  "for i in 0 .. colonnes - 3 : temple.column(co, if i == 0 then \"angle\" else \"courante\", \"Front\"", 1);
	EXPECT_EQ(RedCases (text, [] (const Parity &p) { return !p.p1.empty (); }), 10);
}

// N5 : adresse fausse, geometrie intacte ; P3 seul rougit.
TEST_F(TEST_cgarchi_shape_grammar_doric_temple_long, a_wrong_address_is_red_on_p3_only)
{
	const std::string text = Mutated (V2Text (), "\"Front\", i)", "\"Back\", i)", 1);
	EXPECT_EQ(RedCases (text, [] (const Parity &p) { return p.p1.empty () && p.p2.empty () && !p.p3.empty (); }), 10);
}

// N7 (C-75) : cumul des cotes de la krepis dans l'ordre inverse des hauteurs,
// du stylobate vers l'euthynteria.
TEST_F(TEST_cgarchi_shape_grammar_doric_temple_long, a_krepis_sum_in_reverse_order_is_red)
{
	const std::string text = Mutated (V2Text (),
	                                  "let dessusEuthynteria = 0 + hauteurEuthynteria\n"
	                                  "let dessusTroisiemeDegre = dessusEuthynteria + hauteurTroisiemeDegre\n"
	                                  "let dessusDeuxiemeDegre = dessusTroisiemeDegre + hauteurDeuxiemeDegre\n"
	                                  "let dessusStylobate = dessusDeuxiemeDegre + hauteurStylobate\n",
	                                  "let dessusEuthynteria = 0 + hauteurStylobate\n"
	                                  "let dessusTroisiemeDegre = dessusEuthynteria + hauteurDeuxiemeDegre\n"
	                                  "let dessusDeuxiemeDegre = dessusTroisiemeDegre + hauteurTroisiemeDegre\n"
	                                  "let dessusStylobate = dessusDeuxiemeDegre + hauteurEuthynteria\n",
	                                  1);
	EXPECT_EQ(RedCases (text, [] (const Parity &p) { return !p.p1.empty (); }), 10);
}

// Regulae emises avant les triglyphes (critere de T5) : memes sommets, dans un
// autre ordre (C-89).
TEST_F(TEST_cgarchi_shape_grammar_doric_temple_long, regulae_emitted_before_triglyphs_are_red)
{
	EXPECT_EQ(RedCases (RegulaeFirstText (), VerticesMoved), 10);
}

// N6 (C-87) : pied de l'entablement en hauteur + dessus, sans l'arrondi float
// de la hauteur des colonnes (EN10 contourne) ; seuls des sommets bougent (C-89).
TEST_F(TEST_cgarchi_shape_grammar_doric_temple_long, an_entablature_foot_without_the_float_rounding_is_red)
{
	EXPECT_EQ(RedCases (WithoutFloatFoot (), OnlyVerticesMoved), 10);
}

// N3 (C-6, C-87) : metope decalee d'1 ulp float relatif ; seuls des sommets
// bougent (C-89).
TEST_F(TEST_cgarchi_shape_grammar_doric_temple_long, a_metope_offset_by_one_float_ulp_is_red)
{
	EXPECT_EQ(RedCases (MetopeOffsetText (), OnlyVerticesMoved), 10);
}

// Nu des metopes multiplie par 1 + 2^-18, plus petit ecart de la grille 2^-23
// a 2^-17 (pas de 2) rouge sur les 10 cas (C-89, C-98) : la cle n'atteint que
// l'entablement. Rouge sur
// les familles 1 a 5, vert sur les familles 1 et 2 ; N3, qui deplace aussi les
// colonnes par l'entraxe, y rougit (controle de la comparaison restreinte).
// La base verte d'abord : sans elle, OnlyVerticesMoved n'est pas une preuve
// (C-106 a).
TEST_F(TEST_cgarchi_shape_grammar_doric_temple_long, a_metope_face_offset_is_red_on_the_entablature_only)
{
	ASSERT_EQ(RedCasesByCase (LfText (V2Text ()), MutationCases (), AnyCase ([] (const Parity &p) { return !p.Equal (); })), 0);
	const std::string text = KeyOffsetText (kMetopeFaceKey, kMetopeFaceValue, kMetopeFaceOffset);
	EXPECT_EQ(RedCases (text, OnlyVerticesMoved), 10);
	EXPECT_EQ(RedCasesOnColumns (text, [] (const Parity &p) { return !p.Equal (); }), 0);
	EXPECT_EQ(RedCasesOnColumns (MetopeOffsetText (), OnlyVerticesMoved), 10);
}

// N9 (C-97, C-98) : corniches rampantes Front et Back echangees ; memes nombres
// de sommets, de faces et de parties, premiere adresse differente a la premiere
// corniche rampante.
TEST_F(TEST_cgarchi_shape_grammar_doric_temple_long, swapped_front_and_back_raking_cornices_are_red)
{
	EXPECT_EQ(RedCasesByCase (SwappedRakingCornicesText (), MutationCases (),
	                          [] (const Case &c, const Parity &p) {
		                          return VerticesMoved (p) && p.p3 == AddressAt (EntablatureParts (c.columns));
	                          }),
	          10);
}

// N1a (C-97, C-98) : pieces du fronton emises avant celles de l'entablement ;
// premiere adresse differente a la premiere piece de l'entablement.
TEST_F(TEST_cgarchi_shape_grammar_doric_temple_long, pediment_pieces_emitted_before_the_entablature_are_red)
{
	EXPECT_EQ(RedCasesByCase (PedimentPiecesFirstText (), MutationCases (),
	                          [] (const Case &c, const Parity &p) { return VerticesMoved (p) && p.p3 == AddressAt (ColumnParts (c.columns)); }),
	          10);
}

// N1b (C-97, R-CTX) : constructeur du fronton avant celui de l'entablement ; le
// chargement est admis, la derivation refuse la lecture de `en` a sa ligne.
TEST(TEST_cgarchi_shape_grammar_doric_temple, a_pediment_built_before_the_entablature_is_refused_at_its_line)
{
	const std::string text = PedimentBuiltFirstText ();
	const std::string reading = "Fronton --> temple.pediment(en) {\n";
	const std::size_t at = text.find (reading);
	ASSERT_NE(at, std::string::npos);
	const int line = 1 + static_cast<int> (std::count (text.begin (), text.begin () + static_cast<std::ptrdiff_t> (at), '\n'));
	const std::shared_ptr<const GrammarTree> tree = Load (text);
	try
	{
		MeshSink sink;
		Derive (Instantiate (tree, ParametersOf (Case {})), sink);
		ADD_FAILURE () << "derivation admise";
	}
	catch (const GrammarError &e)
	{
		EXPECT_EQ(e.Category (), ErrorCategory::AncreAbsente);
		EXPECT_EQ(e.Subject (), "en");
		EXPECT_EQ(e.Line (), line);
		EXPECT_NE(std::string (e.what ()).find ("lue avant sa liaison"), std::string::npos) << e.what ();
	}
}

// Nu du tympan multiplie par 1 + 2^-21, plus petit ecart de la grille 2^-23 a
// 2^-17 (pas de 2) rouge sur les 10 cas (C-97, C-98) : la cle n'atteint que le
// fronton. Rouge sur les familles
// 1 a 5, vert sur les familles 1 a 4 ; le nu des metopes, qui ne deplace que
// l'entablement, y rougit (controle de la comparaison restreinte). La base
// verte d'abord (C-106 a).
TEST_F(TEST_cgarchi_shape_grammar_doric_temple_long, a_tympanum_face_offset_is_red_on_the_pediment_only)
{
	ASSERT_EQ(RedCasesByCase (LfText (V2Text ()), MutationCases (), AnyCase ([] (const Parity &p) { return !p.Equal (); })), 0);
	const std::string text = KeyOffsetText (kTympanumFaceKey, kTympanumFaceValue, kTympanumFaceOffset);
	EXPECT_EQ(RedCases (text, OnlyVerticesMoved), 10);
	EXPECT_EQ(RedCasesOnEntablature (text, [] (const Parity &p) { return !p.Equal (); }), 0);
	EXPECT_EQ(RedCasesOnEntablature (KeyOffsetText (kMetopeFaceKey, kMetopeFaceValue, kMetopeFaceOffset), OnlyVerticesMoved), 10);
}

// N1c (C-105) : pieces de la cella emises avant celles du fronton ; premiere
// adresse differente a la premiere corniche rampante.
TEST_F(TEST_cgarchi_shape_grammar_doric_temple_long, cella_pieces_emitted_before_the_pediment_are_red)
{
	EXPECT_EQ(RedCasesByCase (CellaPiecesFirstText (), CellaMutationCases (),
	                          [] (const Case &c, const Parity &p) {
		                          return VerticesMoved (p) && p.p3 == AddressAt (EntablatureParts (c.columns));
	                          }),
	          10);
}

// Colonnes des porches retirees (C-105 b) : quatre parties de moins.
TEST_F(TEST_cgarchi_shape_grammar_doric_temple_long, missing_porch_columns_are_red)
{
	EXPECT_EQ(RedCasesByCase (WithoutPorchColumnsText (), CellaMutationCases (),
	                          [] (const Case &c, const Parity &p) {
		                          return !p.p1.empty () && p.p3 == PartsInsteadOf (MeshParts (c) - 4, MeshParts (c));
	                          }),
	          10);
}

// Une colonne de porche retiree (critere de T7, C-105 c) : une partie de moins.
TEST_F(TEST_cgarchi_shape_grammar_doric_temple_long, a_missing_porch_column_is_red)
{
	EXPECT_EQ(RedCasesOfTree (WithoutOnePorchColumn (LfText (V2Text ())), CellaMutationCases (),
	                          [] (const Case &c, const Parity &p) {
		                          return !p.p1.empty () && p.p3 == PartsInsteadOf (MeshParts (c) - 1, MeshParts (c));
	                          }),
	          10);
}

// Seuil de la porte multiplie par 1 + 2^-18, plus petit ecart de la grille 2^-23
// a 2^-17 (pas de 2) rouge sur les 10 cas (C-105 d) : la cle n'atteint que la
// cella. Rouge sur le maillage entier, vert sur les familles 1 a 5 ; le nu du
// tympan, qui ne deplace que le fronton, y rougit (controle de la comparaison
// restreinte). La base verte d'abord, sur les cas de la cella (C-106 a).
TEST_F(TEST_cgarchi_shape_grammar_doric_temple_long, a_threshold_projection_offset_is_red_on_the_cella_only)
{
	ASSERT_EQ(RedCasesByCase (LfText (V2Text ()), CellaMutationCases (), AnyCase ([] (const Parity &p) { return !p.Equal (); })), 0);
	const std::string text = KeyOffsetText (kThresholdProjectionKey, kThresholdProjectionValue, kThresholdProjectionOffset);
	EXPECT_EQ(RedCasesByCase (text, CellaMutationCases (), AnyCase (OnlyVerticesMoved)), 10);
	EXPECT_EQ(RedCellaCasesOnPediment (text, [] (const Parity &p) { return !p.Equal (); }), 0);
	EXPECT_EQ(RedCellaCasesOnPediment (KeyOffsetText (kTympanumFaceKey, kTympanumFaceValue, kTympanumFaceOffset), OnlyVerticesMoved), 10);
}

// Instrument (C-105) : P1, P2, P3 des mutations de la cella sur les cas de
// mutation de la cella, sur le maillage entier et sur les familles 1 a 5 seules.
TEST_F(TEST_cgarchi_shape_grammar_doric_temple_long, DISABLED_measure_cella_mutation_diagnostics)
{
	const std::vector<std::pair<std::string, std::string>> texts = {
		{"N1c", CellaPiecesFirstText ()},
		{"colonnes des porches retirees", WithoutPorchColumnsText ()},
		{"thresholdProjection 2^-23", KeyOffsetText (kThresholdProjectionKey, kThresholdProjectionValue, "8388608")},
		{"thresholdProjection 2^-22", KeyOffsetText (kThresholdProjectionKey, kThresholdProjectionValue, "4194304")},
		{"thresholdProjection 2^-21", KeyOffsetText (kThresholdProjectionKey, kThresholdProjectionValue, "2097152")},
		{"thresholdProjection 2^-20", KeyOffsetText (kThresholdProjectionKey, kThresholdProjectionValue, "1048576")},
		{"thresholdProjection 2^-19", KeyOffsetText (kThresholdProjectionKey, kThresholdProjectionValue, "524288")},
		{"thresholdProjection 2^-18", KeyOffsetText (kThresholdProjectionKey, kThresholdProjectionValue, "262144")},
		{"thresholdProjection 2^-17", KeyOffsetText (kThresholdProjectionKey, kThresholdProjectionValue, "131072")},
		{"tympanumFace 2^-21", KeyOffsetText (kTympanumFaceKey, kTympanumFaceValue, kTympanumFaceOffset)},
	};
	const auto run = [] (const std::string &name, const std::shared_ptr<const GrammarTree> &all,
	                     const std::shared_ptr<const GrammarTree> &pediment) {
		int red = 0, redOnPediment = 0;
		for (const Case &c : CellaMutationCases ())
		{
			const Parity p = Derived (all, c, CachedReference (c));
			red += !p.p1.empty ();
			std::string restrictedText = "sans objet";
			if (pediment)
			{
				const Parity q = Derived (pediment, c, Head (CachedReference (c), PedimentParts (c.columns)));
				redOnPediment += !q.Equal ();
				restrictedText = Describe (q);
			}
			std::printf ("%s / %s : %s ; familles 1 a 5 : %s\n", name.c_str (), NameOf (c).c_str (), Describe (p).c_str (),
			             restrictedText.c_str ());
		}
		std::printf ("%s : P1 rouge sur %d cas sur 10 ; familles 1 a 5 rouges sur %d\n", name.c_str (), red, redOnPediment);
	};
	for (const auto &[name, text] : texts)
	{
		const bool restricted = name.rfind ("threshold", 0) == 0 || name.rfind ("tympanum", 0) == 0;
		run (name, Load (text), restricted ? Load (WithoutCellaPieces (text)) : nullptr);
	}
	run ("une colonne de porche retiree", WithoutOnePorchColumn (LfText (V2Text ())), nullptr);
}

// Instrument (C-97) : P1, P2, P3 des mutations du fronton sur les cas de
// mutation, sur les familles 1 a 5 et sur les familles 1 a 4 seules.
TEST_F(TEST_cgarchi_shape_grammar_doric_temple_long, DISABLED_measure_pediment_mutation_diagnostics)
{
	const std::vector<std::pair<std::string, std::string>> texts = {
		{"N9", SwappedRakingCornicesText ()},
		{"N1a", PedimentPiecesFirstText ()},
		{"tympanumFace 2^-23", KeyOffsetText (kTympanumFaceKey, kTympanumFaceValue, "8388608")},
		{"tympanumFace 2^-22", KeyOffsetText (kTympanumFaceKey, kTympanumFaceValue, "4194304")},
		{"tympanumFace 2^-21", KeyOffsetText (kTympanumFaceKey, kTympanumFaceValue, "2097152")},
		{"tympanumFace 2^-20", KeyOffsetText (kTympanumFaceKey, kTympanumFaceValue, "1048576")},
		{"tympanumFace 2^-17", KeyOffsetText (kTympanumFaceKey, kTympanumFaceValue, "131072")},
		{"apexRise 2^-23", KeyOffsetText (kApexRiseKey, kApexRiseValue, "8388608")},
		{"apexRise 2^-20", KeyOffsetText (kApexRiseKey, kApexRiseValue, "1048576")},
		{"apexRise 2^-17", KeyOffsetText (kApexRiseKey, kApexRiseValue, "131072")},
		{"rakingProjection 2^-10", KeyOffsetText (kRakingProjectionKey, kRakingProjectionValue, "1024")},
	};
	for (const auto &[name, text] : texts)
	{
		const std::shared_ptr<const GrammarTree> all = Load (text);
		const bool restricted = name != "N1a";
		const std::shared_ptr<const GrammarTree> entablature = restricted ? Load (WithoutPedimentPieces (text)) : nullptr;
		int red = 0, redOnEntablature = 0;
		for (const Case &c : MutationCases ())
		{
			const Parity p = Derived (all, c, CachedReference (c));
			red += !p.p1.empty ();
			std::string restrictedText = "sans objet";
			if (restricted)
			{
				const Parity q = Derived (entablature, c, Head (CachedReference (c), EntablatureParts (c.columns)));
				redOnEntablature += !q.Equal ();
				restrictedText = Describe (q);
			}
			std::printf ("%s / %s : %s ; familles 1 a 4 : %s\n", name.c_str (), NameOf (c).c_str (), Describe (p).c_str (),
			             restrictedText.c_str ());
		}
		std::printf ("%s : P1 rouge sur %d cas sur 10 ; familles 1 a 4 rouges sur %d\n", name.c_str (), red, redOnEntablature);
	}
}

// Instrument (C-89) : P1, P2, P3 de chaque mutation de l'entablement sur les cas
// de mutation, sur les familles 1 a 4 et sur les familles 1 et 2 seules.
TEST_F(TEST_cgarchi_shape_grammar_doric_temple_long, DISABLED_measure_entablature_mutation_diagnostics)
{
	const std::vector<std::pair<std::string, std::string>> texts = {
		{"ordre", RegulaeFirstText ()},
		{"N6", WithoutFloatFoot ()},
		{"N3", MetopeOffsetText ()},
		{"metopeFace 2^-23", KeyOffsetText (kMetopeFaceKey, kMetopeFaceValue, "8388608")},
		{"metopeFace 2^-22", KeyOffsetText (kMetopeFaceKey, kMetopeFaceValue, "4194304")},
		{"metopeFace 2^-21", KeyOffsetText (kMetopeFaceKey, kMetopeFaceValue, "2097152")},
		{"metopeFace 2^-20", KeyOffsetText (kMetopeFaceKey, kMetopeFaceValue, "1048576")},
		{"metopeFace 2^-19", KeyOffsetText (kMetopeFaceKey, kMetopeFaceValue, "524288")},
		{"metopeFace 2^-18", KeyOffsetText (kMetopeFaceKey, kMetopeFaceValue, "262144")},
		{"metopeFace 2^-17", KeyOffsetText (kMetopeFaceKey, kMetopeFaceValue, "131072")},
		{"metopeFace 2^-14", KeyOffsetText (kMetopeFaceKey, kMetopeFaceValue, "16384")},
		{"metopeFace 2^-10", KeyOffsetText (kMetopeFaceKey, kMetopeFaceValue, "1024")},
		{"regulaProjection 2^-23", KeyOffsetText (kRegulaProjectionKey, kRegulaProjectionValue, "8388608")},
		{"regulaProjection 2^-20", KeyOffsetText (kRegulaProjectionKey, kRegulaProjectionValue, "1048576")},
		{"regulaProjection 2^-17", KeyOffsetText (kRegulaProjectionKey, kRegulaProjectionValue, "131072")},
		{"regulaProjection 2^-14", KeyOffsetText (kRegulaProjectionKey, kRegulaProjectionValue, "16384")},
	};
	for (const auto &[name, text] : texts)
	{
		const std::shared_ptr<const GrammarTree> all = Load (text), columns = Load (WithoutEntablaturePieces (text));
		int red = 0, redOnColumns = 0;
		for (const Case &c : MutationCases ())
		{
			const Parity p = Derived (all, c, CachedReference (c));
			const Parity q = Derived (columns, c, Head (CachedReference (c), ColumnParts (c.columns)));
			red += !p.p1.empty ();
			redOnColumns += !q.Equal ();
			std::printf ("%s / %s : %s ; familles 1 et 2 : %s\n", name.c_str (), NameOf (c).c_str (), Describe (p).c_str (),
			             Describe (q).c_str ());
		}
		std::printf ("%s : P1 rouge sur %d cas sur 10 ; familles 1 et 2 rouges sur %d\n", name.c_str (), red, redOnColumns);
	}
}

// Instrument (C-87) : N6 sur les 140 cas admis ; la mutation de N3 portee sur la
// cle metopeWidth, que la conversion ne lit pas (Dt-39), sur les cas de mutation.
TEST_F(TEST_cgarchi_shape_grammar_doric_temple_long, DISABLED_measure_entablature_mutations)
{
	const std::shared_ptr<const GrammarTree> tree = Load (WithoutFloatFoot ());
	int red = 0, cases = 0, redM = 0;
	for (const Case &c : AdmittedCases ())
	{
		const Parity p = Derived (tree, c, ReferenceMesh (c));
		if (!p.p1.empty ())
		{
			++red;
			redM += cases < 50;
		}
		else
			std::printf ("vert : %s\n", NameOf (c).c_str ());
		++cases;
	}
	std::printf ("N6 : P1 rouge sur %d cas sur %d (M : %d sur 50)\n", red, cases, redM);
	const std::string key = Mutated (V2Text (), "metopeWidth           = metope ", "metopeWidth           = metope * (1 + 1 / 8388608) ", 1);
	std::printf ("cle metopeWidth decalee d'1 ulp float : %d cas rouges sur 10\n",
	             RedCases (key, [] (const Parity &p) { return !p.Equal (); }));
}

// Instrument (C-75) : cumuls de la krepis reassocies, memes termes ; nombre de
// cas rouges sur les 140 cas admis.
TEST_F(TEST_cgarchi_shape_grammar_doric_temple_long, DISABLED_measure_reassociated_krepis_sums)
{
	const std::shared_ptr<const GrammarTree> tree = Load (ReassociatedKrepisText ());
	int red = 0, cases = 0, moved = 0;
	for (const Case &c : AdmittedCases ())
	{
		++cases;
		const Instance a = Instantiate (V2 (), ParametersOf (c)), b = Instantiate (tree, ParametersOf (c));
		for (const char *name : {"dessusDeuxiemeDegre", "dessusStylobate", "demiLargeurTroisiemeDegre", "demiLargeurEuthynteria",
		                         "demiProfondeurTroisiemeDegre", "demiProfondeurEuthynteria"})
			if (!SameBits (a.globals.at (name).number, b.globals.at (name).number))
			{
				++moved;
				break;
			}
		const Parity p = Derived (tree, c, ReferenceMesh (c));
		if (!p.p1.empty ())
		{
			++red;
			std::printf ("rouge : %s : %s\n", NameOf (c).c_str (), Describe (p).c_str ());
		}
	}
	std::printf ("N7a : %d cas rouges sur %d ; %d cas dont un cumul double change\n", red, cases, moved);
}

// ---------------------------------------------------------------------------
// F-data
// ---------------------------------------------------------------------------

// Tables : 23 `let` de PO-7, 4 lectures des `let` de la cella, 125 cles
// scalaires des blocs.
TEST(TEST_cgarchi_shape_grammar_doric_temple, the_key_tables_have_their_sizes)
{
	EXPECT_EQ(LetKeys ().size (), 23u);
	EXPECT_EQ(CellaLetKeys ().size (), 4u);
	EXPECT_EQ(BlockKeys ().size (), 125u);
}

// Les `let` de PO-7 egaux au bit a leur cle du document fige, et les `let` lus
// par la cella a leurs cles (cella : cas in_antis), sur les 140 cas (C-128 a).
TEST(TEST_cgarchi_shape_grammar_doric_temple, every_shared_let_equals_its_key_of_the_document)
{
	if (!doric_temple_frozen::kFrozenPlatform)
		GTEST_SKIP () << doric_temple_frozen::kFrozenSkip;
	int cases = 0, compared = 0;
	for (const Case &c : AdmittedCases ())
	{
		const MonumentData &document = FrozenDocumentOf (c);
		EXPECT_EQ(Joined (LetDifferences (V2 (), c, document)), "") << NameOf (c);
		++cases;
		compared += document.present.cella ? 23 + 4 : 16;
	}
	EXPECT_EQ(cases, 140);
	EXPECT_EQ(compared, 70 * 27 + 70 * 16);
}

// Factorisation par M, interdite par la regle de reecriture (etude T3, 2.2).
TEST(TEST_cgarchi_shape_grammar_doric_temple, a_refactored_let_is_red)
{
	if (!doric_temple_frozen::kFrozenPlatform)
		GTEST_SKIP () << doric_temple_frozen::kFrozenSkip;
	const std::string text = Mutated (V2Text (), "let hautMur = hauteurColonne + hauteurArchitrave + hauteurFrise - 0.04 * M",
	                                  "let hautMur = (11.1 + 1.530 + 1.5 - 0.04) * M", 1);
	const std::shared_ptr<const GrammarTree> tree = Load (text);
	int red = 0;
	for (const Case &c : AdmittedCases ())
		if (!LetDifferences (tree, c, FrozenDocumentOf (c)).empty ())
			++red;
	EXPECT_GE(red, 1);
	std::printf ("hautMur factorise par M : %d cas rouges sur 140\n", red);
}

// Blocs krepis, peristyle, columns, entablature, pediment et cella de
// l'adaptateur egaux au document fige (C-86, C-96, C-104, C-128 a), sur les 140
// cas ; une derivation sans pieces par cas (C-90).
TEST(TEST_cgarchi_shape_grammar_doric_temple, every_block_equals_the_frozen_document)
{
	if (!doric_temple_frozen::kFrozenPlatform)
		GTEST_SKIP () << doric_temple_frozen::kFrozenSkip;
	const RecordingGrammar grammar {std::string (V2Text ())};
	int cases = 0;
	for (const Case &c : AdmittedCases ())
	{
		++cases;
		grammar.Derived (c);
		EXPECT_EQ(Joined (BlockDifferences (grammar, FrozenDocumentOf (c))), "") << NameOf (c);
	}
	EXPECT_EQ(cases, 140);
}

// Pied passe a l'anneau, aux triglyphes, aux regulae, aux mutules, aux corniches
// rampantes, au comble et aux pieces de la cella egal au bit a entablatureFoot
// de LayoutTemple sur les reglages du document adapte (C-85, C-95, C-103,
// C-128 b), sur les 140 cas ; une derivation sans pieces par cas (C-90).
TEST(TEST_cgarchi_shape_grammar_doric_temple, every_entablature_foot_equals_the_layout_of_the_adapted_document)
{
	const RecordingGrammar grammar {std::string (V2Text ())};
	int cases = 0;
	for (const Case &c : AdmittedCases ())
	{
		++cases;
		const MonumentData &document = AdaptedDocumentOf (c);
		grammar.Derived (c);
		EXPECT_EQ(Joined (FootDifferences (grammar, c, document)), "") << NameOf (c);
	}
	EXPECT_EQ(cases, 140);
}

// Reecriture fautive de l'etude T3 (paragraphe 8, etape 6) : l'arbre change.
TEST(TEST_cgarchi_shape_grammar_doric_temple, a_rewritten_tree_is_red)
{
	if (!doric_temple_frozen::kFrozenPlatform)
		GTEST_SKIP () << doric_temple_frozen::kFrozenSkip;
	const RecordingGrammar grammar (
	    Mutated (V2Text (), "entasisHeight         = 0.43 * hauteurColonne", "entasisHeight         = 0.43 * 11.1 * M", 1));
	int red = 0;
	for (const Case &c : AdmittedCases ())
	{
		grammar.Derived (c);
		if (!BlockDifferences (grammar, FrozenDocumentOf (c)).empty ())
			++red;
	}
	EXPECT_GE(red, 1);
	std::printf ("0.43 * 11.1 * M : %d cas rouges sur 140\n", red);
}

// Cle composee de l'entablement factorisee par M (C-86) : l'arbre change.
TEST(TEST_cgarchi_shape_grammar_doric_temple, a_refactored_entablature_key_is_red)
{
	if (!doric_temple_frozen::kFrozenPlatform)
		GTEST_SKIP () << doric_temple_frozen::kFrozenSkip;
	const RecordingGrammar grammar (Mutated (V2Text (), "architraveFaceHeight  = hauteurArchitrave - hauteurTenia - hauteurRegula - hauteurGouttes",
	                                         "architraveFaceHeight  = (1.530 - 0.134 - 0.110 - 0.045) * M", 1));
	int red = 0;
	for (const Case &c : AdmittedCases ())
	{
		grammar.Derived (c);
		if (!BlockDifferences (grammar, FrozenDocumentOf (c)).empty ())
			++red;
	}
	EXPECT_GE(red, 1);
	std::printf ("architraveFaceHeight factorisee par M : %d cas rouges sur 140\n", red);
}

// Hauteur du faite reassociee (C-96) : un quotient puis un produit au lieu d'un
// produit puis un quotient ; l'arbre change.
TEST(TEST_cgarchi_shape_grammar_doric_temple, a_reassociated_apex_rise_is_red)
{
	if (!doric_temple_frozen::kFrozenPlatform)
		GTEST_SKIP () << doric_temple_frozen::kFrozenSkip;
	const RecordingGrammar grammar (Mutated (V2Text (), std::string (kApexRiseKey) + " = " + kApexRiseValue + " ",
	                                         std::string (kApexRiseKey) + " = 0.995 / penteRampant * (demiFacade + saillieCouronnement) ", 1));
	int red = 0;
	for (const Case &c : AdmittedCases ())
	{
		grammar.Derived (c);
		if (!BlockDifferences (grammar, FrozenDocumentOf (c)).empty ())
			++red;
	}
	EXPECT_GE(red, 1);
	std::printf ("apexRise reassociee : %d cas rouges sur 140\n", red);
}

// Linteau de la porte distribue (C-104) : deux produits et une difference au
// lieu d'une difference et d'un produit ; l'arbre change. Seuls les cas avec
// cella portent la cle.
TEST(TEST_cgarchi_shape_grammar_doric_temple, a_distributed_lintel_height_is_red)
{
	if (!doric_temple_frozen::kFrozenPlatform)
		GTEST_SKIP () << doric_temple_frozen::kFrozenSkip;
	const RecordingGrammar grammar (Mutated (V2Text (), kLintelHeight, kDistributedLintelHeight, 1));
	int red = 0, cases = 0;
	for (const Case &c : AdmittedCases ())
	{
		if (c.cella != "in_antis")
			continue;
		++cases;
		grammar.Derived (c);
		const std::string differences = Joined (BlockDifferences (grammar, FrozenDocumentOf (c)));
		if (differences == "cella.lintelHeight")
			++red;
		else if (!differences.empty ())
			ADD_FAILURE () << NameOf (c) << " : " << differences;
	}
	EXPECT_EQ(cases, 70);
	EXPECT_GE(red, 1);
	std::printf ("lintelHeight distribuee : %d cas rouges sur 70\n", red);
}

// ---------------------------------------------------------------------------
// Egalite au bit du pied de l'entablement (C-85)
// ---------------------------------------------------------------------------

// L'egalite au bit du pied est comparee par
// every_entablature_foot_equals_the_layout_of_the_adapted_document.

// N6 (C-87) : rouge au bit sur chacun des 140 cas, hauteur des colonnes
// representable en float ou non (C-89).
TEST(TEST_cgarchi_shape_grammar_doric_temple, an_entablature_foot_without_the_float_rounding_is_red_at_the_bit)
{
	const RecordingGrammar grammar (WithoutFloatFoot ());
	int red = 0;
	for (const Case &c : AdmittedCases ())
	{
		const MonumentData &document = AdaptedDocumentOf (c);
		grammar.Derived (c);
		if (!FootDifferences (grammar, c, document).empty ())
			++red;
	}
	EXPECT_EQ(red, 140);
	std::printf ("N6 au bit : %d cas rouges sur 140\n", red);
}

// ---------------------------------------------------------------------------
// Egalite au bit des cumuls de la krepis et des axes interieurs (C-79)
// ---------------------------------------------------------------------------

// Demi-cotes et cotes des assises, axes interieurs de chaque rangee : valeurs de
// l'Instance egales au bit a LayoutKrepis et LayoutPeristyle des reglages du
// document adapte (C-128 b), sur les 140 cas.
TEST(TEST_cgarchi_shape_grammar_doric_temple, krepis_sums_and_inner_axes_equal_the_layouts_at_the_bit)
{
	const std::shared_ptr<const GrammarTree> tree = Load (WithAxisProbes (std::string (V2Text ())));
	int cases = 0;
	for (const Case &c : AdmittedCases ())
	{
		++cases;
		EXPECT_EQ(Joined (LayoutDifferences (tree, c, AdaptedDocumentOf (c))), "") << NameOf (c);
	}
	EXPECT_EQ(cases, 140);
}

// N7a (C-75) : invisible a la parite apres arrondi float, rouge au bit.
TEST(TEST_cgarchi_shape_grammar_doric_temple, reassociated_krepis_sums_are_red_at_the_bit)
{
	const std::shared_ptr<const GrammarTree> tree = Load (WithAxisProbes (ReassociatedKrepisText ()));
	int red = 0;
	for (const Case &c : AdmittedCases ())
		if (!LayoutDifferences (tree, c, AdaptedDocumentOf (c)).empty ())
			++red;
	EXPECT_GE(red, 1);
	std::printf ("N7a au bit : %d cas rouges sur 140\n", red);
}

// Axes interieurs calcules par deux produits au lieu d'un : rouges au bit.
TEST(TEST_cgarchi_shape_grammar_doric_temple, redistributed_inner_axes_are_red_at_the_bit)
{
	std::string text = Mutated (V2Text (), "let axeFacade(k) = (k - 0.5 * (colonnes - 1)) * entraxe",
	                            "let axeFacade(k) = k * entraxe - 0.5 * (colonnes - 1) * entraxe", 1);
	text = Mutated (text, "let axeFlanc(k) = (k - 0.5 * (flanc - 1)) * entraxe", "let axeFlanc(k) = k * entraxe - 0.5 * (flanc - 1) * entraxe", 1);
	const std::shared_ptr<const GrammarTree> tree = Load (WithAxisProbes (text));
	int red = 0;
	for (const Case &c : AdmittedCases ())
		if (!LayoutDifferences (tree, c, AdaptedDocumentOf (c)).empty ())
			++red;
	EXPECT_GE(red, 1);
	std::printf ("axes redistribues au bit : %d cas rouges sur 140\n", red);
}

// ---------------------------------------------------------------------------
// Axes d'angle (C-70)
// ---------------------------------------------------------------------------

// Les champs du peristyle sont, au bit, les axes d'angle de LayoutPeristyle,
// distincts des axes sans contraction.
TEST(TEST_cgarchi_shape_grammar_doric_temple, the_peristyle_anchors_are_the_corner_axes)
{
	const Case c;
	const MonumentData &document = AdaptedDocumentOf (c);
	const PeristyleLayout layout = LayoutPeristyle (MonumentPeristyleSettings (document));

	auto anchors = std::make_shared<std::map<std::string, double>> ();
	LibraryDeclaration l = TempleLibrary ();
	for (TerminalDeclaration &t : l.terminals)
		if (t.name == "peristyle")
		{
			PiecesFunction f = t.pieces;
			t.pieces = [f, anchors] (const TerminalCall &call, PieceOutput &out) {
				Recording recording (out, *anchors);
				f (call, recording);
			};
		}
	auto registry = std::make_shared<LibraryRegistry> ();
	registry->Add (std::move (l));
	MeshSink sink;
	Derive (Instantiate (LoadGrammar (V2Text (), "embedded:grammar_doric_temple.grammar", registry), ParametersOf (c)), sink);

	ASSERT_EQ(anchors->size (), 4u);
	EXPECT_TRUE(SameBits (anchors->at ("axeXmin"), layout.columns.front ().x));
	EXPECT_TRUE(SameBits (anchors->at ("axeXmax"), layout.halfWidth));
	EXPECT_TRUE(SameBits (anchors->at ("axeYmin"), layout.columns.front ().y));
	EXPECT_TRUE(SameBits (anchors->at ("axeYmax"), layout.halfDepth));
	EXPECT_NE(layout.halfWidth, 0.5 * (layout.front - 1) * layout.frontSpacing);
	EXPECT_NE(layout.halfDepth, 0.5 * (layout.flank - 1) * layout.flankSpacing);
}

// Instrument (C-70) : axe d'angle fusionne, std::fma ((n - 2) - 0.5 (n - 1), s, a),
// un arrondi au lieu des deux de RowAxis (n - 2, n, s) + a. Compte, par rangee
// (colonnes, module) et par cote, les axes `double` qui changent ; puis les cas
// dont P1 rougit quand la grammaire lit les axes fusionnes dans les ancres du
// peristyle, contre la reference a deux arrondis.
TEST_F(TEST_cgarchi_shape_grammar_doric_temple_long, DISABLED_measure_fused_corner_axes)
{
	const auto separate = [] (int n, double s, double a) {
		const double product = ((n - 2) - 0.5 * (n - 1)) * s;
		return product + a;
	};
	const auto fused = [] (int n, double s, double a) { return std::fma ((n - 2) - 0.5 * (n - 1), s, a); };

	auto values = std::make_shared<std::map<std::string, double>> ();
	LibraryDeclaration l = TempleLibrary ();
	for (TerminalDeclaration &t : l.terminals)
		if (t.name == "peristyle")
		{
			PiecesFunction f = t.pieces;
			t.pieces = [f, values] (const TerminalCall &call, PieceOutput &out) {
				Substituting substituting (out, *values);
				f (call, substituting);
			};
		}
	auto registry = std::make_shared<LibraryRegistry> ();
	registry->Add (std::move (l));
	const std::shared_ptr<const GrammarTree> tree = LoadGrammar (std::string (V2Text ()), "embedded:grammar_doric_temple.grammar", registry);

	// Controle de l'instrument : des ancres decalees d'un ecart visible en float
	// rougissent P1.
	{
		const Case c;
		const PeristyleLayout layout = LayoutPeristyle (MonumentPeristyleSettings (AdaptedDocumentOf (c)));
		const double x = layout.halfWidth * (1 + 0x1p-20), y = layout.halfDepth * (1 + 0x1p-20);
		*values = {{"axeXmin", -x}, {"axeXmax", x}, {"axeYmin", -y}, {"axeYmax", y}};
		EXPECT_FALSE(Derived (tree, c, ReferenceMesh (c)).p1.empty ()) << "ancres substituees sans effet sur P1";
	}

	int cases = 0, rows = 0, separateApart = 0, fusedApart = 0, red = 0, casesMoved = 0;
	for (const Case &c : AdmittedCases ())
	{
		++cases;
		const PeristyleSettings s = MonumentPeristyleSettings (AdaptedDocumentOf (c));
		const PeristyleLayout layout = LayoutPeristyle (s);
		const double x = fused (s.front, s.frontSpacing, s.frontCornerSpacing);
		const double y = fused (s.flank, s.flankSpacing, s.flankCornerSpacing);
		if (c.cella == "aucune")
		{
			rows += 2;
			separateApart += !SameBits (separate (s.front, s.frontSpacing, s.frontCornerSpacing), layout.halfWidth);
			separateApart += !SameBits (separate (s.flank, s.flankSpacing, s.flankCornerSpacing), layout.halfDepth);
			for (const auto &[side, axis, reference] : {std::make_tuple ("facade", x, layout.halfWidth), std::make_tuple ("flanc", y, layout.halfDepth)})
				if (!SameBits (axis, reference))
				{
					++fusedApart;
					std::printf ("rangee %d / %s, %s : %.17g au lieu de %.17g\n", c.columns, c.module.c_str (), side, axis, reference);
				}
		}
		if (!SameBits (x, layout.halfWidth) || !SameBits (y, layout.halfDepth))
			++casesMoved;
		*values = {{"axeXmin", -x}, {"axeXmax", x}, {"axeYmin", -y}, {"axeYmax", y}};
		const Parity p = Derived (tree, c, ReferenceMesh (c));
		if (!p.p1.empty ())
		{
			++red;
			std::printf ("rouge : %s : %s\n", NameOf (c).c_str (), Describe (p).c_str ());
		}
	}
	EXPECT_EQ(separateApart, 0) << "deux arrondis separes : l'axe de LayoutPeristyle";
	std::printf ("axe d'angle fusionne : %d rangees sur %d changent en double ; %d cas sur %d a un axe change ; P1 rouge sur %d cas\n",
	             fusedApart, rows, casesMoved, cases, red);
}

// ---------------------------------------------------------------------------
// Refus (P5, N8, C-107, C-108)
// ---------------------------------------------------------------------------

// P5 (plan, section 4) : les 17 cas de R refuses dans la categorie et sur le
// sujet de la table (C-108).
TEST(TEST_cgarchi_shape_grammar_doric_temple, every_refused_case_is_refused_in_its_category_on_its_subject)
{
	int cases = 0;
	for (const temple_refusals::RefusedCase &r : temple_refusals::RefusedCorpus ())
	{
		++cases;
		EXPECT_EQ(GrammarRefusalDifference (V2 (), r), "") << r.parameter << " = " << r.value;
	}
	EXPECT_EQ(cases, 17);
}

// N8 (plan, section 9) : sans `require colonnes % 2 == 0`, la voie .grammar
// admet colonnes = 5, instanciation et derivation ; P5 rougit sur ce cas. Une
// categorie attendue fausse est vue elle aussi.
TEST(TEST_cgarchi_shape_grammar_doric_temple, a_grammar_without_the_even_columns_requirement_is_red_on_p5)
{
	const temple_refusals::RefusedCase five {"colonnes", "5", temple_refusals::Category::Requirement, "colonnes"};
	EXPECT_EQ(GrammarRefusalDifference (V2 (), five), "");
	EXPECT_EQ(GrammarRefusalDifference (Load (Mutated (V2Text (), kEvenColumnsRequirement, "", 1)), five), "accepte");
	const temple_refusals::RefusedCase notANumber {"module", "nan", temple_refusals::Category::ParameterDomain, "module"};
	EXPECT_EQ(GrammarRefusalDifference (V2 (), notANumber).rfind ("parametre-type 'module' au lieu de parametre-domaine 'module'", 0), 0u)
		<< GrammarRefusalDifference (V2 (), notANumber);
}

// Cella au contact des colonnes du peristyle (C-107) : refusee par son
// constructeur, a la ligne de `temple.cella(co)`, avant toute piece, avec le
// motif de la voie monument sur la meme valeur.
TEST(TEST_cgarchi_shape_grammar_doric_temple, a_cella_touching_a_column_is_refused_by_its_constructor_before_any_piece)
{
	const std::string text = Mutated (V2Text (), kToichobateOverhang, kWideToichobateOverhang, 1);
	const int line = LineOf (text, kCellaCall);
	ASSERT_GT(line, 0);

	MonumentData document = AdaptedDocumentOf (Case {});
	document.cella.toichobateOverhang.value = kWideToichobateOverhangValue;
	std::string monument = "construit";
	try
	{
		BuildMonumentMesh (document);
	}
	catch (const std::invalid_argument &e)
	{
		monument = e.what ();
	}
	EXPECT_NE(monument.find ("place le toichobate au contact d'une colonne du peristyle"), std::string::npos) << monument;

	MeshSink sink;
	try
	{
		Derive (Instantiate (Load (text), ParametersOf (Case {})), sink);
		ADD_FAILURE () << "derivation admise";
	}
	catch (const GrammarError &e)
	{
		const std::string what = e.what ();
		const std::size_t motif = what.find (" : ");
		EXPECT_EQ(e.Category (), ErrorCategory::Primitive);
		EXPECT_EQ(e.Subject (), "temple.cella");
		EXPECT_EQ(e.Line (), line);
		EXPECT_EQ(motif == std::string::npos ? what : what.substr (motif + 3), monument);
	}
	EXPECT_EQ(sink.VertexCount (), 0u);
	EXPECT_EQ(sink.Parts ().size (), 0u);
}

// ---------------------------------------------------------------------------
// Sensibilite (plan, section 9, remarque d'instrument)
// ---------------------------------------------------------------------------

// Instrument (C-111) : `let metope` multiplie par 1 + 2^-52 (1 a 2 ulp double),
// P1 sur les 50 cas de M ; une mesure, pas un critere.
TEST_F(TEST_cgarchi_shape_grammar_doric_temple_long, DISABLED_measure_double_ulp_sensitivity)
{
	const std::shared_ptr<const GrammarTree> tree =
		Load (Mutated (V2Text (), "let metope = 1.5 * M\n", "let metope = 1.5 * M * (1 + 1 / 4503599627370496)\n", 1));
	const std::vector<Case> admitted = AdmittedCases ();
	int red = 0;
	for (std::size_t i = 0; i < 50; ++i)
	{
		const Parity p = Derived (tree, admitted[i], ReferenceMesh (admitted[i]));
		red += !p.p1.empty ();
		std::printf ("%s : %s\n", NameOf (admitted[i]).c_str (), Describe (p).c_str ());
	}
	std::printf ("metope a 1 ulp double : P1 rouge sur %d cas sur 50\n", red);
}
