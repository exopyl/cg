#pragma once

// ============================================================================
//  Relief des moellons et des pierres de taille pour l'impression 3D
// ============================================================================
//
// Un modele derive d'une grammaire de `roman` porte ses pierres en image, sur des murs lisses.
// AddStoneRelief en rend une copie ou elles ont une geometrie, pour l'export seul. Registre PR-n :
// src/cgarchi/docs/romanesque_print_relief.md.
//
// Parement : faces verticales de meme matiere et de meme plan, toutes pieces confondues, ou d'un
// meme cylindre. Recoivent un relief les murs, de moellon ou de pierre taillee, hors interieur et tableaux des baies, l'abside
// et les contreforts de pierre taillee. Rien d'autre n'est suppose de l'edifice.
//
// Le mur ne change pas : chaque pierre de la table (romanesque_stones.h) est un tronc de pyramide ferme, en saillie,
// qui entre dans le mur. Sa place est celle qu'elle a dans l'image. Sur un cylindre, elle est pliee aux
// facettes. Les pierres d'encadrement et d'angle avancent d'autant pour rester devant.
//
// Une pierre cachee par une autre piece n'est pas posee ; a demi cachee, elle l'est entiere. Pierres et pieces se traversent
// et ne sont pas unies : l'union est laissee au trancheur.

#include <cstddef>

#include <cgarchi/romanesque_print_relief.h>
#include <cgarchi/shape_grammar_core.h>

namespace cgarchi::shape_grammar
{

// Nom donne aux pieces du relief (MeshPart::terminal), une par parement ; aucun terminal ne le porte.
constexpr const char *kStoneReliefPiece = "relief.pierres";

// Cotes, en metres de l'edifice, tirees des options.
struct StoneReliefSizes
{
	double detail = 0.0;           // plus petit detail
	double relief = 0.0;           // saillie de la pierre la moins saillante
	double embed = 0.0;            // prise dans le mur
	double rubbleJoint = 0.0;
	double cutJoint = 0.0;
	double dressingLift = 0.0;     // avance des encadrements et des chaines
	bool   reliefBounded = false;  // la saillie est plus petite que le detail
	bool   jointWidened = false;   // les joints de moellon sont plus larges que ceux de l'image
};

// Leve std::invalid_argument : par CheckPrintScale, avec son message, si `scale` n'est pas fini ou sort de [1, 1000] ;
// prefixe "Relief des pierres : " si `minDetail` n'est pas fini ou sort de [0.01, 2], ou si leur produit depasse 40 mm.
StoneReliefSizes SizeStoneRelief (const PrintReliefOptions &options);

struct StoneReliefReport
{
	StoneReliefSizes sizes;
	bool             dressed = false;       // aucun parement de moellon
	double           joint = 0.0;           // des murs : de moellon, ou de pierre taillee si `dressed`
	bool             jointWidened = false;  // plus large que dans l'image
	std::size_t      panels = 0;      // parements a pierres
	std::size_t      stones = 0;      // pierres posees
	std::size_t      hidden = 0;      // omises, cachees par une autre piece
	std::size_t      dropped = 0;     // fragments omis, coupes trop petits par un bord
	std::size_t      merged = 0;      // paires refendues reunies, dans les deux tables
	std::size_t      triangles = 0;
};

// Ecrit dans `out` les pieces de `in`, dans leur ordre et avec leurs etiquettes, puis une piece par parement, etiquetee
// RomanPiece. Seules changent les pierres d'encadrement et d'angle, dont la face avance. Un `in` sans parement est
// copie tel quel (panels = 0). Les pieces de relief deja presentes sont copiees et ne cachent rien. Meme entree, memes octets sur
// une meme plateforme.
//
// Leve std::invalid_argument : options refusees (SizeStoneRelief), etiquette dont une liste n'a pas la longueur
// attendue ; std::logic_error si `out` n'est pas vide.
StoneReliefReport AddStoneRelief (const MeshSink &in, const PrintReliefOptions &options, MeshSink &out);

} // namespace cgarchi::shape_grammar
