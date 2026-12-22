// cgarchi-cli : acces en ligne de commande aux colonnes des cinq ordres
// (cgarchi), d'apres Vignole ou un autre auteur, et a leurs donnees embarquees.
//
//   cgarchi-cli column    --settings <fichier|-> --out <chemin.obj|.glb|.stl> [--grammar <fichier.grammar>]
//   cgarchi-cli colonnade --settings <fichier|-> --out <chemin> [--columns N] [--no-ornaments]
//   cgarchi-cli levels    --settings <fichier|-> [--grammar <fichier.grammar>]
//   cgarchi-cli defaults  [--order <ordre>] [--source <source>]
//   cgarchi-cli data      orders [--source <source>] | hephaistos
//   cgarchi-cli grammar   <id|fichier> [--param nom=valeur]... --glb <chemin.glb>
//   cgarchi-cli rose      svg <sortie.svg> [--grammar <id|fichier|->] [--preset <nom|fichier>] [--param nom=valeur]...
//   cgarchi-cli rose      roughness [--grammar <id|fichier|->] [--preset <nom|fichier>] [--param nom=valeur]...
//
// `grammar` derive une grammaire .grammar des bibliotheques `temple`
// (shape_grammar_temple.h), `colonne` (shape_grammar_column.h), `rose`
// (shape_grammar_rose.h) et `tholos` (shape_grammar_tholos.h) : `<id>` egal a
// l'identifiant d'une grammaire embarquee (doric-temple/v2,
// colonne-cinq-ordres/v2, rose-roue/v2, rose-zones/v2, tholos/v2) la choisit, sinon l'argument est le chemin d'un fichier. Les parametres absents
// prennent leur valeur par defaut ; les grammaires de colonne et de rose
// n'emettent de pieces qu'avec `--param sortie=maillage`. Une grammaire qui
// declare `uses rose` est derivee avec un RoseDerivationContext, close par
// FinishRoseDerivation ; son rapport de construction sort sous `rose_report`,
// ou sous `report` si la derivation ne laisse aucun maillage. La sortie par
// defaut des grammaires de rose est `region` : sans `--param sortie=maillage`, aucun
// GLB n'est ecrit (refus "maillage vide") ; ses calques 2D sortent par `rose`. La
// derivation est faite entiere en memoire, puis le GLB ecrit en millimetres,
// comme le noeud shape.classical.greek_temple, avec ses aretes vives
// (BuildCreaseSplitMesh) : un refus n'ecrit aucun fichier.
//
// `rose` derive par DeriveRose la grammaire de `--grammar` : identifiant d'une
// grammaire de rose embarquee (rose-roue/v2, rose-zones/v2), sinon chemin d'un
// fichier charge contre la seule bibliotheque `rose`, `-` pour l'entree
// standard ; sans l'option, la grammaire du prereglage s'il y en a un, sinon
// rose-roue/v2. Une grammaire inconnue (ni
// embarquee, ni fichier lisible) ou `--grammar` donne deux fois est une ligne de commande invalide (code 2) ; un
// fichier que le chargeur refuse est un refus (code 1). `--preset` nomme un
// prereglage embarque (paris-ouest) ou le chemin d'un fichier .params
// (LoadRosePreset, shape_grammar_rose_preset.h) ; ses parametres sont appliques
// d'abord, chaque `--param` les remplace ensuite. Un prereglage inconnu,
// illisible ou refuse par le chargeur, `--preset` donne deux fois ou `-`, une
// grammaire du prereglage inconnue, ou `--grammar` d'un autre identifiant que
// la `grammaire` du prereglage, sont une ligne de commande invalide (code 2).
// La grammaire derivee
// sort sous `grammar`, avec les parametres (prereglage, puis `--param`, defauts sinon), rendus sous `parameters` avec leurs
// valeurs instanciees, defauts compris ; avec un prereglage, `preset` rend son
// nom, sa restitution, sa mention en clair, ses sources et les parametres
// remplaces par `--param`. Une erreur du rapport est un refus
// (code 1) qui le joint. `rose svg` ecrit les calques pierre, verre et lignes
// (RoseLayersToSvg : repere canonique de diametre 200, viewBox du disque et
// d'une demi-epaisseur de trait, fill-rule evenodd ; avec un prereglage, le
// <title> porte son nom, sa mention et ses sources) et rend les aires des calques et l'ecart de
// partition au cadre accroche (MeasureRoseAreas). `rose roughness` rend, pour
// chaque dessin, les comptes de boites s5..s8, Ps et Pr (MeasureRoseRoughness :
// image de 1024 x 1024 du disque canonique), avec la bande m +/- 2 sigma de SH
// pour la pierre et le verre (indicative, pas un critere).
//
// Les reglages sont un document "classical-column/v1"
// (src/cgarchi/schemas/classical-column-v1.schema), lu par
// LoadClassicalColumnFromJson ; son champ facultatif `source` choisit les
// donnees (vignole par defaut). Une configuration absente des donnees de la
// source est un refus (code 1) qui la nomme. `column` et `levels` derivent la
// grammaire embarquee colonne-cinq-ordres/v2, ou celle du fichier `--grammar`,
// chargee contre la seule bibliotheque `colonne` et instanciee avec les
// parametres que les reglages fixent (ColumnMeshParameters) : elle doit les
// declarer tous ; un fichier JSON (premier caractere non blanc `{`) y est
// refuse, code 1. `column --trace` est refuse comme option retiree, code 2.
// Toute sortie est un JSON sur stdout : {"ok": true, ...} ou
// {"ok": false, "error": ..., "report": ...} ; un refus d'une grammaire .grammar
// (chargement ou derivation) rend en outre sa categorie, son sujet et sa ligne.
// Code de retour 0 en succes, 1 sur refus ou echec, 2 sur ligne de commande
// invalide. `data` ecrit le JSON embarque tel quel.
//
// Les arguments sont lus en UTF-8 sur toutes les plateformes : sous Windows, ils
// sont relus depuis la ligne de commande UTF-16 du processus (argv est dans la
// page de code ANSI, qui perd ou remplace les caracteres hors de celle-ci). Les
// fichiers lus et le GLB sont ouverts par leur chemin Unicode. OBJ
// et STL sont ecrits par MeshIO, qui ouvre un chemin etroit : sous Windows, un
// chemin non representable dans la page de code ANSI y est refuse (code 1). Le
// JSON de sortie remplace un octet non UTF-8 par U+FFFD au lieu d'echouer.
//
// Toute la logique vit dans cgarchi ; ce fichier ne fait que la cabler.

