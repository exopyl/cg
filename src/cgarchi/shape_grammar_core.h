#pragma once

// ============================================================================
//  Noyau des grammaires de formes : instanciation, derivation, puits maillage
// ============================================================================
//
// Specification : src/cgarchi/docs/temple_grammar_language.md, paragraphes 6 a 9.
//
// Instanciation (paragraphe 6), premiere faute seulement :
//   1. noms donnes inconnus, dans l'ordre lexicographique : parametre-inconnu ;
//   2. parametres declares, dans l'ordre du fichier, absents pris a leur
//      defaut : parametre-type, parametre-domaine, a la ligne de la declaration ;
//   3. let et require dans l'ordre du fichier : contrainte (sujet : le parametre
//      cite), evaluation ; limite au-dela du budget d'appels de fonctions let
//      (InstantiationLimits).
//
// Derivation (paragraphes 7 et 8), depuis l'axiome, en profondeur d'abord et de
// gauche a droite. Elle n'est pas recursive : une pile explicite porte les corps
// en cours, si bien que seule l'evaluation d'une expression consomme la pile du
// fil, dans la borne de profondeur verifiee au chargement.
//
//   - Appel de symbole : arguments evalues de gauche a droite dans la portee de
//     l'appelant, puis placement ; premiere alternative, dans l'ordre du texte,
//     dont la garde est vraie ; aucune : rien, sans faute.
//   - Appel de terminal : arguments positionnels, arguments nommes dans l'ordre
//     du texte, placement, puis execution ; ses pieces vont au puits, dans
//     l'ordre ou l'implementation les donne.
//   - for : bornes evaluees une fois, entieres, de valeur absolue au plus 2^53
//     (kMaxLoopBound) ; each : suite rendue par une execution, parcourue de
//     l'indice 0 a la fin.
//   - Placement : une translation composee non finie est une faute
//     d'evaluation, au '@'.
//   - Ancres : liees a l'execution, lues comme des noms "a.f".
//   - Contexte [A-10] : un std::any de l'hote, transmis a chaque terminal,
//     opaque pour le noyau.
//
// Categories levees a la derivation : evaluation, ancre-absente,
// ancre-dupliquee, limite, primitive (GrammarError).
//
// Une faute de bibliotheque (implementation absente, champ d'ancre non declare
// ou non donne, piece non triangulee ecrite sans passer par la derivation) est
// une faute de programmation : std::logic_error.
//
// Le noyau n'inclut aucun en-tete de domaine (classical_*, gothic_*).
//
// ============================================================================

#include <any>
#include <cstddef>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include <cgarchi/shape_grammar_core_language.h>

class Mesh;

namespace cgarchi::shape_grammar
{

// ---------------------------------------------------------------------------
// Instanciation
// ---------------------------------------------------------------------------

// Valeurs donnees, en texte, par nom de parametre.
using GrammarParameters = std::map<std::string, std::string>;

struct Instance
{
	std::shared_ptr<const GrammarTree> grammar;
	GrammarParameters                  parameters;   // valeurs effectives, defauts compris
	std::map<std::string, Value>       globals;      // parametres et let sans parametre
};

// Limite d'une instanciation (specification, paragraphe 7, [A-6], [O-10]) ;
// categorie limite au-dela. Un appel de fonction let evalue par un let sans
// parametre ou un require compte 1, quand l'evaluation l'atteint, avant ses
// arguments. Ce budget est propre a chaque appel d'Instantiate : il ne
// s'impute pas sur celui de la derivation.
struct InstantiationLimits
{
	std::size_t functionCalls = 10000000;   // appels de fonctions let par instanciation
};

// Leve GrammarError (parametre-inconnu, parametre-type, parametre-domaine,
// contrainte, evaluation, limite).
Instance Instantiate (std::shared_ptr<const GrammarTree> grammar, const GrammarParameters &given,
                      const InstantiationLimits &limits = InstantiationLimits ());

// ---------------------------------------------------------------------------
// Puits maillage (specification, paragraphe 8.2)
// ---------------------------------------------------------------------------

// Plage d'une piece dans le maillage.
struct MeshPart
{
	std::string terminal;   // "bibliotheque.terminal" qui l'a emise
	std::any    tag;        // etiquette donnee par le terminal, opaque
	unsigned    firstVertex = 0, vertexCount = 0;
	unsigned    firstFace = 0, faceCount = 0;
};

class MeshSink
{
public:
	// Ajoute `piece` translatee de `t` : chaque coordonnee float(double(v) + t),
	// un seul arrondi, addition faite meme pour t nul ; faces decalees du nombre
	// de sommets deja ecrits. Sans rien ecrire, leve std::logic_error si une face
	// n'est pas un triangle, std::length_error si le puits passerait 2^32 - 1
	// sommets ou faces (indices 32 bits), std::out_of_range si un double(v) + t
	// sort de [-FLT_MAX, FLT_MAX] (NaN compris) : sa conversion en float ne serait
	// pas definie.
	void Append (const Mesh &piece, const Translation &t, std::string terminal, std::any tag);

