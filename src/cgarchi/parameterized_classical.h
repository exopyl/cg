#pragma once

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <cgarchi/classical_profile.h>
#include "parameterized_shapes.h"   // ParameterizedMesh

namespace cgarchi
{

namespace classical::grammar
{
struct Grammar;
struct Derivation;
}

// Reglages d'une colonne, communs a Classical Column et Classical Colonnade.
// `module` est la longueur du module (demi-diametre inferieur du fut) en unites
// de la scene. Les classes parametrees bornent les reglages a chaque Regenerate
// (Module dans [0,1 ; 10], Slenderness dans [0,85 ; 1,2], Radial segments dans
// [8 ; 256], Curve segments dans [2 ; 32], enumerations ramenees dans leur
// domaine) ; BuildClassicalColumnMesh ne les borne pas et rejette un `source`,
// un `order` ou un `capitalOrnaments` hors domaine, et une `slenderness` non
// finie ou non positive.
//
// `slenderness` multiplie la hauteur du fut de la source (fut_M, du sommet de
// la base au pied du chapiteau) ; base, chapiteau et entablement gardent leurs
// hauteurs en modules, seul le vif s'allonge. `entasis` false remplace la
// diminution de la source (et son renflement) par un fut tronconique de memes
// diametres inferieur et superieur. Defauts (1, true) : colonne de la source,
// au bit pres. Conventions du generateur (classical_diminution.h, ShaftProfile).
struct ClassicalColumnSettings
{
	int   source = 0;             // classical::OrderSource : auteur des donnees, 0 Vignole
	int   order = 0;              // classical::Order
	float module = 1.f;
	bool  pedestal = false;
	bool  entablature = false;
	int   doricCornice = 0;       // classical::DoricCornice
	bool  envelope = false;
	bool  volutes = true;
	int   capitalOrnaments = 0;   // classical::OrnamentDetail : 0 None, 1 Light, 2 Heavy
	bool  flutes = false;
	int   doricFlutes = 0;        // 0 : A (Segment60), 1 : B (Semicircle)
	int   radialSegments = 48;
	int   curveSegments = 6;
	float slenderness = 1.f;      // facteur de hauteur du fut
	bool  entasis = true;         // false : fut tronconique
};

// Domaine des reglages numeriques : bornes de leurs Parameter, du bornage de
// Regenerate et du document JSON (parameterized_classical_json.h).
constexpr float kClassicalModuleMin = 0.1f, kClassicalModuleMax = 10.f;
constexpr float kClassicalSlendernessMin = 0.85f, kClassicalSlendernessMax = 1.2f;
constexpr int   kClassicalRadialSegmentsMin = 8, kClassicalRadialSegmentsMax = 256;
constexpr int   kClassicalCurveSegmentsMin = 2, kClassicalCurveSegmentsMax = 32;
// Choix de capitalOrnaments (classical::OrnamentDetail).
constexpr int   kCapitalOrnamentsCount = 3;

// Maillage d'une colonne (tour sur plan, coussinets ioniques), axe Z, pied a
// z = 0 ; une partie de module vaut settings.module / parties par module unites.
// `profile` et `conflicts`, s'ils sont fournis, recoivent le profil (en parties)
// et ses jonctions croisees. Le maillage rendu appartient a l'appelant.
// Donnees : classical::ClassicalOrders (settings.source), derivees par
// classical::grammar::ColumnGrammar (settings.source).
// Leve std::invalid_argument si settings.source est hors de
// [0, classical::kOrderSourceCount), settings.order hors de
// [0, classical::kOrderCount) ou settings.capitalOrnaments hors de
// [0, kCapitalOrnamentsCount), avant d'ecrire `*profile` ou `*conflicts`.
// Leve aussi std::invalid_argument, en citant la source, l'ordre et le bloc ou
// l'ornement en cause, pour une configuration absente des donnees de la source
// (ordre absent, bloc en lacune sur le chemin de derivation : « <grammaire> :
// <source> <ordre> : configuration indisponible : bloc <cle> : <raison>
// (<chemin JSON>) ») et pour des cannelures hors Vignole (ornements des autres
// sources non lus). Leve une std::exception sur tout autre echec ; `*profile`
// n'est alors pas ecrit, `*conflicts` peut l'avoir ete.
std::unique_ptr<Mesh> BuildClassicalColumnMesh (const ClassicalColumnSettings &settings,
                                                classical::ColumnProfile *profile = nullptr,
                                                std::vector<classical::PlanConflict> *conflicts = nullptr);

// BuildClassicalColumnMesh par `grammar` : profil derive par la grammaire, puis
// ses etapes `close` dans l'ordre, chacune si sa garde est vraie pour `settings`
// (volutes, capitalOrnaments). Les donnees sont ClassicalOrders
// (settings.source) : une grammaire validee pour une autre source est refusee
// (classical_grammar_column.h). Un terminal de cloture appele sans ses donnees
// (ionic.volutes sans volute, corinthian.ornament hors du corinthien ou a
// capitalOrnaments None) leve std::invalid_argument : la garde est dans la grammaire.
std::unique_ptr<Mesh> BuildClassicalColumnMeshFromGrammar (const classical::grammar::Grammar &grammar,
                                                           const ClassicalColumnSettings &settings,
                                                           classical::ColumnProfile *profile = nullptr,
                                                           std::vector<classical::PlanConflict> *conflicts = nullptr,
                                                           classical::grammar::Derivation *details = nullptr);

// Avertissement de la colonne que BuildClassicalColumnMesh construit pour
// `settings`, vide s'il n'y en a pas. Chapiteau d'auteur construit sans
// ornement : hors Vignole, un chapiteau ionique ou composite dont les donnees
// n'ont pas de volute (has_data "volute"), ou corinthien sans les donnees de
// l'acanthe (has_data "acanthus"), est le seul tour de ses membres ; le message
// nomme la source, l'ordre, l'ornement non trace et les reglages sans effet :
//   « <source> <ordre> : chapiteau construit sans ornement : volutes non
//   tracees, absentes des donnees de la source ; Volutes sans effet »
//   « <source> <ordre> : chapiteau construit sans ornement : acanthe non
//   tracee, absente des donnees de la source ; Volutes et Capital ornaments
//   sans effet »
// Ne depend que de la source et de l'ordre ; ne construit rien et ne dit pas si
// la configuration est disponible. Leve std::invalid_argument si
// settings.source ou settings.order est hors de son enumeration, ou si l'ordre
// est absent de la source.
std::string ClassicalColumnWarnings (const ClassicalColumnSettings &settings);

// Cotes z d'une colonne, en unites monde, dans le repere de
// BuildClassicalColumnMesh (axe Z, pied a z = 0). Chacune est la cote d'un
// sommet du profil tourne, donc d'un anneau du maillage.
struct ClassicalColumnLevels
{
	double foot = 0.0;            // pied du premier membre (piedestal s'il y en a un, sinon base) : 0
	std::optional<double> pedestalTop;   // pied du premier membre du bloc base, si settings.pedestal
	double shaftFoot = 0.0;       // sommet du listel du pied du fut (ShaftZone::foot)
	double shaftTop = 0.0;        // pied du listel de fut_haut (ShaftZone::top)
	double capitalBottom = 0.0;   // pied du premier membre du bloc chapiteau
	double capitalTop = 0.0;      // sommet du dernier membre du bloc chapiteau
	double top = 0.0;             // sommet du profil (ColumnProfile::height) : capitalTop sans entablement
	std::optional<double> entablatureFoot;   // pied de l'architrave, si settings.entablature
};

// Cotes de la colonne que BuildClassicalColumnMesh construirait pour
// `settings`, calculees sur le seul profil, sans tour ni volutes. Memes
// reglages, meme profil, memes cotes : y du profil fois settings.module / parties
// par module, comme le tour.
//
// Domaine : celui de BuildClassicalColumnMesh, refus compris. Leve
// std::invalid_argument si settings.source ou settings.order est hors de son
// enumeration, et pour une configuration que BuildClassicalColumnMesh refuse
// (indisponible dans la source, cannelures hors Vignole) ; leve une
// std::exception si le profil ne se construit pas. Ne borne rien : `module`
// n'est pas verifie (les cotes lui sont proportionnelles, un module non fini
// les rend non finies) ; `radialSegments` et `curveSegments` sont transmis au
// profil comme pour le maillage, et dans le domaine des Parameter les cotes ne
// dependent d'aucun des deux.
//
// Exclusion : les coussinets ioniques a volutes (« Volutes ») sont concatenes au
// tour et hors profil. Leurs sommets ne sont pas sur des anneaux, et les cotes
// ne disent rien de l'emprise horizontale du maillage de l'ionique a volutes ;
// en z, ces sommets restent dans [foot, top].
ClassicalColumnLevels ComputeClassicalColumnLevels (const ClassicalColumnSettings &settings);

// ComputeClassicalColumnLevels par `grammar`. Les cotes sont les ancrages `mark`
// de la derivation fois l'echelle, sauf `foot` (premier sommet), `top`
// (ColumnProfile::height) et `shaftFoot` (ShaftZone::foot, ecrit par le terminal
// profile.shaft) : l'ancrage shaftFoot est la cote d'assemblage lue par ce
// terminal, sous les membres hors module de la base. Leve std::runtime_error si
// un ancrage requis manque ou si le profil n'a pas de fut.
ClassicalColumnLevels ComputeClassicalColumnLevelsFromGrammar (const classical::grammar::Grammar &grammar,
                                                               const ClassicalColumnSettings &settings,
                                                               classical::grammar::Derivation *details = nullptr);

// Colonne d'un des cinq ordres : base, fut diminue, chapiteau, et en option
// piedestal et entablement, tournes sur leurs plans (classical_lathe.h). Axe Z,
// pied a z = 0 ; une partie de module vaut Module / parties par module unites.
//
// « Source » choisit l'auteur des donnees (Vignole, Vitruvius, Serlio,
// Palladio, Scamozzi : ordre de classical::OrderSource, persiste en entier,
// fige). Hors Vignole, une configuration absente des donnees de la source n'est
// pas remplacee par celle de Vignole : la generation echoue en la nommant
// (LastError).
//
// Le maillage appartient a l'objet (ParameterizedMesh) : GetMesh () est valide
// jusqu'au Regenerate suivant ou a la destruction, TakeMesh () en cede la
// propriete. Regenerate capture toute std::exception de la construction : en
// echec, le maillage est vide, LastError () non vide, Profile (),
// PlanConflicts () et Warnings () vides. Un chapiteau d'auteur construit sans
// ornement est signale par Warnings () (ClassicalColumnWarnings).
//
// Ionique : « Volutes » ajoute les deux coussinets a volutes du chapiteau
// (classical_ionic_capital.h), coques fermees concatenees au tour, sans union.
//
// « Flutes » (decoche par defaut : ornements.cannelures.facultatives) creuse le
// vif du fut ; « Doric flutes » choisit la section du dorique, A (arc de 60
// degres) ou B (demi-cercle). Les conges du fut sont toujours modelises.
//
// « Slenderness » (0,85 a 1,2, defaut 1) multiplie la hauteur du fut seul ;
// « Entasis » (coche par defaut) garde la diminution et le renflement de la
// source, decoche il rend le fut tronconique (ClassicalColumnSettings). Conges
// et cannelures suivent le contour ; la colonnade partage les deux reglages.
//
// Corinthien : « Capital ornaments » (None, Light, Heavy) ajoute les feuilles
// d'acanthe des rangs F et E (classical_acanthus.h), concatenees au tour en un
// seul maillage, si « Volutes » est coche : decoche, il coupe tout l'ornement
// sculpte. Defaut : Light pour une colonne ou une colonnade neuve ; None pour
// ClassicalColumnSettings () et pour un document classical-column/v1 sans le
// champ.
// Hors perimetre : volutes composites, volutes et helices des caulicoles, fleurons,
// triglyphes, metopes, gouttes, denticules, mutules, modillons, rudentures ;
// l'entablement est un ressaut carre sur la colonne, pas une poutre filee. Les
// ornements a deux surfaces sont rendus par leur noyau ou par leur enveloppe
// (« Ornament envelope »).
class ParameterizedClassicalColumn : public ParameterizedMesh
{
public:
	ParameterizedClassicalColumn ();
	std::vector<Parameter> GetParameters () override;
	void Regenerate () override;
	std::string GetName () const override { return "Classical Column"; }

