#pragma once

// ============================================================================
//  Bibliotheque de grammaire `colonne` : profil de la colonne des cinq ordres
// ============================================================================
//
// Declaree hors du noyau des grammaires (shape_grammar_core_library.h), qui
// n'en connait que la declaration. Grammaire : data/grammar_column_orders.grammar
// (colonne-cinq-ordres/v2). Registre des conventions :
// src/cgarchi/docs/column_grammar_implementation.md, K-1 a K-26.
//
// La grammaire porte la structure au grain du bloc (K-1) ; chaque nombre du
// profil est calcule par le code de classical_profile (ProfileAssembler,
// AppendShaft), dans l'ordre ou la grammaire appelle les terminaux.
//
// Points d'entree publics derives par la grammaire embarquee :
// BuildClassicalColumnMesh et ComputeClassicalColumnLevels
// (parameterized_classical.h), par BuildColumnGrammarMesh et
// ComputeColumnGrammarLevels ; classical::BuildColumnProfile
// (classical_profile.h), defini dans shape_grammar_column.cpp. L'entablement
// seul (classical::BuildEntablatureProfile) n'y passe pas (Dt-60).
//
// Objets [A-8], immuables :
//
//   colonne.ordre (auteur, ordre) -> od            objet ordre ; champs mutules,
//                                                   denticules, volute, acanthe
//   colonne.depart (od, corniche, cannelures) { 12 cles } -> p
//                                                   objet profil vide ; champ haut
//   colonne.bloc (p, cle, filtre) -> q              membres du bloc `cle` retenus
//                                                   par `filtre`, de bas en haut
//   colonne.fut (p, pied) -> q                      fut, pied d'assemblage `pied`
//   colonne.passe (p) -> q                          le meme profil
//
// Cloture (sortie = maillage) : pieces dans le puits, dans l'ordre de la
// grammaire. Chaque terminal recoit le profil final p, de hauteur p.haut, et
// appelle le code de parameterized_classical :
//
//   colonne.tour (p) { module, segments_radiaux }   LatheColumn
//   colonne.volutes (p) { module }                  AppendIonicVolutes, une piece
//   colonne.acanthe (p, ornements) { module, segments_radiaux [, debord_becs]
//                                    [, vrilles] [, helices_jointives] }
//                                                   AppendCorinthianOrnament,
//                                                   une piece
//
// `module` (m) : ClassicalColumnSettings::module, float ; `segments_radiaux`
// (1) : radialSegments ; `ornements` : "aucun", "leger", "lourd" ou "sculpte"
// (OrnamentDetail) ; `debord_becs` (ratio, facultatif, absent : 0) :
// beakOverhang, reel de [0, 1], refuse hors de cet intervalle ; `vrilles` (1,
// facultatif, absent : 0) : cornerTendrils, 0 ou 1, refuse sinon ;
// `helices_jointives` (1, facultatif, absent : 0) : jointHelices, 0 ou 1,
// refuse sinon. Segments de
// courbe des volutes : ceux de `depart`. Les
// pieces n'ont pas d'etiquette. Le puits ecrit float (double (v) + 0) : une
// coordonnee -0,0 en sort +0,0 (contrainte K6 de column_grammar_feasibility.md,
// regle du puits de la specification, paragraphe 8.2), les autres a l'identique.
//
// Un objet profil porte le profil accumule et sa cote courante y (champ
// `haut`, en parties de module, valeur double du ProfileAssembler). `bloc` et
// `fut` copient le profil de leur argument, y ajoutent leurs sommets par
// ProfileAssembler, et rendent la copie : l'argument est inchange.
//
// Champs de l'ordre : 1 si les donnees ont le bloc corniche_mutules (mutules),
// corniche_denticules (denticules), la volute ionique (volute), les donnees de
// l'acanthe (acanthe, HasAcanthusData) ; 0 sinon.
//
// `filtre` : "tous", "module" (membres dans le module) ou "hors_module"
// (RetainsMember). `corniche` : "denticules" ou "mutules" ; `cannelures` :
// "segment60" ou "demi_cercle". Cles de `depart` (ColumnOptions), toutes
// requises : piedestal, entablement, enveloppe, segments_courbe, segments_fut,
// volutes_ioniques, conges, entasis, cannelures, echantillons_cannelure,
// anneaux_tete d'unite 1, elancement d'unite ratio (K-3).
//
// Sorties, vers le contexte (ColumnDerivationContext) :
//
//   colonne.marque (nom, valeur)                    cote nommee (ColumnMarkName)
//   colonne.resultat (p)                            profil final, hauteur = haut
//
// Refus (std::invalid_argument, categorie primitive), motif prefixe du
// terminal :
//   - ordre absent des donnees : « <source> <ordre> : ordre absent de la source » ;
//   - bloc en lacune, ou fut en lacune (cle "fut") lu par colonne.fut, puis le
//     bloc fut_haut en lacune qu'il lit : « <source> <ordre> : configuration
//     indisponible : bloc <cle> : <raison> (<pointeur JSON>) » (K-6) ;
//   - bloc absent sans lacune, et toute faute de ProfileAssembler ou
//     d'AppendShaft : leur message ;
//   - mot d'enumeration inconnu, marque inconnue ou donnee deux fois ;
//   - module hors de [-FLT_MAX, FLT_MAX] ; toute faute du tour, des volutes ou
//     de l'ornement : leur message.
// Un contexte d'un autre type que ColumnDerivationContext * est une faute de
// programmation (std::logic_error). Sans contexte, marques et resultat sont
// sans effet.
//
// ============================================================================