#include <cgarchi/architecture_gothic.h>
#include <cgarchi/classical_monument_data.h>
#include <cgarchi/classical_orders_data.h>
#include <cgarchi/gothic_rose.h>
#include <cgarchi/gothic_rose_drawings.h>
#include <cgarchi/parameterized_classical.h>
#include <cgarchi/parameterized_classical_json.h>
#include <cgarchi/shape_grammar_column.h>
#include <cgarchi/shape_grammar_core.h>
#include <cgarchi/shape_grammar_rose.h>
#include <cgarchi/shape_grammar_rose_preset.h>
#include <cgarchi/shape_grammar_temple.h>
#include <cgarchi/shape_grammar_tholos.h>

#include "mesh.h"
#include "mesh_crease_normals.h"
#include "mesh_io.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <any>
#include <cctype>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <shellapi.h>
#endif

using nlohmann::json;

namespace
{

constexpr const char *kUsage =
	"usage:\n"
	"  cgarchi-cli column    --settings <file|-> --out <path.obj|.glb|.stl> [--grammar <file.grammar>]\n"
	"  cgarchi-cli colonnade --settings <file|-> --out <path> [--columns N] [--no-ornaments]\n"
	"  cgarchi-cli levels    --settings <file|-> [--grammar <file.grammar>]\n"
	"  cgarchi-cli defaults  [--order toscan|dorique|ionique|corinthien|composite]\n"
	"                        [--source vignole|vitruve|serlio|palladio|scamozzi]\n"
	"  cgarchi-cli data      orders [--source vignole|vitruve|serlio|palladio|scamozzi] | hephaistos\n"
	"  cgarchi-cli grammar   <id|file> [--param name=value]... --glb <path.glb>\n"
	"  cgarchi-cli rose      svg <out.svg> [--grammar <id|file|->] [--preset <name|file>] [--param name=value]...\n"
	"  cgarchi-cli rose      roughness [--grammar <id|file|->] [--preset <name|file>] [--param name=value]...\n";

// Cles des ordres, dans l'ordre de classical::Order (schema classical-column/v1).
const std::vector<std::string> kOrderKeys = {"toscan", "dorique", "ionique", "corinthien", "composite"};

struct CliError
{
	int code;
	std::string message;
};

// Un octet non UTF-8 d'une chaine (message d'une bibliotheque, contenu d'un
// fichier lu) devient U+FFFD : le refus garde sa categorie et son sujet.
int Emit (const json &j, int code)
{
	std::cout << j.dump (2, ' ', false, json::error_handler_t::replace) << '\n';
	return code;
}

int Fail (const std::string &message, const std::string &reportJson = {})
{
	json j = {{"ok", false}, {"error", message}};
	if (!reportJson.empty ())
		j["report"] = json::parse (reportJson, nullptr, false);
	return Emit (j, 1);
}

// Options "--cle valeur" et drapeaux "--cle" (ceux de `flags`).
std::map<std::string, std::string> ParseOptions (const std::vector<std::string> &args, std::size_t first,
                                                 const std::vector<std::string> &flags)
{
	std::map<std::string, std::string> opts;
	for (std::size_t i = first; i < args.size (); ++i)
	{
		const std::string &a = args[i];
		if (a.rfind ("--", 0) != 0)
			throw CliError {2, "argument inattendu : " + a};
		if (std::find (flags.begin (), flags.end (), a) != flags.end ())
		{
			opts[a] = "1";
			continue;
		}
		if (i + 1 >= args.size ())
			throw CliError {2, "valeur manquante pour " + a};
		opts[a] = args[++i];
	}
	return opts;
}

std::string Require (const std::map<std::string, std::string> &opts, const std::string &key)
{
	auto it = opts.find (key);
	if (it == opts.end ())
		throw CliError {2, "option requise : " + key};
	return it->second;
}

void CheckKnown (const std::map<std::string, std::string> &opts, const std::vector<std::string> &known)
{
	for (const auto &kv : opts)
		if (std::find (known.begin (), known.end (), kv.first) == known.end ())
			throw CliError {2, "option inconnue : " + kv.first};
}

// Chemin d'un argument, lu en UTF-8.
std::filesystem::path PathOf (const std::string &utf8)
{
	return std::filesystem::u8path (utf8);
}

// Chemin etroit pour une API qui ouvre le fichier par fopen (MeshIO). Sous
// Windows, fopen lit la page de code ANSI : le chemin UTF-8 y est converti sans
// correspondance approchee, et refuse (CliError 1) s'il n'y est pas representable.
std::string NarrowPathOf (const std::string &utf8)
{
#ifdef _WIN32
	if (GetACP () == CP_UTF8)
		return utf8;
	const std::wstring wide = PathOf (utf8).wstring ();
	BOOL lossy = FALSE;
	const int size = WideCharToMultiByte (CP_ACP, WC_NO_BEST_FIT_CHARS, wide.c_str (), int (wide.size ()), nullptr, 0,
	                                      nullptr, &lossy);
	std::string narrow (std::size_t (size > 0 ? size : 0), '\0');
	if (size > 0)
		WideCharToMultiByte (CP_ACP, WC_NO_BEST_FIT_CHARS, wide.c_str (), int (wide.size ()), narrow.data (), size,
		                     nullptr, &lossy);
	if (lossy || (size == 0 && !wide.empty ()))
		throw CliError {1, "chemin non representable dans la page de code ANSI (" + std::to_string (GetACP ()) +
		                       "), seul le GLB l'accepte : " + utf8};
	return narrow;
#else
	return utf8;
#endif
}

// Ecrit `bytes` dans le fichier `path` (UTF-8) ; leve CliError 1 en echec.
void WriteBytes (const std::string &path, const std::string &bytes)
{
	std::ofstream out (PathOf (path), std::ios::binary);
	if (!out.write (bytes.data (), std::streamsize (bytes.size ())) || !out.flush ())
		throw CliError {1, "ecriture impossible : " + path};
}

std::string ReadText (const std::string &path)
{
	if (path == "-")
		return std::string (std::istreambuf_iterator<char> (std::cin), {});
	std::ifstream in (PathOf (path), std::ios::binary);
	if (!in)
		throw CliError {1, "lecture impossible : " + path};
	return std::string (std::istreambuf_iterator<char> (in), {});
}

cgarchi::ClassicalColumnSettings LoadSettings (const std::string &path)
{
	const std::string text = ReadText (path);
	cgarchi::GothicBuildReport report;
	std::optional<cgarchi::ClassicalColumnSettings> s = cgarchi::LoadClassicalColumnFromJson (text, &report);
	if (!s)
		throw CliError {1, "reglages refuses (" + path + ")\n" + cgarchi::GothicBuildReportToJson (report)};
	return *s;
}

// Source de cle `key` ; CliError 2 si la cle est inconnue.
cgarchi::classical::OrderSource SourceOption (const std::string &key)
{
	const std::optional<cgarchi::classical::OrderSource> source = cgarchi::classical::OrderSourceFromKey (key);
	if (!source)
		throw CliError {2, "source inconnue : " + key};
	return *source;
}

// Grammaire de colonne de `--grammar` si l'option est donnee, sinon la grammaire
// embarquee. Un fichier dont le premier caractere non blanc est `{` (un JSON,
// format grammar/v2 retire) est refuse (CliError 1). Leve GrammarError si
// le fichier est refuse au chargement.
std::shared_ptr<const cgarchi::shape_grammar::GrammarTree> ColumnGrammarOption (const std::map<std::string, std::string> &opts)
{
	namespace sg = cgarchi::shape_grammar;
	const auto it = opts.find ("--grammar");
	if (it == opts.end ())
		return sg::ColumnOrdersGrammar ();
	const std::string text = ReadText (it->second);
	const std::size_t first = text.find_first_not_of (" \t\r\n");
	if (first != std::string::npos && text[first] == '{')
		throw CliError {1, "grammaire JSON grammar/v2 non acceptée : fichier .grammar attendu"};
	return sg::LoadColumnGrammar (text, it->second);
}

// Refus d'une grammaire .grammar : message, categorie, sujet et ligne.
int GrammarFailure (const cgarchi::shape_grammar::GrammarError &e)
{
	return Emit ({{"ok", false},
	              {"error", e.what ()},
	              {"category", cgarchi::shape_grammar::CategoryId (e.Category ())},
	              {"subject", e.Subject ()},
	              {"line", e.Line ()}},
	             1);
}

std::string Extension (const std::string &path)
{
	const std::size_t dot = path.find_last_of ('.');
	std::string ext = dot == std::string::npos ? std::string () : path.substr (dot + 1);
	std::transform (ext.begin (), ext.end (), ext.begin (), [] (unsigned char c) { return char (std::tolower (c)); });
	return ext;
}

// Ecrit le maillage selon l'extension ; leve CliError en echec. Le GLB est
// serialise en memoire puis ecrit par son chemin Unicode ; OBJ et STL passent
// par le chemin etroit de NarrowPathOf.
void WriteMesh (const Mesh &mesh, const std::string &path)
{
	const std::string ext = Extension (path);
	if (ext == "glb")
	{
		const std::string bytes = MeshIO::export_glb_bytes (mesh);
		if (bytes.empty ())
			throw CliError {1, "ecriture impossible : " + path};
		WriteBytes (path, bytes);
		return;
	}
	if (ext != "obj" && ext != "stl")
		throw CliError {2, "format de sortie non pris en charge (obj, glb, stl) : " + path};
	const std::string narrow = NarrowPathOf (path);
	const int rc = ext == "obj" ? MeshIO::export_obj (mesh, narrow.c_str ()) : MeshIO::export_stl_binary (mesh, narrow.c_str ());
	if (rc != 0)
		throw CliError {1, "ecriture impossible : " + path};
}

json MeshSummary (const Mesh &mesh, const std::string &path)
{
	return {{"out", path}, {"vertices", mesh.GetNVertices ()}, {"faces", mesh.GetNFaces ()}};
}

json LevelsJson (const cgarchi::ClassicalColumnLevels &l)
{
	auto opt = [] (const std::optional<double> &v) { return v ? json (*v) : json (nullptr); };
	return {{"foot", l.foot},
	        {"pedestalTop", opt (l.pedestalTop)},
	        {"shaftFoot", l.shaftFoot},
	        {"shaftTop", l.shaftTop},
	        {"capitalBottom", l.capitalBottom},
	        {"capitalTop", l.capitalTop},
	        {"top", l.top},
	        {"entablatureFoot", opt (l.entablatureFoot)}};
}

int CmdColumn (const std::vector<std::string> &args)
{
	namespace sg = cgarchi::shape_grammar;
	if (std::find (args.begin () + 2, args.end (), "--trace") != args.end ())
		throw CliError {2, "option retirée : --trace (la trace de dérivation de l'ancienne grammaire JSON n'existe plus)"};
	auto opts = ParseOptions (args, 2, {});
	CheckKnown (opts, {"--settings", "--out", "--grammar"});
	const cgarchi::ClassicalColumnSettings s = LoadSettings (Require (opts, "--settings"));
	const std::string out = Require (opts, "--out");
	try
	{
		const std::shared_ptr<const sg::GrammarTree> grammar = ColumnGrammarOption (opts);
		std::vector<cgarchi::classical::PlanConflict> conflicts;
		const std::unique_ptr<Mesh> mesh = sg::BuildColumnGrammarMesh (grammar, s, nullptr, &conflicts);
		if (!mesh || mesh->GetNFaces () == 0)
			return Fail ("maillage vide");
		const cgarchi::ClassicalColumnLevels levels = sg::ComputeColumnGrammarLevels (grammar, s);
		WriteMesh (*mesh, out);
		json j = MeshSummary (*mesh, out);
		j["ok"] = true;
		j["settings"] = json::parse (cgarchi::ExportClassicalColumnJson (s));
		j["levels"] = LevelsJson (levels);
		j["planConflicts"] = conflicts.size ();
		const std::string warnings = cgarchi::ClassicalColumnWarnings (s);
		if (!warnings.empty ())
			j["warnings"] = warnings;
		return Emit (j, 0);
	}
	catch (const sg::GrammarError &e)
	{
		return GrammarFailure (e);
	}
}

// Reporte les reglages sur les Parameter de la colonnade, par identifiant.
void ApplyColonnadeSettings (cgarchi::ParameterizedClassicalColonnade &c, const cgarchi::ClassicalColumnSettings &s,
                             int columns, bool ornaments)
{
	for (Parameter &p : c.GetParameters ())
	{
		const std::string &id = p.Id ();
		if (id == "Source") p.SetInt (s.source);
		else if (id == "Order") p.SetInt (s.order);
		else if (id == "Module") p.SetFloat (s.module);
		else if (id == "Slenderness") p.SetFloat (s.slenderness);
		else if (id == "Entasis") p.SetBool (s.entasis);
		else if (id == "Columns") p.SetInt (columns);
		else if (id == "Pedestal") p.SetBool (s.pedestal);
		else if (id == "Doric cornice") p.SetInt (s.doricCornice);
		else if (id == "Ornaments") p.SetBool (ornaments);
		else if (id == "Ornament envelope") p.SetBool (s.envelope);
		else if (id == "Volutes") p.SetBool (s.volutes);
		else if (id == "Capital ornaments") p.SetInt (s.capitalOrnaments);
		else if (id == "Leaf tip overhang") p.SetFloat (s.beakOverhang);
		else if (id == "Corner tendrils") p.SetBool (s.cornerTendrils);
		else if (id == "Joint helices") p.SetBool (s.jointHelices);
		else if (id == "Flutes") p.SetBool (s.flutes);
		else if (id == "Doric flutes") p.SetInt (s.doricFlutes);
		else if (id == "Radial segments") p.SetInt (s.radialSegments);
		else if (id == "Curve segments") p.SetInt (s.curveSegments);
		else throw CliError {1, "parametre de colonnade inattendu : " + id};
	}
}

int CmdColonnade (const std::vector<std::string> &args)
{
	auto opts = ParseOptions (args, 2, {"--no-ornaments"});
	CheckKnown (opts, {"--settings", "--out", "--columns", "--no-ornaments"});
	const cgarchi::ClassicalColumnSettings s = LoadSettings (Require (opts, "--settings"));
	const std::string out = Require (opts, "--out");
	int columns = 4;
	if (opts.count ("--columns"))
	{
		try { columns = std::stoi (opts["--columns"]); }
		catch (const std::exception &) { throw CliError {2, "--columns : entier attendu"}; }
		if (columns < 1 || columns > 12)
			throw CliError {2, "--columns : hors de [1, 12]"};
	}
	const bool ornaments = !opts.count ("--no-ornaments");

	cgarchi::ParameterizedClassicalColonnade c;
	ApplyColonnadeSettings (c, s, columns, ornaments);
	c.Regenerate ();
	if (!c.LastError ().empty ())
		return Fail (c.LastError ());
	const Mesh *mesh = c.GetMesh ();
	if (!mesh || mesh->GetNFaces () == 0)
		return Fail ("maillage vide");
	WriteMesh (*mesh, out);
	json j = MeshSummary (*mesh, out);
	j["ok"] = true;
	j["columns"] = columns;
	j["ornaments"] = ornaments;
	j["settings"] = json::parse (cgarchi::ExportClassicalColumnJson (s));
	if (!c.Warnings ().empty ())
		j["warnings"] = c.Warnings ();
	return Emit (j, 0);
}

int CmdLevels (const std::vector<std::string> &args)
{
	namespace sg = cgarchi::shape_grammar;
	auto opts = ParseOptions (args, 2, {});
	CheckKnown (opts, {"--settings", "--grammar"});
	const cgarchi::ClassicalColumnSettings s = LoadSettings (Require (opts, "--settings"));
	try
	{
		const cgarchi::ClassicalColumnLevels levels = sg::ComputeColumnGrammarLevels (ColumnGrammarOption (opts), s);
		return Emit ({{"ok", true},
		              {"settings", json::parse (cgarchi::ExportClassicalColumnJson (s))},
		              {"levels", LevelsJson (levels)}},
		             0);
	}
	catch (const sg::GrammarError &e)
	{
		return GrammarFailure (e);
	}
}

int CmdDefaults (const std::vector<std::string> &args)
{
	auto opts = ParseOptions (args, 2, {});
	CheckKnown (opts, {"--order", "--source"});
	cgarchi::ClassicalColumnSettings s;
	if (opts.count ("--source"))
		s.source = static_cast<int> (SourceOption (opts["--source"]));
	if (opts.count ("--order"))
	{
		auto it = std::find (kOrderKeys.begin (), kOrderKeys.end (), opts["--order"]);
		if (it == kOrderKeys.end ())
			throw CliError {2, "ordre inconnu : " + opts["--order"]};
		s.order = int (it - kOrderKeys.begin ());
	}
	std::cout << cgarchi::ExportClassicalColumnJson (s) << '\n';
	return 0;
}

int CmdData (const std::vector<std::string> &args)
{
	if (args.size () < 3)
		throw CliError {2, "usage : cgarchi-cli data orders [--source <source>] | hephaistos"};
	const auto opts = ParseOptions (args, 3, {});
	CheckKnown (opts, args[2] == "orders" ? std::vector<std::string> {"--source"} : std::vector<std::string> {});
	if (args[2] == "orders")
		std::cout << cgarchi::ClassicalOrdersJson (opts.count ("--source") ? SourceOption (opts.at ("--source"))
		                                                                 : cgarchi::classical::OrderSource::Vignole);
	else if (args[2] == "hephaistos")
		std::cout << cgarchi::TempleHephaistosJson ();
	else
		throw CliError {2, "jeu de donnees inconnu : " + args[2]};
	return 0;
}

// Arguments de `grammar` apres <id|fichier> : "--param nom=valeur" (repetable)
// et "--glb chemin" ; CliError 2 sur toute autre forme.
void ParseGrammarOptions (const std::vector<std::string> &args, cgarchi::shape_grammar::GrammarParameters &params,
                          std::string &out)
{
	for (std::size_t i = 3; i < args.size (); ++i)
	{
		const std::string &a = args[i];
		if (a != "--param" && a != "--glb")
			throw CliError {2, "argument inattendu : " + a};
		if (i + 1 >= args.size ())
			throw CliError {2, "valeur manquante pour " + a};
		const std::string &v = args[++i];
		if (a == "--glb")
		{
			if (!out.empty ())
				throw CliError {2, "--glb donne deux fois"};
			out = v;
			continue;
		}
		const std::size_t eq = v.find ('=');
		if (eq == std::string::npos || eq == 0)
			throw CliError {2, "--param : nom=valeur attendu, lu '" + v + "'"};
		if (!params.emplace (v.substr (0, eq), v.substr (eq + 1)).second)
			throw CliError {2, "--param : parametre '" + v.substr (0, eq) + "' donne deux fois"};
	}
	if (out.empty ())
		throw CliError {2, "option requise : --glb"};
	if (Extension (out) != "glb")
		throw CliError {2, "--glb : chemin .glb attendu : " + out};
}

int CmdGrammar (const std::vector<std::string> &args)
{
	namespace sg = cgarchi::shape_grammar;
	if (args.size () < 3 || args[2].rfind ("--", 0) == 0)
		throw CliError {2, "grammaire attendue : identifiant ou fichier"};
	const std::string &which = args[2];
	sg::GrammarParameters params;
	std::string out;
	ParseGrammarOptions (args, params, out);

	auto registry = std::make_shared<sg::LibraryRegistry> ();
	registry->Add (sg::TempleLibrary ());
	registry->Add (sg::ColumnLibrary ());
	registry->Add (sg::RoseLibrary ());
	registry->Add (sg::TholosLibrary ());
	try
	{
		std::shared_ptr<const sg::GrammarTree> tree;
		for (const std::shared_ptr<const sg::GrammarTree> &embedded :
		     {sg::LoadGrammar (sg::DoricTempleGrammarV2Text (), "embedded:grammar_doric_temple.grammar", registry),
		      sg::LoadGrammar (sg::ColumnOrdersGrammarText (), "embedded:grammar_column_orders.grammar", registry),
		      sg::LoadGrammar (sg::RoseWheelGrammarText (), "embedded:grammar_rose_wheel.grammar", registry),
		      sg::LoadGrammar (sg::RoseZonesGrammarText (), "embedded:grammar_rose_zones.grammar", registry),
		      sg::LoadGrammar (sg::TholosGrammarText (), "embedded:grammar_tholos.grammar", registry)})
			if (which == embedded->id)
				tree = embedded;
		if (!tree)
			tree = sg::LoadGrammar (ReadText (which), which, registry);
		const sg::Instance instance = sg::Instantiate (tree, params);
		sg::MeshSink sink;
		sg::RoseDerivationContext rose;
		const bool usesRose = sg::UsesRose (*tree);
		if (usesRose)
		{
			std::any context (&rose);
			sg::Derive (instance, sink, context);
			if (!sg::FinishRoseDerivation (rose))
				return Fail (rose.report.HasErrors () ? "derivation de la rose refusee" : "maillage vide",
				             cgarchi::GothicBuildReportToJson (rose.report));
		}
		else
			sg::Derive (instance, sink);

		std::vector<unsigned> faces = sink.Faces ();
		Mesh mesh;
		mesh.SetVertices (static_cast<unsigned> (sink.VertexCount ()), sink.Vertices ().data ());
		mesh.SetFaces (static_cast<unsigned> (sink.FaceCount ()), 3, faces.data ());
		if (mesh.GetNFaces () == 0)
			return Fail ("maillage vide");
		mesh.scale (1000.0f);
		WriteMesh (BuildCreaseSplitMesh (mesh, kDefaultCreaseAngleDeg), out);

		json j = MeshSummary (mesh, out);
		j["ok"] = true;
		j["unit"] = "mm";
		j["grammar"] = tree->id;
		j["parameters"] = instance.parameters;
		j["pieces"] = sink.Parts ().size ();
		if (usesRose)
			j["rose_report"] = json::parse (cgarchi::GothicBuildReportToJson (rose.report));
		return Emit (j, 0);
	}
	catch (const sg::GrammarError &e)
	{
		return GrammarFailure (e);
	}
}

// Arguments de `rose` a partir de args[first] : "--param nom=valeur"
// (repetable), "--grammar <id|fichier>" et "--preset <nom|fichier>" (une fois
// chacun) ; CliError 2 sur toute autre forme.
cgarchi::shape_grammar::GrammarParameters ParseRoseParams (const std::vector<std::string> &args, std::size_t first,
                                                           std::optional<std::string> &grammar,
                                                           std::optional<std::string> &preset)
{
	cgarchi::shape_grammar::GrammarParameters params;
	for (std::size_t i = first; i < args.size (); ++i)
	{
		const std::string &a = args[i];
		if (a != "--param" && a != "--grammar" && a != "--preset")
			throw CliError {2, "argument inattendu : " + a};
		if (i + 1 >= args.size ())
			throw CliError {2, "valeur manquante pour " + a};
		const std::string &v = args[++i];
		if (a == "--grammar" || a == "--preset")
		{
			std::optional<std::string> &option = a == "--grammar" ? grammar : preset;
			if (option)
				throw CliError {2, a + " donne deux fois"};
			option = v;
			continue;
		}
		const std::size_t eq = v.find ('=');
		if (eq == std::string::npos || eq == 0)
			throw CliError {2, "--param : nom=valeur attendu, lu '" + v + "'"};
		if (!params.emplace (v.substr (0, eq), v.substr (eq + 1)).second)
			throw CliError {2, "--param : parametre '" + v.substr (0, eq) + "' donne deux fois"};
	}
	return params;
}

// Prereglage de `--preset` : nom d'un prereglage embarque, sinon chemin d'un
// fichier .params. CliError 2 si l'argument est `-`, si le fichier ne se lit
// pas ou si le chargeur le refuse (contrat, par. 6.3).
cgarchi::shape_grammar::RosePreset RosePresetOption (const std::string &which)
{
	namespace sg = cgarchi::shape_grammar;
	if (const sg::RosePreset *embedded = sg::EmbeddedRosePreset (which))
		return *embedded;
	if (which == "-")
		throw CliError {2, "--preset : entree standard non admise"};
	std::string text;
	try
	{
		text = ReadText (which);
	}
	catch (const CliError &)
	{
		throw CliError {2, "--preset : prereglage inconnu (ni paris-ouest) et fichier illisible : " + which};
	}
	try
	{
		return sg::LoadRosePreset (text, which);
	}
	catch (const std::invalid_argument &e)
	{
		throw CliError {2, std::string ("--preset : prereglage refuse : ") + e.what ()};
	}
}

json RoughnessJson (const cgarchi::roughness::Roughness &r)
{
	return {{"counts", r.counts}, {"Ps", r.ps}, {"Pr", r.pr}};
}

// Bande m +/- 2 sigma de SH (tableau 1) pour Ps, et l'appartenance de `ps`.
json BandJson (double ps, double mean, double sigma)
{
	const double lo = mean - 2.0 * sigma, hi = mean + 2.0 * sigma;
	return {{"Ps_band", {lo, hi}}, {"inside", ps >= lo && ps <= hi}};
}

int CmdRose (const std::vector<std::string> &args)
{
	namespace sg = cgarchi::shape_grammar;
	if (args.size () < 3 || (args[2] != "svg" && args[2] != "roughness"))
		throw CliError {2, "rose : svg ou roughness attendu"};
	const bool svg = args[2] == "svg";
	std::string out;
	if (svg)
	{
		if (args.size () < 4 || args[3].rfind ("--", 0) == 0)
			throw CliError {2, "rose svg : chemin de sortie attendu"};
		out = args[3];
	}
	std::optional<std::string> grammarOption, presetOption;
	const sg::GrammarParameters given = ParseRoseParams (args, svg ? 4 : 3, grammarOption, presetOption);
	const std::optional<sg::RosePreset> preset = presetOption ? std::optional (RosePresetOption (*presetOption)) : std::nullopt;
	const std::string grammarId = grammarOption ? *grammarOption : preset ? preset->grammar : "rose-roue/v2";
	std::shared_ptr<const sg::GrammarTree> grammar = sg::EmbeddedRoseGrammar (grammarId);
	if (!grammar && !grammarOption)
		throw CliError {2, "--preset : grammaire du prereglage inconnue : " + grammarId};
	if (!grammar)
	{
		const std::string &path = *grammarOption;
		std::string text;
		try
		{
			text = ReadText (path);
		}
		catch (const CliError &)
		{
			throw CliError {2, "--grammar : grammaire inconnue (ni rose-roue/v2, ni rose-zones/v2) et fichier illisible : " + path};
		}
		try
		{
			grammar = sg::LoadRoseGrammar (text, path);
		}
		catch (const sg::GrammarError &e)
		{
			return GrammarFailure (e);
		}
	}
	if (preset && grammar->id != preset->grammar)
		throw CliError {2, "--grammar " + grammar->id + " contredit la grammaire du prereglage " + preset->name + " (" +
		                       preset->grammar + ")"};
	std::vector<std::string> replaced;
	const sg::GrammarParameters params = preset ? sg::ApplyRosePreset (*preset, given, &replaced) : given;
	const sg::RoseDerivation d = sg::DeriveRose (grammar, params);
	const sg::RoseDerivationContext &rose = d.layers;
	bool refused = false;
	for (std::size_t k = 0; k < cgarchi::kGothicBuildErrorCount; ++k)
		refused = refused || (rose.report.errorCounts[k] > 0 &&
		                      static_cast<cgarchi::GothicBuildError> (k) != cgarchi::GothicBuildError::MeshNotStrict);
	if (refused || !rose.stoneDone)
		return Fail ("derivation de la rose refusee", cgarchi::GothicBuildReportToJson (rose.report));

	const sg::Instance instance = sg::Instantiate (grammar, params);
	json j = {{"ok", true}, {"grammar", instance.grammar->id}, {"parameters", instance.parameters}};
	if (rose.scale)
		j["diameter_m"] = *rose.scale * cgarchi::rose::kCanonicalDiameter;
	if (preset)
		j["preset"] = {{"nom", preset->name},
		               {"restitution", preset->restitution},
		               {"mention", sg::RosePresetMention (*preset)},
		               {"sources", preset->sources},
		               {"remplaces", replaced}};
	if (svg)
	{
		std::string title (sg::RoseSvgDefaultTitle ());
		if (preset)
		{
			title += " ; " + preset->name + " : " + sg::RosePresetMention (*preset) + " ; sources :";
			for (std::size_t k = 0; k < preset->sources.size (); ++k)
				title += (k == 0 ? " " : " ; ") + preset->sources[k];
		}
		WriteBytes (out, sg::RoseLayersToSvg (rose, title));
		const sg::RoseLayerAreas a = sg::MeasureRoseAreas (rose);
		j["svg"] = out;
		j["unit"] = "canonique (diametre 200)";
		j["layers"] = {{"pierre", rose.stone.size ()}, {"verre", rose.glass.size ()}, {"lignes", rose.stone.size ()}};
		j["areas"] = {{"pierre", a.stone}, {"verre", a.glass}, {"cadre", a.frame}, {"ecart", a.gap},
		              {"ecart_relatif", a.frame > 0.0 ? a.gap / a.frame : 0.0}};
	}
	else
	{
		const sg::RoseRoughness r = sg::MeasureRoseRoughness (rose);
		j["image"] = {{"width", cgarchi::roughness::kImageWidth},
		              {"height", cgarchi::roughness::ImageHeight (sg::RoseDiskWindow ())},
		              {"boxes_px", cgarchi::roughness::kBoxSizes}};
		j["drawings"] = {{"pierre", RoughnessJson (r.stone)}, {"verre", RoughnessJson (r.glass)}, {"lignes", RoughnessJson (r.lines)}};
		j["sh_reference"] = {{"pierre", BandJson (r.stone.ps, 1.768, 0.106)}, {"verre", BandJson (r.glass.ps, 1.865, 0.077)}};
	}
	j["rose_report"] = json::parse (cgarchi::GothicBuildReportToJson (rose.report));
	return Emit (j, 0);
}

#ifdef _WIN32
// Arguments du processus en UTF-8, relus de sa ligne de commande UTF-16 ;
// std::nullopt si elle ne peut pas etre decoupee.
std::optional<std::vector<std::string>> Utf8Arguments ()
{
	int count = 0;
	struct LocalDeleter
	{
		void operator() (LPWSTR *p) const { LocalFree (p); }
	};
	const std::unique_ptr<LPWSTR, LocalDeleter> wide (CommandLineToArgvW (GetCommandLineW (), &count));
	if (!wide)
		return std::nullopt;
	std::vector<std::string> args;
	args.reserve (std::size_t (count));
	for (int i = 0; i < count; ++i)
	{
		const wchar_t *w = wide.get ()[i];
		const int size = WideCharToMultiByte (CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr);
		if (size <= 0)
			return std::nullopt;
		std::string a (std::size_t (size), '\0');
		WideCharToMultiByte (CP_UTF8, 0, w, -1, a.data (), size, nullptr, nullptr);
		a.pop_back ();
		args.push_back (std::move (a));
	}
	return args;
}
#endif

} // namespace