	// Profil du dernier Regenerate, en parties ; vide si celui-ci a echoue.
	const classical::ColumnProfile &Profile () const { return m_profile; }

	// Jonctions croisees du dernier profil (FindPlanConflicts) : traitees par le
	// maillage, signalees ici.
	const std::vector<classical::PlanConflict> &PlanConflicts () const { return m_conflicts; }

	// Message de la derniere generation en echec ; vide si elle a reussi. En
	// echec, le maillage est vide.
	const std::string &LastError () const { return m_lastError; }

	// Avertissement de la derniere generation reussie (ClassicalColumnWarnings) ;
	// vide sinon, et vide en echec.
	const std::string &Warnings () const { return m_warnings; }

	// Reglages courants, ceux que GetParameters expose. SetSettings les remplace
	// en entier, sans regenerer ; Regenerate les borne en place avant de
	// construire par BuildClassicalColumnMesh.
	const ClassicalColumnSettings &Settings () const { return m_settings; }
	void SetSettings (const ClassicalColumnSettings &settings) { m_settings = settings; }

private:
	ClassicalColumnSettings m_settings;
	classical::ColumnProfile m_profile;
	std::vector<classical::PlanConflict> m_conflicts;
	std::string m_lastError, m_warnings;
};

// Maillage de la colonnade : une copie de `column` par axe, translatee de
// axis * scale en x (translation ajoutee en float a chaque x), dans l'ordre des
// axes, puis chaque maillage de `rest` tel quel, dans l'ordre. Sommets puis
// faces (triangles) de chaque piece, indices decales du nombre de sommets qui la
// precedent : le maillage d'appendMesh successifs sur un maillage vide.
// Precondition, non verifiee : les pointeurs de `rest` sont non nuls, et
// `column` et chaque piece de `rest` sont triangules.
std::unique_ptr<Mesh> AssembleColonnadeMesh (const Mesh &column, const std::vector<double> &axes, double scale,
                                             const std::vector<const Mesh *> &rest);

// Colonnade de N colonnes d'un ordre, a l'entraxe AxisSpacing, sous un
// entablement file en coupe symetrique (classical_entablature.h), avec ses
// ornements (classical_colonnade.h). Colonnes, entablement et familles
// d'ornements sont des coques fermees concatenees, sans union.
//
// Repere de classical_colonnade.h (X le long de la colonnade, axes des colonnes
// centres sur X = 0, Z vertical, pied a z = 0), mis a l'echelle comme la
// colonne seule. Les colonnes n'ont jamais leur entablement propre. Propriete
// du maillage et regime d'erreur : ceux de ParameterizedClassicalColumn (en
// echec, maillage vide et LastError () non vide ; Warnings () vide).
//
// « Source » : seule Vignole est acceptee (entrecolonnement et ornements
// d'entablement lus dans ses seules donnees) ; toute autre source fait echouer
// la generation en la nommant.
class ParameterizedClassicalColonnade : public ParameterizedMesh
{
public:
	ParameterizedClassicalColonnade ();
	std::vector<Parameter> GetParameters () override;
	void Regenerate () override;
	std::string GetName () const override { return "Classical Colonnade"; }

	const std::string &LastError () const { return m_lastError; }

	// Avertissements de la derniere generation (maillage au-dela de
	// kColonnadeFaceWarning faces) : « maillage lourd : <n> faces (au-dela de
	// <seuil>) : <conseil> » ; vide sinon. Corinthien a ornements du
	// chapiteau : le conseil sur Capital ornaments descend d'un niveau (Heavy :
	// Light ; Light : None).
	const std::string &Warnings () const { return m_warnings; }

	static constexpr unsigned kColonnadeFaceWarning = 300000;

private:
	ClassicalColumnSettings m_settings;
	int  m_columns = 4;
	bool m_ornaments = true;
	std::string m_lastError, m_warnings;
};

} // namespace cgarchi