	const std::vector<float>    &Vertices () const { return m_vertices; }   // x, y, z par sommet
	const std::vector<unsigned> &Faces () const { return m_faces; }         // 3 indices par face
	const std::vector<MeshPart> &Parts () const { return m_parts; }
	std::size_t                  VertexCount () const { return m_vertices.size () / 3; }
	std::size_t                  FaceCount () const { return m_faces.size () / 3; }

	// Cede sommets et faces a `mesh` par deplacement, sans copie
	// (Mesh::SetVertices, Mesh::SetTriangleFaces) : `mesh` a ensuite les sommets
	// et les faces du puits, et le puits est vide, pieces comprises. `mesh` doit
	// etre sans sommet ni face, comme un Mesh construit par defaut : MoveInto
	// n'ecrit que sommets et faces, et n'efface aucun autre attribut (normales,
	// materiaux, coordonnees de texture). Sinon leve std::logic_error, sans rien
	// changer ni a `mesh` ni au puits.
	void MoveInto (Mesh &mesh);

private:
	std::vector<float>    m_vertices;
	std::vector<unsigned> m_faces;
	std::vector<MeshPart> m_parts;
};

// ---------------------------------------------------------------------------
// Derivation
// ---------------------------------------------------------------------------

// Limites d'une derivation (specification, paragraphe 7, [O-7], [A-5]) ;
// categorie limite au-dela. Faces et sommets comptent ce que la derivation
// ajoute au puits, non son contenu prealable.
//
// Un developpement compte 1 pour l'axiome, pour chaque appel de symbole (que
// l'une de ses gardes soit vraie ou non), pour chaque iteration d'un for et
// chaque element parcouru par un each ; n pour une liste d'argument nomme de n
// valeurs (serie ; polygone, u et h) ; 1 pour chaque appel de fonction let
// evalue, ou qu'il soit (garde, argument, placement, borne, liste, corps d'une
// autre fonction), quand l'evaluation l'atteint, avant ses arguments [A-6]. Les
// executions de terminaux ont leur propre limite.
struct DerivationLimits
{
	std::size_t iterations = 100000;              // par boucle for ou each
	std::size_t terminalRuns = 1000000;           // executions de terminaux, pieces et suites
	std::size_t faces = std::size_t (1) << 24;    // faces ajoutees ; sommets : 3 fois plus
	std::size_t developments = 10000000;          // developpements par derivation
};

// Derive `instance` dans `sink`. Leve GrammarError (evaluation, ancre-absente,
// ancre-dupliquee, limite, primitive) ; le puits garde alors ce qui a ete emis
// avant la faute. Leve std::invalid_argument, avant tout ajout, si l'instance n'a
// pas de grammaire, si la grammaire n'a pas de registre, ou si `limits.faces`
// depasse (2^32 - 1) / 3 (sommets non indexables en 32 bits).
void Derive (const Instance &instance, MeshSink &sink, const DerivationLimits &limits = DerivationLimits ());

// Derive avec un contexte (specification [A-10]) : chaque terminal recoit
// `&context` dans TerminalCall::context. Le noyau ne lit ni n'ecrit `context` ;
// apres une faute, il garde ce que les terminaux y ont ecrit avant elle. La
// forme sans contexte derive avec un contexte vide, propre a l'appel.
void Derive (const Instance &instance, MeshSink &sink, std::any &context,
             const DerivationLimits &limits = DerivationLimits ());

} // namespace cgarchi::shape_grammar
