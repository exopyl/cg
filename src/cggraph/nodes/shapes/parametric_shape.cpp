#include "parametric_shape.h"

#include <algorithm>
#include <deque>
#include <map>

#include "../../../cgmesh/mesh.h"
#include "../../../cgmesh/parameterized.h"
#include "../../../cgmesh/parametric_catalog.h"
#include "../node_support.h"
#include "../value_types.h"
#include "shape_catalog.h"

namespace cggraph_nodes
{

namespace
{

// Reserve COMMUNE aux formes emballees par cet adaptateur -- elle vient de la
// lecture des corps, pas de leurs declarations. Concatenee a la reserve propre
// de chaque forme, quand celle-ci en a une.
#define SHAPE_CAVEAT_COMMON                                                     \
	"le constructeur de la forme appelle Regenerate () : chaque evaluation "    \
	"paie une generation JETEE, aux valeurs par defaut, avant celle qui "       \
	"compte. Et Regenerate () ne verifie pas ce que son generateur rend -- "    \
	"seule l'eponge de Menger teste le pointeur avant ComputeNormals (). "      \
	"Les bornes vivent dans Parameter, pas dans le ParamSet : c'est "           \
	"l'adaptateur qui les applique."

const cggraph::NodeDesc &DescOf (const ShapeBinding &binding);

} // namespace

// GetParameters () est relu AVANT chaque ecriture, et ce n'est pas une
// precaution de style : les bornes de « Iterations » du L-systeme sont celles
// du systeme courant, qui vient d'etre pose par l'iteration precedente. Une
// liste relevee une seule fois donnerait les bornes du systeme par defaut.
void ApplyShapeParams (IParameterized &shape, const cggraph::ParamSet &params)
{
	const std::size_t count = shape.GetParameters ().size ();
	for (std::size_t i = 0; i < count; ++i)
	{
		std::vector<Parameter> declared = shape.GetParameters ();
		if (i >= declared.size ())
			break;
		Parameter &p = declared[i];
		const std::string &name = p.Id ();

		switch (p.GetType ())
		{
		case Parameter::INT:
		{
			int v = GetInt (params, name, p.GetInt ());
			v = std::max (p.GetMinInt (), std::min (p.GetMaxInt (), v));
			p.SetInt (v);
			break;
		}
		case Parameter::ENUM:
		{
			// MakeEnum ne pose ni min ni max : la borne est la liste de choix.
			int v = GetInt (params, name, p.GetInt ());
			const int last = static_cast<int> (p.GetChoices ().size ()) - 1;
			v = std::max (0, std::min (last < 0 ? 0 : last, v));
			p.SetInt (v);
			break;
		}
		case Parameter::FLOAT:
		{
			float v = GetFloat (params, name, p.GetFloat ());
			v = std::max (p.GetMinFloat (), std::min (p.GetMaxFloat (), v));
			p.SetFloat (v);
			break;
		}
		case Parameter::BOOL:
			p.SetBool (GetBool (params, name, p.GetBool ()));
			break;
		case Parameter::STRING:
			// Sans bornes par nature. Aucune forme de ce catalogue n'en expose
			// aujourd'hui -- la seule qui le fasse, le texte 3D, tient sa police
			// d'un constructeur et n'entre donc pas ici.
			p.SetString (GetString (params, name, p.GetString ()));
			break;
		}
	}
}

void DeclareShapeParams (IParameterized &shape, cggraph::ParamSet &params)
{
	for (Parameter &p : shape.GetParameters ())
	{
		switch (p.GetType ())
		{
		case Parameter::INT:
		case Parameter::ENUM:
			params.SetInt (p.Id (), p.GetInt ());
			break;
		case Parameter::FLOAT:
			params.SetFloat (p.Id (), p.GetFloat ());
			break;
		case Parameter::BOOL:
			params.SetBool (p.Id (), p.GetBool ());
			break;
		case Parameter::STRING:
			params.SetString (p.Id (), p.GetString ());
			break;
		}
	}
}

namespace
{

// Ce que la couche ajoute a une forme du catalogue : son libelle de noeud et sa
// reserve. La forme est designee par son identifiant au catalogue, qui est aussi
// le type du noeud : un renommage de la forme ne retire pas la liaison.
struct ShapeNote
{
	const char *shapeId;
	const char *label;
	const char *caveat;
};

const std::vector<ShapeNote> &ShapeNotes ()
{
	static const std::vector<ShapeNote> notes = {
		{ "shape.cube", "Cube",
		  SHAPE_CAVEAT_COMMON " CreateCube rend une arete de 2 : « Edge length » "
		  "est applique en facteur edge/2 apres coup, donc c'est bien l'arete "
		  "finale" },
		{ "shape.sphere", "Sphere", SHAPE_CAVEAT_COMMON },
		{ "shape.cylinder", "Cylindre", SHAPE_CAVEAT_COMMON },
		{ "shape.cone", "Cone", SHAPE_CAVEAT_COMMON },
		{ "shape.capsule", "Capsule", SHAPE_CAVEAT_COMMON },
		{ "shape.torus", "Tore", SHAPE_CAVEAT_COMMON },
		{ "shape.seashell", "Coquillage", SHAPE_CAVEAT_COMMON },
		{ "shape.seashell.von_seggern", "Coquillage (von Seggern)", SHAPE_CAVEAT_COMMON },
		{ "shape.klein_bottle", "Bouteille de Klein", SHAPE_CAVEAT_COMMON },
		{ "shape.breather", "Breather", SHAPE_CAVEAT_COMMON },
		{ "shape.hyperbolic_paraboloid", "Paraboloide hyperbolique",
		  SHAPE_CAVEAT_COMMON " les bornes de xmin/ymin sont negatives et celles "
		  "de xmax/ymax positives : rien n'empeche un domaine degenere a zero, "
		  "qui rend une nappe vide sans le dire" },
		{ "shape.monkey_saddle", "Selle de singe",
		  SHAPE_CAVEAT_COMMON " meme domaine degenerable que le paraboloide" },
		{ "shape.blobs", "Blobs",
		  SHAPE_CAVEAT_COMMON " meme domaine degenerable que le paraboloide" },
		{ "shape.drop", "Goutte",
		  SHAPE_CAVEAT_COMMON " meme domaine degenerable que le paraboloide" },
		{ "shape.knot.torus", "Noeud torique", SHAPE_CAVEAT_COMMON },
		{ "shape.knot.cinquefoil", "Noeud quintefeuille", SHAPE_CAVEAT_COMMON },
		{ "shape.knot.trefoil", "Noeud de trefle", SHAPE_CAVEAT_COMMON },
		{ "shape.borromean_rings", "Anneaux borromeens", SHAPE_CAVEAT_COMMON },
		{ "shape.helicoid", "Helicoide", SHAPE_CAVEAT_COMMON },
		{ "shape.corkscrew", "Tire-bouchon", SHAPE_CAVEAT_COMMON },
		{ "shape.mobius_strip", "Ruban de Mobius", SHAPE_CAVEAT_COMMON },
		{ "shape.radial_wave", "Onde radiale", SHAPE_CAVEAT_COMMON },
		{ "shape.guimard", "Guimard", SHAPE_CAVEAT_COMMON },
		{ "shape.menger_sponge", "Eponge de Menger",
		  SHAPE_CAVEAT_COMMON " MengerSponge::ToMesh peut rendre NUL, seul cas du "
		  "catalogue ou Regenerate () laisse m_pMesh nul plutot que de dereferencer "
		  "-- l'adaptateur rend alors un echec. Le niveau 4 vaut 20^4 cubes" },
		{ "shape.lsystem", "L-systeme",
		  SHAPE_CAVEAT_COMMON " le plafond d'iterations depend du SYSTEME et le "
		  "corps le rapplique sur une copie, donc un reglage trop haut est "
		  "silencieusement ramene ; le trace est de surcroit tronque a 60 000 "
		  "segments sans avertissement, et les reglages Height/Join/Cap n'ont "
		  "d'effet qu'en mode Extrusion" },
		{ "shape.gothic.block", "Bloc gothique",
		  SHAPE_CAVEAT_COMMON " CreateBlock n'est pas verifie avant "
		  "ComputeNormals ()" },
		{ "shape.gothic.rose_window", "Rose gothique (roue)",
		  SHAPE_CAVEAT_COMMON " Derivee de la grammaire embarquee rose-roue/v2 "
		  "(sortie = maillage). Le produit des bornes admet des combinaisons hors "
		  "du domaine faisable du compartiment : la generation rend alors un "
		  "maillage VIDE (LastError), pas une exception. Une tete trilobee trop "
		  "etroite retombe sur le plein cintre (FeatureDropped, Warnings ())" },
		{ "shape.gothic.rose_zones", "Rose gothique (zones)",
		  SHAPE_CAVEAT_COMMON " Derivee de la grammaire embarquee rose-zones/v2 "
		  "(sortie = maillage) ; la zone exterieure compte toujours le double de "
		  "compartiments de la zone interieure. Le produit des bornes admet des "
		  "combinaisons que la grammaire refuse : la generation rend alors un "
		  "maillage VIDE (LastError), pas une exception. Lobe ratio et Lobe "
		  "spacing n'agissent que sur la tete Trefoil on jambs, Arcature width "
		  "que sur une zone exterieure Offset, Outer floor que sur Arc. Une tete "
		  "trilobee trop etroite retombe sur le plein cintre, des ecoincons trop "
		  "petits restent aveugles (FeatureDropped, Warnings ())" },
		{ "shape.gothic.church", "Eglise gothique",
		  SHAPE_CAVEAT_COMMON " Derivee de la grammaire embarquee gothic-church/v2, "
		  "en metres : nef et bas-cotes voutes d'ogives, arcs-boutants, abside a cinq "
		  "pans, charpentes, sans transept ni tours. Les hauteurs sont des parts de la "
		  "largeur ou de la hauteur de la nef. Le produit des bornes admet des "
		  "combinaisons que la grammaire refuse (voute du bas-cote plus haute que le "
		  "sol du triforium, triforium trop bas pour son arcature, culees plus "
		  "longues que les contreforts) : la generation rend alors un maillage VIDE "
		  "(LastError), pas une exception. Pieces fermees qui se penetrent, sans "
		  "union ; 109 332 faces par defaut, 208 948 a neuf travees et 64 segments. "
		  "Glazing : vitrages et barlotieres, a No par defaut. Lancets : une fenetre "
		  "trop etroite en garde moins, ou aucune" },
		{ "shape.gothic.small_church", "Petite eglise gothique",
		  SHAPE_CAVEAT_COMMON " Derivee de la grammaire embarquee "
		  "gothic-small-church/v2, en metres, d'apres Nesles-la-Vallee en Ile-de-France : nef a "
		  "piles rondes et voutes sexpartites, triforium a passage, deux bas-cotes sous appentis, "
		  "murs boutants caches sous ces appentis, abside a cinq pans ; ni transept, ni "
		  "arc-boutant, ni tour. Le produit des bornes admet des combinaisons que la grammaire "
		  "refuse (voute sous le plein cintre, grandes arcades plus hautes que le sol du "
		  "triforium, appentis trop plat) : la generation rend alors un maillage VIDE (LastError), "
		  "pas une exception. Pieces fermees qui se touchent ou se penetrent, sans union. "
		  "Triforium = None : mur plein. Glazing : vitrages et barlotieres, a No par defaut" },
		{ "shape.classical.column", "Colonne classique (Vignole)",
		  SHAPE_CAVEAT_COMMON " Les donnees des cinq ordres sont embarquees ; une "
		  "generation en echec rend un maillage VIDE (LastError), pas une "
		  "exception. Seules les volutes ioniques sont modelisees (coussinets "
		  "concatenes au tour, sans union) ; volutes composites, feuillages et "
		  "ornements de l'entablement ne le sont pas" },
		{ "shape.classical.colonnade", "Colonnade classique (Vignole)",
		  SHAPE_CAVEAT_COMMON " Colonnes, entablement file et familles d'ornements sont "
		  "des coques fermees concatenees, sans union ; au-dela de 300 000 faces, "
		  "Warnings () le signale (12 colonnes cannelees a volutes en approchent "
		  "le million)" },
		{ "shape.classical.greek_temple", "Temple grec (monument releve)",
		  "le constructeur ne construit rien : chaque evaluation ne paie que la "
		  "generation qui compte. Les bornes vivent dans Parameter, pas dans le "
		  "ParamSet : c'est l'adaptateur qui les applique. Construit depuis le "
		  "document embarque du monument (BuildMonumentMesh), en millimetres. "
		  "Hephaistos complet par defaut : 1 639 140 faces, 1 016 552 sans Interior ; "
		  "Ares n'a que sa krepis (48 faces), monument partiel signale par "
		  "Warnings () ; le Parthenon est complet : sa krepis, ses 46 "
		  "colonnes, son entablement, son fronton, sa cella, ses porches, sa frise, "
		  "ses murs transversaux eleves, la colonnade de son naos et les plafonds "
		  "de ses pteras est, ouest, nord et sud et de ses porches "
		  "(2 870 480 faces, 1 495 568 sans Interior), maillage lourd signale "
		  "par Warnings (). "
		  "Une generation en echec rend un maillage VIDE (LastError)" },
		{ "shape.classical.tholos", "Tholos (temple rond de Vitruve)",
		  SHAPE_CAVEAT_COMMON " Derivee de la grammaire embarquee tholos/v2, en "
		  "metres ; Columns et Tread a 0 valent le nombre et le giron de la fiche "
		  "pour le type. Le produit des bornes admet des combinaisons que la "
		  "grammaire refuse (moins de 4 colonnes, giron sous 0,1 d, plinthes qui "
		  "se recouvrent, coupole au-dela de la limite de faces) : la generation "
		  "rend alors un maillage VIDE (LastError), pas une exception. Colonnes "
		  "concatenees sans union ; 422 304 faces par defaut, 554 264 pour le "
		  "periptere ; avec le toit conique (Roof), 275 616 et 389 464" },
		{ "shape.romanesque.church", "Eglise romane",
		  SHAPE_CAVEAT_COMMON " Derivee de la grammaire embarquee "
		  "romanesque-church/v2, en metres : type rural du Beauvaisis, nef unique "
		  "et, selon Sanctuary, salle carree voutee en berceau ou abside en "
		  "cul-de-four, relevee de Sanctuary steps marches. Le produit des bornes admet des "
		  "combinaisons que la grammaire refuse (fenetre trop large pour la "
		  "travee, sanctuaire plus large que la nef, portail ou pignon de portail "
		  "trop haut, baies de cloches trop larges) : la generation rend alors un maillage VIDE "
		  "(LastError), pas une exception. Pieces fermees qui se touchent ou se "
		  "penetrent, sans union ; Bell openings, Bell opening width et Belfry "
		  "width sans effet si Belfry = None. Cornices, String courses, Opening "
		  "surrounds et Quoins : corniche du Beauvaisis, petite arcature sur "
		  "corbeaux (Arcaded), ou a modillons (Corbels), chaperon du clocher-mur, "
		  "bandeaux, encadrements des baies et chaines d'angle de pierre, omis la "
		  "ou ils rencontreraient une baie, un toit ou un contrefort. Portal "
		  "columns et Tympanum : colonnettes et archivoltes des ressauts, sans "
		  "effet si Portal orders = 0 ; linteau et tympan, sans corbeaux si Plain, "
		  "omis s'ils laissaient moins de 1,9 m de passage. Gabled portal, a No par "
		  "defaut : avant-corps a pignon. Corner buttresses : contreforts d'angle "
		  "en equerre. Spire : couverture de la tour, sans effet sans elle. Door leaves : vantaux de bois ferres, ouverts "
		  "vers l'interieur, omis s'ils n'ont pas la place de pivoter. Glazing : "
		  "vitrages opaques et barlotieres. Bells : cloches de bronze et, dans la "
		  "tour, leur plancher et leur beffroi, sans effet si Belfry = None. "
		  "Ridge tiles : tuiles faitieres de la nef et du clocher-mur, tuiles "
		  "d'aretier et chapeau de la tour" },
		{ "shape.romanesque.basilica", "Basilique romane",
		  SHAPE_CAVEAT_COMMON " Derivee de la grammaire embarquee "
		  "romanesque-basilica/v2, en metres, type charpente du Beauvaisis : nef a grandes arcades, deux "
		  "bas-cotes, une abside, une charpente, sans transept ni clocher. Le produit "
		  "des bornes admet des combinaisons que la grammaire refuse (arcades plus "
		  "hautes que l'appentis, fenetres hautes prises dans le toit des "
		  "bas-cotes, abside plus large que la nef) : la generation rend alors un "
		  "maillage VIDE (LastError), pas une exception. Pieces fermees qui se "
		  "touchent ou se penetrent, sans union ; Cornices, String courses, "
		  "Opening surrounds et Quoins, a No par defaut : corniches a modillons, "
		  "bandeaux, encadrements des fenetres et chaines d'angle de pierre ; Door "
		  "leaves et Glazing, de meme a None et No : vantaux de bois ferres, "
		  "vitrages opaques et barlotieres ; Tympanum, a No aussi : linteau et "
		  "tympan du portail. Sanctuary steps : marches de l'abside ; Lower window "
		  "ratio : elancement des fenetres basses. Ridge tiles, a Yes par defaut : "
		  "tuiles faitieres de la nef" },
		{ "shape.romanesque.vaulted", "Eglise romane voutee",
		  SHAPE_CAVEAT_COMMON " Derivee de la grammaire embarquee "
		  "romanesque-vaulted/v2, en metres, type du Poitou : berceau central brise ou en plein "
		  "cintre, bas-cotes en demi-berceaux ou, selon Aisle vaults, en voutes d'aretes, nef sans fenetres hautes, toit unique, une "
		  "abside, sans transept. Belfry = Tower, None par defaut : tour carree a "
		  "l'ouest, qui prend le portail et la fenetre de facade, sous un cone de pierre ou "
		  "un toit de tuiles, avec ses cloches. Le produit des bornes admet des "
		  "combinaisons que la grammaire refuse (toit trop bas pour les voutes, "
		  "arcades plus hautes que la naissance du berceau, abside plus large que "
		  "la nef) : la generation rend alors un maillage VIDE (LastError), pas une "
		  "exception. Pieces fermees qui se touchent ou se penetrent, sans union. "
		  "Aisle width regle aussi la hauteur des bas-cotes ; Vault pointedness ne "
		  "touche que les voutes ; Arcade, Window et Portal pointedness brisent les "
		  "grandes arcades, les fenetres et le portail, en plein cintre par defaut. "
		  "Facade, a Poitevin par defaut : arcatures sur colonnettes, bandeaux et "
		  "portail a colonnettes, omis faute de place ; Plain, facade nue. "
		  "Aisle apses, a No par defaut : une absidiole au bout de chaque bas-cote, "
		  "dont Aisle apse diameter et height, sans effet sinon, reglent la largeur et "
		  "la naissance de la voute. "
		  "Cornices, Opening surrounds, Door leaves et Glazing, actifs par defaut : "
		  "corniches a modillons ou, aux bas-cotes, a petits arcs (Arches), "
		  "encadrements des fenetres, vantaux de bois ferres, vitrages opaques et "
		  "barlotieres, omis la ou ils rencontreraient une "
		  "baie, un toit ou une pile" },
		{ "shape.romanesque.provence", "Eglise romane de Provence",
		  SHAPE_CAVEAT_COMMON " Derivee de la grammaire embarquee "
		  "romanesque-provence/v2, en metres, d'apres Saint-Gabriel pres de Tarascon : une nef, "
		  "berceau brise ou en plein cintre sur doubleaux a ressauts, niches entre les pilastres, "
		  "contreforts, toit de tuiles pose sur la maconnerie, abside ronde au sol releve ; ni "
		  "charpente, ni colonne dans la nef, ni clocher. Le produit des bornes admet des "
		  "combinaisons que la grammaire refuse (clef sous le plein cintre, voute trop pres de la "
		  "tuile, abside plus large que la nef) : la generation rend alors un maillage VIDE "
		  "(LastError), pas une exception. Pieces fermees qui se touchent ou se penetrent, sans "
		  "union. Niche depth = 0 : murs lisses, Niche width sans effet ; Buttress projection = 0 : "
		  "ni contreforts, ni effet de Buttress width. Facade = Saint-Gabriel : deux arcs, portail "
		  "a colonnes et fronton, oculus a anneaux, refusee sur un edifice trop petit ; Plain : mur "
		  "nu a portail et oculus. Fenetres au sud seulement" }
	};
	return notes;
}

} // namespace

std::size_t ShapeNoteCount ()
{
	return ShapeNotes ().size ();
}

const std::vector<ShapeBinding> &ShapeBindings ()
{
	static const std::vector<ShapeBinding> bindings = [] {
		std::vector<ShapeBinding> out;
		out.reserve (ShapeNotes ().size ());
		for (const ShapeNote &note : ShapeNotes ())
			if (const ParametricShapeEntry *entry = FindCatalogShapeById (note.shapeId))
				out.push_back ({ entry, entry->id, note.label, note.caveat });
		return out;
	}();
	return bindings;
}

const ShapeBinding *FindShapeBinding (const std::string &typeName)
{
	for (const ShapeBinding &binding : ShapeBindings ())
		if (typeName == binding.typeName)
			return &binding;
	return nullptr;
}

namespace
{

// Un descripteur par type, construits TOUS en une fois : leur adresse est
// distribuee, donc aucun ne doit bouger, et une construction paresseuse au fil
// des demandes serait une ecriture concurrente de plus.
struct DescTable
{
	std::deque<cggraph::NodeDesc> storage;
	std::map<std::string, const cggraph::NodeDesc *> byName;
};

const DescTable &Descs ()
{
	static const DescTable table = [] {
		DescTable t;
		for (const ShapeBinding &binding : ShapeBindings ())
		{
			cggraph::NodeDesc d;
			d.typeName = binding.typeName;
			// Aucune entree, et c'est la definition meme d'un generateur sans
			// ressource : tout ce qu'il consomme est un parametre.
			d.outputs.push_back ({ "maillage", Types ().mesh, false });
			t.storage.push_back (std::move (d));
			t.byName[binding.typeName] = &t.storage.back ();
		}
		return t;
	}();
	return table;
}

const cggraph::NodeDesc &DescOf (const ShapeBinding &binding)
{
	const DescTable &table = Descs ();
	auto it = table.byName.find (binding.typeName);
	// La liaison vient de ShapeBindings (), qui a construit la table : la
	// recherche ne peut pas echouer.
	return *it->second;
}

} // namespace

ParametricShapeNode::ParametricShapeNode (const ShapeBinding &binding)
	: m_binding (&binding), m_desc (&DescOf (binding))
{
	// Les valeurs par defaut du noeud sont celles de la forme, relevees sur une
	// instance neuve. C'est la seule facon de les connaitre : elles ne sont
	// declarees nulle part ailleurs que dans les membres de la classe emballee.
	std::unique_ptr<IParameterized> shape = binding.shape->make ();
	if (shape == nullptr)
		return;
	DeclareShapeParams (*shape, GetParams ());
}

const cggraph::NodeDesc &ParametricShapeNode::GetDesc () const
{
	return *m_desc;
}

bool ParametricShapeNode::Compute (cggraph::EvalContext &ctx, const cggraph::ValueList &in,
                                   cggraph::ValueList &out)
{
	(void)ctx;
	(void)in;

	// La forme est construite ICI, et jetee a la sortie : le noeud n'en detient
	// AUCUNE entre deux calculs. Ce n'est pas de la frugalite -- deux
	// evaluations concurrentes du meme graphe partageraient l'objet, et
	// Regenerate () ecrit dedans. Une instance par calcul rend la question sans
	// objet.
	std::unique_ptr<IParameterized> shape = m_binding->shape->make ();
	if (shape == nullptr)
		return false;

	ApplyShapeParams (*shape, GetParams ());
	shape->Regenerate ();

	// CESSION : TakeMesh () transfere la propriete du maillage de travail. Le
	// recopier ici doublerait le pic pour rien.
	std::shared_ptr<Mesh> mesh (shape->TakeMesh ());
	if (mesh == nullptr)
		return false;

	out[0] = cggraph::Value::Make (Types ().mesh, std::move (mesh));
	return true;
}

#undef SHAPE_CAVEAT_COMMON

} // namespace cggraph_nodes
