#pragma once

// ============================================================================
//  Bibliotheque de grammaire `rose` : rose gothique a roue rayonnante
// ============================================================================
//
// Declaree hors du noyau des grammaires (shape_grammar_core_library.h), qui
// n'en connait que la declaration. Grammaires : data/grammar_rose_wheel.grammar
// (rose-roue/v2) et data/grammar_rose_zones.grammar (rose-zones/v2). Contrat :
// src/cgarchi/docs/rose_grammar_contract.md, et rose_zones_contract.md pour
// l'extension R4 ; registre des conventions :
// src/cgarchi/docs/gothic_rose_windows_implementation.md.
// Geometrie : gothic_rose.h (repere canonique, diametre 200).
//
// Terminaux, tous de pieces, sans champ d'ancre :
//
//   rose.cadre { diametre m, compte 1, phase deg }
//                         echelle diametre / 200 et calque cadre (cercle de
//                         rayon 100, RC-2)
//   rose.oeil { rayon ratio, compte 1, phase deg [, niveau 1] }
//                         champ d'oeil de rayon 200 rayon (RC-2)
//   rose.compartiment (tete) { compte 1, rayon_interieur ratio,
//                         rayon_exterieur ratio, membre ratio [, lobe ratio,
//                         recouvrement ratio] } -> objet secteur
//                         compartiment C2 sur l'axe +Y ; tete "plein_cintre",
//                         "brisee", "trilobee" (C1) ou "trilobee_piedroits"
//                         (C1-P, raccord C13 ; rose_zones_contract.md,
//                         par. 4.2) ; lobe (rho) et recouvrement (kappa),
//                         rapports sans dimension (RC-12), requis pour
//                         trilobee_piedroits (RF-11), ignores pour les autres
//                         tetes ; un lobe de rayon < membre / 2 abandonne une
//                         tete trilobee pour le plein cintre, avec
//                         FeatureDropped (parametre "tete") ; n'ecrit aucun
//                         calque
//   rose.pose (secteur) { angle deg [, niveau 1] }
//                         un champ par anneau du secteur, dans l'ordre, avec
//                         le role du secteur : anneau tourne de angle - 90 ;
//                         aucun pour un secteur vide
//   rose.couple (secteur, tete) { compte 1, rayon_exterieur ratio,
//                         arcature ratio, membre ratio [, lobe ratio,
//                         recouvrement ratio] } -> objet secteur
//                         paire exterieure a fond decale (F1,
//                         rose_zones_contract.md, par. 4.3 ;
//                         rose::offsetPair) dans le repere de l'axe du
//                         compartiment `secteur`, rendu par
//                         rose.compartiment (RF-14) ; compte = 2 x compte du
//                         compartiment (RF-13) ; tete, lobe, recouvrement et
//                         chute lus comme pour rose.compartiment ; deux
//                         champs, role Compartment ; n'ecrit aucun calque
//   rose.ecoincon (secteur) { rayon_exterieur ratio, membre ratio }
//                         -> objet secteur
//                         ecoincons ajoures d'une paire rendue par
//                         rose.couple (RF-16 ; par. 4.4 ; rose::pairSpandrels) :
//                         deux champs, role Spandrel ; des tetes dilatees qui
//                         se rejoignent au-dela de rayon_exterieur, ou un vide
//                         moins haut que l'ouverture de la garde de
//                         rose.pierre (0,04 unite canonique), laissent un
//                         secteur vide, avec FeatureDropped (parametre
//                         "ecoincons"), que rose.pose ne pose pas ; n'ecrit
//                         aucun calque
//   rose.pierre           pierre = cadre - reunion des champs, un booleen
//                         accroche a la grille de 1/128 (buildGothicStoneRegion) ;
//                         verre = cadre - pierre sur la meme grille
//   rose.extrusion { epaisseur m }
//                         pierre mise a l'echelle, extrudee de z = 0 a
//                         z = epaisseur : une piece triangulee, sans etiquette
//
// Une cle `ratio` est une fraction du diametre, sauf `lobe` et `recouvrement`,
// dont la cle nomme le denominateur (RC-12) ; `niveau` absent vaut 0.
//
// Refus (std::invalid_argument, categorie primitive), motif prefixe du
// terminal : contexte vide ; repere autre que l'identite ; entree hors de son
// domaine, dont les refus de gothic_rose.h ; rose.cadre donne deux fois ;
// rose.cadre, rose.oeil ou rose.pose apres rose.pierre ; rose.pierre sans
// rose.cadre ou donne deux fois ; rose.extrusion avant rose.pierre, donnee deux
// fois, sur une pierre vide, ou dont l'extrusion echoue ou rend une face non
// triangulee. Un contexte d'un autre type que RoseDerivationContext * est une
// faute de programmation (std::logic_error).
//
// ============================================================================

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <cgarchi/architecture_gothic.h>
#include <cgarchi/architecture_gothic_region.h>
#include <cgarchi/shape_grammar_core.h>
#include <cgarchi/shape_grammar_core_library.h>

