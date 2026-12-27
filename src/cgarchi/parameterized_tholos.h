#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include <cgarchi/shape_grammar_core.h>   // GrammarParameters
#include "parameterized_shapes.h"         // ParameterizedMesh, Mesh

namespace cgarchi
{

// ---------------------------------------------------------------------------
// Tholos, temple rond de Vitruve (« Tholos », shape.classical.tholos)
// ---------------------------------------------------------------------------
//
// Enveloppe dediee de la grammaire embarquee tholos/v2 (shape_grammar_tholos.h ;
// conventions : src/cgarchi/docs/tholos_grammar_implementation.md, TH-31 a
// TH-36). Chaque reglage plat est un parametre de la grammaire, de meme domaine
// et de meme defaut :
//
//   Type            type              Monopteros (monoptere), Peripteros (periptere)
//   Order           ordre             Ionic (ionique), Corinthian (corinthien)
//   Diameter        d                 0,1 .. 3 m      defaut 0,444
//   Columns         colonnes          0 .. 64         defaut 0 (12 ou 20, nombre de la fiche)
//   Steps           marches           0 .. 6          defaut 2
//   Tread           giron             0 .. 3 d        defaut 0 (5/3 ou 10/9 d, giron de la fiche)
//   Segments        segments          64 .. 4096      defaut 384
//   Frieze          frise             Plain (lisse), Sculpted (sculptee)
//   Roof            toiture           Dome (coupole), Conical (conique)
//   Dome reference  referenceCoupole  Stylobate (stylobate), Steps included (marches) ;
//                                     sans effet si Roof = Conical
//   Pedestals       piedestaux        None (aucun), Separate (separes)
//   Materials       materiaux         Yes (oui), No (non)   defaut No
//
// Materials = Yes : chaque face porte l'un des materiaux de
// classical_plain_matters.h. No : aucun materiau, modele uni. Meme geometrie.
//
// Un reel est ecrit par le plus court texte "%.<p>g" qui redonne le float du
// reglage (TholosGrammarParameters) : aux defauts, la derivation est celle de
// `cgarchi-cli grammar tholos/v2`, au bit pres. Le maillage est en metres,
// repere du temple : axe Z vertical, dessus du stylobate a z = 0.
//
// Le produit des bornes admet des combinaisons que la grammaire refuse (moins
// de 4 colonnes, giron sous 0,1 d, plinthes qui se recouvrent, coupole au-dela
// de la limite de faces d'une derivation) : Regenerate rend alors un maillage
// VIDE et LastError () nomme le refus, « <categorie> (<sujet>) : <message> ».
// Une autre exception de la derivation (std::exception) est rapportee de meme,
// « exception : <message> ». Regenerate remet LastError a zero avant de deriver.
class ParameterizedTholos : public ParameterizedMesh
{
public:
	struct Settings
	{
		int   type          = 0;        // 0 : monoptere, 1 : periptere
		int   order         = 0;        // 0 : ionique, 1 : corinthien
		float diameter      = 0.444f;   // d, metres
		int   columns       = 0;        // 0 : nombre de la fiche pour le type
		int   steps         = 2;
		float tread         = 0.f;      // en diametres d ; 0 : giron de la fiche pour le type
		int   segments      = 384;
		int   frieze        = 0;        // 0 : lisse, 1 : sculptee
		int   roof          = 0;        // 0 : coupole, 1 : toit conique
		int   domeReference = 0;        // 0 : stylobate, 1 : marches comprises ; sans effet si roof = 1
		int   pedestals     = 0;        // 0 : aucun, 1 : separes
		int   materials     = 1;        // 0 : oui, 1 : non
	};

	static constexpr float kDiameterMin = 0.1f, kDiameterMax = 3.f;
	static constexpr int   kColumnsMin = 0, kColumnsMax = 64;
	static constexpr int   kStepsMin = 0, kStepsMax = 6;
	static constexpr float kTreadMin = 0.f, kTreadMax = 3.f;
	static constexpr int   kSegmentsMin = 64, kSegmentsMax = 4096;

	// Maillage et nombre de pieces d'une derivation reussie.
	struct Derivation
	{
		std::unique_ptr<Mesh> mesh;
		std::size_t pieces = 0;
	};

	ParameterizedTholos ();
	std::vector<Parameter> GetParameters () override;
	void Regenerate () override;
	std::string GetName () const override { return "Tholos"; }

	// Reglages courants. SetSettings les remplace sans regenerer ; Regenerate
	// les borne en place avant de deriver.
	const Settings &GetSettings () const { return m_settings; }
	void SetSettings (const Settings &settings) { m_settings = settings; }

	// Erreur de la derniere generation ; vide si elle a produit un maillage.
	const std::string &LastError () const { return m_lastError; }

	// Pieces emises par la derniere generation ; 0 si elle a echoue.
	std::size_t PieceCount () const { return m_pieces; }

protected:
	// Instancie et derive tholos/v2 (TholosGrammar ()), materiaux poses. Leve GrammarError pour un
	// refus de la grammaire. Une classe derivee peut la remplacer (derivation
	// instrumentee).
	virtual Derivation Derive (const shape_grammar::GrammarParameters &params) const;

private:
	Settings m_settings;
	std::string m_lastError;
	std::size_t m_pieces = 0;
};

// Reglages bornes a leurs intervalles (choix bornes a leurs listes) ; un reel
// non fini (NaN, infini) est remis a son defaut.
void ClampTholosSettings (ParameterizedTholos::Settings &settings);

// Parametres de tholos/v2 pour `settings`, les douze ecrits : chaque reel par
// ShortestFloatText, chaque choix par son nom dans la grammaire (indice hors
// liste : premier ou dernier choix). Ne borne pas les autres reglages ; reels
// finis (ClampTholosSettings).
shape_grammar::GrammarParameters TholosGrammarParameters (const ParameterizedTholos::Settings &settings);

// Plus court texte "%.<p>g", p = 1 .. 9, que strtof relit en `value` ; `value`
// fini. Ce n'est pas toujours le plus court decimal qui relit `value` : "%.<p>g"
// arrondit au plus proche, et pour quelques puissances de 2 (2^-96, 2^87, 2^90)
// aucun texte a 8 chiffres ainsi arrondi ne relit `value`, quand un autre
// decimal a 8 chiffres le fait (TH-32).
std::string ShortestFloatText (float value);

} // namespace cgarchi
