#pragma once

// ============================================================================
//  Noyau des grammaires de formes : declarations des bibliotheques (registre)
// ============================================================================
//
// Une bibliotheque est une declaration C++ : son nom (celui que la grammaire
// cite par `uses`) et ses terminaux. Chaque terminal declare :
//
//   - sa sorte : Pieces (une etape, qui emet des pieces dans le puits et peut
//     rendre un enregistrement d'ancres) ou Sequence (parcourue par `each`, qui
//     rend une suite de reperes) ;
//   - les genres de ses arguments positionnels, et pour un argument objet, son
//     type ;
//   - ses arguments nommes : cle, unite attendue, requis ou non, formes admises
//     (specification [A-9]) ;
//   - les champs de son enregistrement d'ancres ;
//   - le type de l'objet qu'il rend, s'il en rend un (specification [A-8]) ;
//   - son implementation.
//
// Le chargeur (shape_grammar_core_language.h) lit les declarations ; la
// derivation (shape_grammar_core.h) appelle les implementations.
//
// Un objet est une valeur opaque d'un type declare par une bibliotheque, local
// a elle : le type "entablature" de la bibliotheque "temple" est
// "temple.entablature". Le noyau ne le voit que comme un std::any ; la
// bibliotheque le rend immuable (std::shared_ptr<const X>) et ne le met jamais
// dans l'etiquette d'une piece, pour qu'aucun objet ne survive a la derivation.
//
// Le noyau n'inclut aucun en-tete de domaine (classical_*, gothic_*) : les
// bibliotheques de domaine sont declarees hors du noyau.
//
// ============================================================================

#include <any>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <variant>
#include <vector>

class Mesh;

namespace cgarchi::shape_grammar
{

// Genres statiques des valeurs (specification, paragraphe 5). Object : objet de
// bibliotheque, argument positionnel de terminal seulement [A-8].
enum class Genre { Num, Str, Frame, Object };

// Unites admises d'un argument nomme (specification, paragraphe 5).
bool IsArgumentUnit (const std::string &unit);

// ---------------------------------------------------------------------------
// Reperes et formes (specification, paragraphe 8.1)
// ---------------------------------------------------------------------------

struct Translation
{
	double x = 0.0, y = 0.0, z = 0.0;
};

// Repere : une translation, dans les axes du monde (la rotation n'est pas
// construite). `identity` ne vaut que pour le repere de l'axiome. `payload` est
// la charge d'un element de suite, que le noyau n'inspecte pas ; une composition
// ne la reporte pas.
struct Frame
{
	Translation t;
	bool        identity = true;
	std::any    payload;
};

// composer (courant, t) : t exactement si `current` est l'identite, sinon une
// addition double par composante, operandes dans cet ordre. Le resultat n'est
// jamais l'identite.
Frame Compose (const Frame &current, const Translation &t);

// Sorte de forme 3D : son repere.
struct Volume
{
	Frame frame;
};

// Sorte d'une forme. Une variante, pour que d'autres sortes s'ajoutent comme
// alternatives.
using Shape = std::variant<Volume>;

// ---------------------------------------------------------------------------
// Appel d'un terminal
// ---------------------------------------------------------------------------

enum class ArgumentForm { Expr, Missing, Series, Polygon };

// Argument nomme evalue.
struct NamedValue
{
	ArgumentForm             form = ArgumentForm::Expr;
	std::string              unit;
	std::vector<double>      values;   // Expr : une valeur ; Series : la suite ; Polygon : u
	std::vector<double>      h;        // Polygon
	std::vector<std::string> kinds;    // Series
	bool                     convention = false;
	std::vector<std::string> sources;  // identifiants, ordre du texte
	int                      line = 0; // ligne de la cle
};

// Argument positionnel evalue, du genre declare.
struct PositionalValue
{
	Genre       genre = Genre::Num;
	double      number = 0.0;
	std::string string;
	Frame       frame;
	std::any    object;   // Object : l'objet lie a l'ancre nommee
};

// `context` : contexte de la derivation (specification [A-10]), le meme objet
// pour chaque terminal d'une derivation, jamais nul pendant elle. Le noyau ne
// le lit ni ne l'ecrit ; une bibliotheque y lit ses entrees et y ecrit ses
// sorties. Vide si l'hote n'en donne pas. Le pointeur n'est valide que pendant
// l'appel du terminal : un terminal ne le conserve pas (ni dans un objet, ni
// dans l'etiquette d'une piece, ni dans un etat de la bibliotheque).
struct TerminalCall
{
	std::string                       terminal;   // "bibliotheque.terminal"
	int                               line = 0, column = 0;
	Shape                             shape;      // sorte et repere du terminal
	std::vector<PositionalValue>      positional;
	std::map<std::string, NamedValue> named;      // arguments donnes seulement
	std::any                         *context = nullptr;
};

// Sortie d'un terminal de pieces.
class PieceOutput
{
public:
	virtual ~PieceOutput () = default;
	// Piece construite dans le repere du terminal (sommets locaux) ; `tag` est
	// l'etiquette de la piece, opaque pour le noyau.
	virtual void Piece (const Mesh &piece, std::any tag) = 0;
	// Valeur d'un champ d'ancre declare, avec l'arrondi du producteur.
	virtual void Anchor (const std::string &field, double value) = 0;
	// Objet du type declare par le terminal, une fois par execution, non vide.
	virtual void Object (std::any object) = 0;
};

// Element d'une suite : translation dans le repere du monde, charge opaque.
struct SequenceElement
{
	Translation t;
	std::any    payload;
};

using PiecesFunction = std::function<void (const TerminalCall &, PieceOutput &)>;
using SequenceFunction = std::function<std::vector<SequenceElement> (const TerminalCall &)>;

// ---------------------------------------------------------------------------
// Declarations
// ---------------------------------------------------------------------------

struct NamedParameter
{
	std::string               key;
	std::string               unit;            // m, 1, ratio, deg
	bool                      required = true;
	std::vector<ArgumentForm> forms = {ArgumentForm::Expr};   // formes admises, non vide [A-9]