class Mesh;

namespace cgarchi::shape_grammar
{

enum class RoseFieldRole { Eye, Compartment, Spandrel };

// Champ (vide) de la rose : anneau direct, double, repere canonique, non
// accroche a la grille.
struct RoseField
{
	GothicRing    ring;
	RoseFieldRole role = RoseFieldRole::Compartment;
	int           level = 0;   // cle `niveau`, pour R7
	std::size_t   index = 0;   // rang du champ dans `fields`
};

struct RoseVertexCounts
{
	std::size_t layers = 0;   // sommets de `frame` et de `fields` (critere R1 (d))
	std::size_t stone  = 0;   // sommets de `stone`
	std::size_t mesh   = 0;   // sommets de la piece extrudee, 0 sans extrusion
};

// Contexte [A-10] d'une derivation de la bibliotheque `rose`, passe par
// adresse : std::any contenant un RoseDerivationContext *. Sorties seulement ;
// apres une faute, ce que les terminaux ont ecrit avant elle.
struct RoseDerivationContext
{
	std::optional<double>             scale;      // echelle, diametre / 200
	GothicRing                        frame;      // cadre : double, canonique, non accroche
	std::vector<RoseField>            fields;     // champs, dans l'ordre des appels
	std::vector<GothicRing>           stone;      // pierre : grille de 1/128, canonique
	std::vector<GothicRing>           glass;      // verre : cadre - pierre, meme grille
	std::optional<GothicGuardOutcome> guard;      // issue de la garde, NotNeeded compris
	GothicBuildReport                 report;     // avertissements ; erreurs de DeriveRose
	RoseVertexCounts                  vertices;
	bool                              stoneDone = false;
	bool                              extrusionDone = false;
};

// Declaration de la bibliotheque `rose`.
LibraryDeclaration RoseLibrary ();

// Texte de data/grammar_rose_wheel.grammar, embarque a la construction.
std::string_view RoseWheelGrammarText ();

// Grammaire embarquee, chargee une fois contre un registre qui ne contient que
// `rose`.
std::shared_ptr<const GrammarTree> RoseWheelGrammar ();

// Texte de data/grammar_rose_zones.grammar, embarque a la construction.
std::string_view RoseZonesGrammarText ();

// Grammaire rose-zones/v2 embarquee, chargee une fois comme RoseWheelGrammar.
std::shared_ptr<const GrammarTree> RoseZonesGrammar ();

// Grammaire embarquee d'identifiant `id` (rose-roue/v2, rose-zones/v2) ; nul
// pour un autre identifiant.
std::shared_ptr<const GrammarTree> EmbeddedRoseGrammar (std::string_view id);

// Grammaire `text` chargee contre un registre qui ne contient que `rose` ;
// `source` nomme le document dans les erreurs. Leve GrammarError.
std::shared_ptr<const GrammarTree> LoadRoseGrammar (std::string_view text, const std::string &source);

// Vrai si `grammar` declare `uses rose`.
bool UsesRose (const GrammarTree &grammar);

// Cloture d'une derivation sans exception, due par tout hote qui appelle
// Derive avec un RoseDerivationContext (DeriveRose, cgarchi-cli grammar).
// Enregistre dans context.report :
//   - rose.pierre absent : ConstructionFailed, « rose.pierre absent » ;
//   - extrusion faite et RegionInvalid compte : MeshNotStrict.
// Rend vrai si le maillage du puits est a garder : extrusion faite, sans
// ConstructionFailed ; MeshNotStrict ne l'empeche pas.
bool FinishRoseDerivation (RoseDerivationContext &context);

struct RoseDerivation
{
	RoseDerivation ();
	RoseDerivation (RoseDerivation &&) noexcept;
	RoseDerivation &operator= (RoseDerivation &&) noexcept;
	~RoseDerivation ();

	RoseDerivationContext layers;
	// Maillage du puits si une extrusion a eu lieu, sans erreur ou avec la
	// seule erreur MeshNotStrict ; nul sinon.
	std::unique_ptr<Mesh> mesh;
};

// Instancie `parameters` et derive `grammar` avec un contexte neuf. Ne leve
// pas pour une faute de parametre ou de derivation : elle est traduite dans
// layers.report (RC-6) :
//   - parametre-inconnu, parametre-type, parametre-domaine, contrainte :
//     GothicBuildError::InvalidParameter, parametre = sujet de l'erreur ;
//   - toute autre categorie : ConstructionFailed, motif what () ;
//   - derivation sans exception : FinishRoseDerivation.
// std::logic_error (faute de programmation) n'est pas traduite.
RoseDerivation DeriveRose (const std::shared_ptr<const GrammarTree> &grammar, const GrammarParameters &parameters);

// DeriveRose (RoseWheelGrammar (), parameters).
RoseDerivation DeriveRose (const GrammarParameters &parameters);

} // namespace cgarchi::shape_grammar