int main (int argc, char **argv)
{
#ifdef _WIN32
	// Sorties UTF-8 telles quelles : pas de traduction de fin de ligne.
	_setmode (_fileno (stdout), _O_BINARY);
	(void) argc;
	(void) argv;
	const std::optional<std::vector<std::string>> utf8 = Utf8Arguments ();
	if (!utf8)
		return Fail ("ligne de commande illisible (CommandLineToArgvW)");
	const std::vector<std::string> &args = *utf8;
#else
	const std::vector<std::string> args (argv, argv + argc);
#endif
	if (args.size () < 2)
	{
		std::cerr << kUsage;
		return 2;
	}
	const std::string &cmd = args[1];
	try
	{
		if (cmd == "column")    return CmdColumn (args);
		if (cmd == "colonnade") return CmdColonnade (args);
		if (cmd == "levels")    return CmdLevels (args);
		if (cmd == "defaults")  return CmdDefaults (args);
		if (cmd == "data")      return CmdData (args);
		if (cmd == "grammar")   return CmdGrammar (args);
		if (cmd == "rose")      return CmdRose (args);
		std::cerr << kUsage;
		return 2;
	}
	catch (const CliError &e)
	{
		if (e.code == 2)
		{
			std::cerr << e.message << '\n' << kUsage;
			return 2;
		}
		const std::size_t nl = e.message.find ('\n');
		return nl == std::string::npos ? Fail (e.message) : Fail (e.message.substr (0, nl), e.message.substr (nl + 1));
	}
	catch (const std::exception &e)
	{
		return Fail (e.what ());
	}
}