#include <array>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <cgarchi/classical_profile.h>
#include <cgarchi/parameterized_classical.h>
#include <cgarchi/shape_grammar_core.h>
#include <cgarchi/shape_grammar_core_library.h>

namespace cgarchi::shape_grammar
{

// Cotes nommees du profil, celles que lit ComputeClassicalColumnLevels.
enum class ColumnMark { PedestalTop, ShaftFoot, ShaftTop, CapitalBottom, CapitalTop, EntablatureFoot };
constexpr std::size_t kColumnMarkCount = 6;

// Nom de la marque dans la grammaire : "pedestalTop", "shaftFoot", "shaftTop",
// "capitalBottom", "capitalTop", "entablatureFoot".
const char *ColumnMarkName (ColumnMark mark);

// Contexte [A-10] d'une derivation de la grammaire de colonne, passe par
// adresse : std::any contenant un ColumnDerivationContext *.
struct ColumnDerivationContext
{
	// Entree. Donnees lues par colonne.ordre a la place de ClassicalOrders
	// (auteur).Find (ordre) ; nul : donnees embarquees. Leur source et leur ordre
	// doivent etre ceux des parametres (refus sinon). L'objet designe doit vivre
	// pendant la derivation.
	const classical::OrderData *order = nullptr;

	// Sorties. Apres une faute, ce que les terminaux ont ecrit avant elle.
	std::optional<classical::ColumnProfile>                     profile;   // colonne.resultat
	std::array<std::optional<double>, kColumnMarkCount>         marks;     // colonne.marque, y du profil
	// colonne.acanthe, un element par appel qui construit un ornement (mot
	// autre que aucun) : debord_becs recu, 0 s'il est absent.
	std::vector<float>                                          beakOverhangs;
	// colonne.acanthe, un element par appel qui construit un ornement : vrilles
	// recu (1 : true), false s'il est absent.
	std::vector<bool>                                           cornerTendrils;
	// colonne.acanthe, un element par appel qui construit un ornement :
	// helices_jointives recu (1 : true), false s'il est absent.
	std::vector<bool>                                           jointHelices;
};

// Declaration de la bibliotheque `colonne`.
LibraryDeclaration ColumnLibrary ();

// Texte de data/grammar_column_orders.grammar, embarque a la construction.
std::string_view ColumnOrdersGrammarText ();

// Grammaire embarquee, chargee une fois contre un registre qui ne contient que
// `colonne` (statique locale, valide pour la duree du programme).
std::shared_ptr<const GrammarTree> ColumnOrdersGrammar ();

// Grammaire de colonne `text`, chargee contre un registre qui ne contient que
// `colonne` ; `source` nomme le document dans les erreurs. Leve GrammarError.
// Une grammaire externe n'a pas d'autre garantie que celles du chargeur
// (Dt-55) : elle doit declarer les parametres de ColumnMeshParameters, et
// appeler colonne.resultat une fois.
std::shared_ptr<const GrammarTree> LoadColumnGrammar (std::string_view text, const std::string &source);

// Valeurs des parametres de la grammaire pour `order` et `options` : auteur et
// ordre de `order` (options.order n'est pas lu), puis chaque champ de
// `options`. Les reels s'ecrivent en std::numeric_limits<double>::max_digits10
// chiffres significatifs (K-4) : la lecture par strtod rend le meme double.
GrammarParameters ColumnProfileParameters (const classical::OrderData &order, const classical::ColumnOptions &options);

// Profil et cotes derives par la grammaire embarquee.
struct ColumnGrammarProfile
{
	classical::ColumnProfile                            profile;
	std::array<std::optional<double>, kColumnMarkCount> marks;
};

// Derive `parameters` (sortie = profil) par `grammar` avec `order` en entree du
// contexte (nul : donnees embarquees). Leve GrammarError
// (std::invalid_argument) a la premiere faute, et std::logic_error si la
// derivation ne rend pas de profil.
ColumnGrammarProfile DeriveColumnGrammarProfile (const std::shared_ptr<const GrammarTree> &grammar,
                                                 const GrammarParameters &parameters,
                                                 const classical::OrderData *order = nullptr);

// DeriveColumnGrammarProfile (ColumnOrdersGrammar (), parameters, order).
ColumnGrammarProfile DeriveColumnGrammarProfile (const GrammarParameters &parameters,
                                                 const classical::OrderData *order = nullptr);

// DeriveColumnGrammarProfile (ColumnProfileParameters (order, options), &order).
ColumnGrammarProfile DeriveColumnGrammarProfile (const classical::OrderData &order, const classical::ColumnOptions &options);

// Valeurs des parametres de la grammaire, sortie = maillage :
// ColumnProfileParameters (order, ColumnOptionsOf (order, settings)), puis
// module (K-4), segments_radiaux, volutes et ornements ; debord_becs
// (beakOverhang, K-4) seulement s'il n'est pas 0, si bien qu'une grammaire qui
// ne le declare pas reste instanciable au defaut (registre AC-97) ; vrilles
// (cornerTendrils, "1") seulement s'il est true, meme raison (AC-110) ;
// helices_jointives (jointHelices, "1") seulement s'il est true (AC-111). Leve
// std::invalid_argument si capitalOrnaments est hors de
// [0, kCapitalOrnamentsCount) ou beakOverhang hors de [0, 1] (NaN compris).
GrammarParameters ColumnMeshParameters (const classical::OrderData &order, const ClassicalColumnSettings &settings);

using ColumnMarks = std::array<std::optional<double>, kColumnMarkCount>;

// Maillage de la colonne par `grammar` (sortie = maillage), avec le profil, ses
// conflits de plan et ses cotes : implementation de BuildClassicalColumnMesh,
// dont les messages portent le nom. Controles, dans cet ordre : source et ordre
// (CheckedOrder), capitalOrnaments et beakOverhang, declaration de debord_becs
// par `grammar` si beakOverhang n'est pas 0 (refus « Leaf tip overhang
// (beakOverhang <v>) demande, mais la grammaire ne declare pas le parametre
// 'debord_becs' ... »), declaration de vrilles si cornerTendrils (refus
// « Corner tendrils (cornerTendrils) demande, mais la grammaire ne declare pas
// le parametre 'vrilles' ... »), declaration de helices_jointives si
// jointHelices (refus « Joint helices (jointHelices) demande, mais la
// grammaire ne declare pas le parametre 'helices_jointives' ... »),
// derivation, CheckSourceOrnaments, puis, si
// beakOverhang n'est pas 0, debord_becs recu par chaque appel de
// colonne.acanthe qui construit un ornement (absent : 0) egal a beakOverhang
// (refus « ... demande, mais colonne.acanthe recoit debord_becs <w> ... »),
// et, si cornerTendrils, vrilles recu par chacun de ces appels egal a 1
// (refus « ... demande, mais colonne.acanthe recoit vrilles 0 ... »), et, si
// jointHelices, helices_jointives recu par chacun de ces appels egal a 1
// (refus « ... demande, mais colonne.acanthe recoit helices_jointives 0 ... ») ;
// une grammaire sans un tel appel n'est pas refusee (Dt-89) ; une
// configuration que ce dernier refuse a donc ete derivee, cloture comprise
// (Dt-64). Le maillage est celui du puits (sommets et faces), sans normale.
// `profileOut`, `conflictsOut` (FindPlanConflicts) et `marksOut` ne sont ecrits
// qu'en cas de succes. Leve std::invalid_argument (GrammarError compris) a la
// premiere faute.
std::unique_ptr<Mesh> BuildColumnGrammarMesh (const std::shared_ptr<const GrammarTree> &grammar,
                                              const ClassicalColumnSettings &settings,
                                              classical::ColumnProfile *profileOut = nullptr,
                                              std::vector<classical::PlanConflict> *conflictsOut = nullptr,
                                              ColumnMarks *marksOut = nullptr);

// BuildColumnGrammarMesh (ColumnOrdersGrammar (), ...).
std::unique_ptr<Mesh> BuildColumnGrammarMesh (const ClassicalColumnSettings &settings,
                                              classical::ColumnProfile *profileOut = nullptr,
                                              std::vector<classical::PlanConflict> *conflictsOut = nullptr,
                                              ColumnMarks *marksOut = nullptr);

// Cotes de la colonne par `grammar` (sortie = profil) : implementation de
// ComputeClassicalColumnLevels, dont les messages portent le nom. Controles,
// dans cet ordre : source et ordre (CheckedOrder), derivation,
// CheckSourceOrnaments. Les cotes sont les marques fois LatheScale, sauf `foot`
// (premier sommet du profil), `top` (hauteur du profil) et `shaftFoot`
// (ShaftZone::foot) : la marque shaftFoot est la cote d'assemblage lue par
// colonne.fut, sous les membres hors module de la base. pedestalTop et
// entablatureFoot ne sont lues que si piedestal et entablement sont coches.
// Leve std::runtime_error si une marque requise manque ou si le profil n'a ni
// sommet ni fut.
ClassicalColumnLevels ComputeColumnGrammarLevels (const std::shared_ptr<const GrammarTree> &grammar,
                                                  const ClassicalColumnSettings &settings);

} // namespace cgarchi::shape_grammar