	bool Admits (ArgumentForm form) const;
};

// Argument positionnel declare : son genre et, pour un objet, son type (nom
// sans prefixe, local a la bibliotheque).
struct PositionalParameter
{
	Genre       genre = Genre::Num;
	std::string object;

	PositionalParameter (Genre g) : genre (g) {}
	PositionalParameter (Genre g, std::string type) : genre (g), object (std::move (type)) {}
};

// Argument positionnel objet du type `type` de la meme bibliotheque.
inline PositionalParameter ObjectParameter (std::string type) { return {Genre::Object, std::move (type)}; }

struct TerminalDeclaration
{
	enum class Kind { Pieces, Sequence };

	std::string                      name;          // sans prefixe
	Kind                             kind = Kind::Pieces;
	std::vector<PositionalParameter> positional;
	std::vector<NamedParameter>      named;         // Pieces seulement
	std::vector<std::string>         anchorFields;  // Pieces seulement
	std::string                      object;        // Pieces seulement ; type de l'objet rendu, vide sinon
	PiecesFunction                   pieces;        // Pieces ; vide : declaration seule
	SequenceFunction                 sequence;      // Sequence ; vide : declaration seule

	const NamedParameter *FindNamed (const std::string &key) const;
	bool                  HasAnchorField (const std::string &field) const;
};

struct LibraryDeclaration
{
	std::string                      name;
	std::vector<TerminalDeclaration> terminals;

	const TerminalDeclaration *Find (const std::string &terminal) const;
};

class LibraryRegistry
{
public:
	// Leve std::invalid_argument si la declaration est incoherente : nom de
	// bibliotheque, de terminal, de cle ou de champ qui n'est pas un identifiant
	// (ou qui est un mot reserve), nom repete, unite hors de m 1 ratio deg,
	// cle sans forme admise ou a forme repetee, terminal de suite avec
	// arguments nommes, champs d'ancre, objet ou implementation de pieces,
	// terminal de pieces avec implementation de suite, nom de type d'objet qui
	// n'est pas un identifiant, argument objet sans type ou d'un type qu'aucun
	// terminal de la bibliotheque ne rend, type donne a un argument non objet.
	void Add (LibraryDeclaration library);

	const LibraryDeclaration  *Find (const std::string &library) const;
	// `qualified` : "bibliotheque.terminal".
	const TerminalDeclaration *FindTerminal (const std::string &qualified) const;

private:
	std::map<std::string, LibraryDeclaration> m_libraries;
};

} // namespace cgarchi::shape_grammar
