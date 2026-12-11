// cgarchi-cli : acces en ligne de commande aux colonnes des cinq ordres
// (cgarchi), d'apres Vignole ou un autre auteur, et a leurs donnees embarquees.
//
//   cgarchi-cli column    --settings <fichier|-> --out <chemin.obj|.glb|.stl> [--grammar <fichier>] [--trace]
//   cgarchi-cli colonnade --settings <fichier|-> --out <chemin> [--columns N] [--no-ornaments]
//   cgarchi-cli levels    --settings <fichier|-> [--grammar <fichier>]
//   cgarchi-cli defaults  [--order <ordre>] [--source <source>]
//   cgarchi-cli data      orders [--source <source>] | hephaistos | grammar
//   cgarchi-cli temple    [--params <fichier|->] --out <chemin.obj|.glb|.stl> [--grammar <fichier>]
//                         [--document <chemin.json>]
//   cgarchi-cli temple-params [--grammar <fichier>]
//
// `temple` derive un temple de la grammaire (doric-temple/v1, embarquee par
// defaut, classical_temple_grammar.h) : parametres en objet JSON
// {"colonnes": 8, "module": 0.6, ...}, absents a leur valeur par defaut. Le
// document "monument/v25" derive est lu par le lecteur strict du monument puis
// construit par BuildMonumentMesh ; --document l'ecrit. OBJ en metres ; GLB et
// STL en millimetres, comme le noeud shape.classical.greek_temple, le GLB avec
// ses aretes vives (BuildCreaseSplitMesh). `temple-params` ecrit les parametres
// de la grammaire, leur domaine et leur valeur par defaut.
//
// Les reglages sont un document "classical-column/v1"
// (src/cgarchi/schemas/classical-column-v1.schema), lu par
// LoadClassicalColumnFromJson ; son champ facultatif `source` choisit les
// donnees (vignole par defaut). Une configuration absente des donnees de la
// source est un refus (code 1) qui la nomme. `--grammar` est valide contre les
// donnees de la source des reglages. Toute sortie est un JSON sur stdout :
// {"ok": true, ...} ou {"ok": false, "error": ..., "report": ...} ; code de
// retour 0 en succes, 1 sur refus ou echec, 2 sur ligne de commande invalide.
// `data` ecrit le JSON embarque tel quel.
//
// Toute la logique vit dans cgarchi ; ce fichier ne fait que la cabler.

#include <cgarchi/architecture_gothic.h>
#include <cgarchi/classical_monument_data.h>
#include <cgarchi/classical_orders_data.h>
#include <cgarchi/classical_grammar.h>
#include <cgarchi/classical_grammar_column.h>
#include <cgarchi/classical_grammar_data.h>
#include <cgarchi/classical_monument.h>
#include <cgarchi/classical_temple_grammar.h>
#include <cgarchi/parameterized_classical.h>
#include <cgarchi/parameterized_classical_json.h>

#include "mesh.h"
#include "mesh_crease_normals.h"
#include "mesh_io.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>
#include <exception>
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
#endif

using nlohmann::json;

namespace
{

constexpr const char *kUsage =
	"usage:\n"
	"  cgarchi-cli column    --settings <file|-> --out <path.obj|.glb|.stl> [--grammar <file>] [--trace]\n"
	"  cgarchi-cli colonnade --settings <file|-> --out <path> [--columns N] [--no-ornaments]\n"
	"  cgarchi-cli levels    --settings <file|-> [--grammar <file>]\n"
	"  cgarchi-cli defaults  [--order toscan|dorique|ionique|corinthien|composite]\n"
	"                        [--source vignole|vitruve|serlio|palladio|scamozzi]\n"
	"  cgarchi-cli data      orders [--source vignole|vitruve|serlio|palladio|scamozzi] | hephaistos | grammar\n"
	"  cgarchi-cli temple    [--params <file|->] --out <path.obj|.glb|.stl> [--grammar <file>]\n"
	"                        [--document <path.json>]\n"
	"  cgarchi-cli temple-params [--grammar <file>]\n";

// Cles des ordres, dans l'ordre de classical::Order (schema classical-column/v1).
const std::vector<std::string> kOrderKeys = {"toscan", "dorique", "ionique", "corinthien", "composite"};

struct CliError
{
	int code;
	std::string message;
};

int Emit (const json &j, int code)
{
	std::cout << j.dump (2) << '\n';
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

std::string ReadText (const std::string &path)
{
	if (path == "-")
		return std::string (std::istreambuf_iterator<char> (std::cin), {});
	std::ifstream in (path, std::ios::binary);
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

// Grammaire du fichier, validee contre les donnees de la source des reglages.
cgarchi::classical::grammar::Grammar LoadGrammar (const std::string &path, const cgarchi::ClassicalColumnSettings &s)
{
	const std::string text = ReadText (path);
	cgarchi::GothicBuildReport report;
	auto grammar = cgarchi::classical::grammar::LoadGrammarFromJson (
	    text, cgarchi::classical::ClassicalOrders (static_cast<cgarchi::classical::OrderSource> (s.source)), &report);
	if (!grammar)
		throw CliError {1, "grammaire refusee (" + path + ")\n" + cgarchi::GothicBuildReportToJson (report)};
	return std::move (*grammar);
}

json TraceJson (const cgarchi::classical::grammar::Derivation &derivation)
{
	json trace = json::array ();
	for (const auto &step : derivation.trace)
		trace.push_back ({{"rule", step.rule}, {"address", step.address}, {"block", step.block},
		                  {"member", step.member}, {"y0", step.y0}, {"y1", step.y1}});
	return trace;
}

std::string Extension (const std::string &path)
{
	const std::size_t dot = path.find_last_of ('.');
	std::string ext = dot == std::string::npos ? std::string () : path.substr (dot + 1);
	std::transform (ext.begin (), ext.end (), ext.begin (), [] (unsigned char c) { return char (std::tolower (c)); });
	return ext;
}

// Ecrit le maillage selon l'extension ; leve CliError en echec.
void WriteMesh (const Mesh &mesh, const std::string &path)
{
	const std::string ext = Extension (path);
	int rc = -1;
	if (ext == "obj")
		rc = MeshIO::export_obj (mesh, path.c_str ());
	else if (ext == "glb")
		rc = MeshIO::export_glb (mesh, path.c_str ());
	else if (ext == "stl")
		rc = MeshIO::export_stl_binary (mesh, path.c_str ());
	else
		throw CliError {2, "format de sortie non pris en charge (obj, glb, stl) : " + path};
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
	auto opts = ParseOptions (args, 2, {"--trace"});
	CheckKnown (opts, {"--settings", "--out", "--grammar", "--trace"});
	const cgarchi::ClassicalColumnSettings s = LoadSettings (Require (opts, "--settings"));
	const std::string out = Require (opts, "--out");
	std::vector<cgarchi::classical::PlanConflict> conflicts;
	cgarchi::classical::grammar::Derivation derivation;
	std::optional<cgarchi::classical::grammar::Grammar> grammar;
	if (opts.count ("--grammar")) grammar = LoadGrammar (opts.at ("--grammar"), s);
	std::unique_ptr<Mesh> mesh;
	if (grammar || opts.count ("--trace"))
		mesh = cgarchi::BuildClassicalColumnMeshFromGrammar (
		    grammar ? *grammar
		            : cgarchi::classical::grammar::ColumnGrammar (static_cast<cgarchi::classical::OrderSource> (s.source)),
		    s, nullptr, &conflicts, opts.count ("--trace") ? &derivation : nullptr);
	else
		mesh = cgarchi::BuildClassicalColumnMesh (s, nullptr, &conflicts);
	if (!mesh || mesh->GetNFaces () == 0)
		return Fail ("maillage vide");
	WriteMesh (*mesh, out);
	json j = MeshSummary (*mesh, out);
	j["ok"] = true;
	j["settings"] = json::parse (cgarchi::ExportClassicalColumnJson (s));
	j["levels"] = LevelsJson (cgarchi::ComputeClassicalColumnLevels (s));
	j["planConflicts"] = conflicts.size ();
	const std::string warnings = cgarchi::ClassicalColumnWarnings (s);
	if (!warnings.empty ())
		j["warnings"] = warnings;
	if (opts.count ("--trace")) j["trace"] = TraceJson (derivation);
	return Emit (j, 0);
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
	auto opts = ParseOptions (args, 2, {});
	CheckKnown (opts, {"--settings", "--grammar"});
	const cgarchi::ClassicalColumnSettings s = LoadSettings (Require (opts, "--settings"));
	if (opts.count ("--grammar"))
	{
		const auto grammar = LoadGrammar (opts.at ("--grammar"), s);
		return Emit ({{"ok", true}, {"settings", json::parse (cgarchi::ExportClassicalColumnJson (s))},
		              {"levels", LevelsJson (cgarchi::ComputeClassicalColumnLevelsFromGrammar (grammar, s))}}, 0);
	}
	return Emit ({{"ok", true},
	              {"settings", json::parse (cgarchi::ExportClassicalColumnJson (s))},
	              {"levels", LevelsJson (cgarchi::ComputeClassicalColumnLevels (s))}},
	             0);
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
		throw CliError {2, "usage : cgarchi-cli data orders [--source <source>] | hephaistos | grammar"};
	const auto opts = ParseOptions (args, 3, {});
	CheckKnown (opts, args[2] == "orders" ? std::vector<std::string> {"--source"} : std::vector<std::string> {});
	if (args[2] == "orders")
		std::cout << cgarchi::ClassicalOrdersJson (opts.count ("--source") ? SourceOption (opts.at ("--source"))
		                                                                 : cgarchi::classical::OrderSource::Vignole);
	else if (args[2] == "hephaistos")
		std::cout << cgarchi::TempleHephaistosJson ();
	else if (args[2] == "grammar")
		std::cout << cgarchi::VignoleColumnGrammarJson ();
	else
		throw CliError {2, "jeu de donnees inconnu : " + args[2]};
	return 0;
}

// Grammaire du temple : celle du fichier, ou la grammaire embarquee.
cgarchi::classical::TempleGrammar LoadTempleGrammar (const std::map<std::string, std::string> &opts)
{
	if (!opts.count ("--grammar"))
		return cgarchi::classical::DoricTempleGrammar ();
	const std::string &path = opts.at ("--grammar");
	return cgarchi::classical::TempleGrammar::Parse (ReadText (path), path);
}

int CmdTempleParams (const std::vector<std::string> &args)
{
	auto opts = ParseOptions (args, 2, {});
	CheckKnown (opts, {"--grammar"});
	const cgarchi::classical::TempleGrammar grammar = LoadTempleGrammar (opts);
	json params = json::array ();
	for (const auto &p : grammar.Parameters ())
	{
		json j = {{"name", p.name}, {"default", p.defaultValue}, {"description", p.description}};
		if (p.kind == cgarchi::classical::TempleGrammarParameter::Kind::Enum)
		{
			j["type"] = "enum";
			j["choices"] = p.choices;
		}
		else
		{
			j["type"] = p.kind == cgarchi::classical::TempleGrammarParameter::Kind::Int ? "int" : "real";
			j["min"] = p.min;
			j["max"] = p.max;
		}
		params.push_back (j);
	}
	return Emit ({{"ok", true}, {"grammar", grammar.Id ()}, {"monument", grammar.Monument ()}, {"parameters", params}}, 0);
}

int CmdTemple (const std::vector<std::string> &args)
{
	using namespace cgarchi::classical;
	auto opts = ParseOptions (args, 2, {});
	CheckKnown (opts, {"--params", "--out", "--grammar", "--document"});
	const std::string out = Require (opts, "--out");
	const std::string ext = Extension (out);
	if (ext != "obj" && ext != "glb" && ext != "stl")
		throw CliError {2, "format de sortie non pris en charge (obj, glb, stl) : " + out};

	TempleGrammarParameters params;
	if (opts.count ("--params"))
	{
		const json j = json::parse (ReadText (opts.at ("--params")), nullptr, false);
		if (j.is_discarded () || !j.is_object ())
			throw CliError {1, "parametres : objet JSON attendu (" + opts.at ("--params") + ")"};
		for (const auto &[name, value] : j.items ())
		{
			if (value.is_string ())
				params[name] = value.get<std::string> ();
			else if (value.is_number ())
				params[name] = value.dump ();
			else
				throw CliError {1, "parametre '" + name + "' : nombre ou chaine attendu"};
		}
	}

	const TempleGrammar grammar = LoadTempleGrammar (opts);
	const TempleDerivation derivation = grammar.Derive (params);
	if (opts.count ("--document"))
	{
		std::ofstream doc (opts.at ("--document"), std::ios::binary);
		if (!(doc << derivation.documentJson << '\n'))
			throw CliError {1, "ecriture impossible : " + opts.at ("--document")};
	}
	const MonumentData data = ParseMonument (derivation.documentJson);
	MonumentBuild build = BuildMonumentMesh (data);

	if (ext == "obj")
		WriteMesh (*build.mesh, out);
	else
	{
		build.mesh->scale (1000.0f);
		if (ext == "glb")
			WriteMesh (BuildCreaseSplitMesh (*build.mesh, kDefaultCreaseAngleDeg), out);
		else
			WriteMesh (*build.mesh, out);
	}

	static const char *kPartNames[kMonumentPartCount] = {
		"krepis", "peristyle", "columns", "entablature", "pediment", "cella", "porches", "interior",
		"epicranitis", "porchExtension", "eastCeiling", "flankCeilings", "ceilings", "roof"};
	static const char *kStateNames[] = {"built", "completeNotBuilt", "incomplete", "absent", "blocked"};
	json parts = json::object ();
	for (const MonumentPartReport &r : build.report)
		parts[kPartNames[static_cast<int> (r.part)]] = kStateNames[static_cast<int> (r.state)];

	json j = MeshSummary (*build.mesh, out);
	j["ok"] = true;
	j["unit"] = ext == "obj" ? "m" : "mm";
	j["grammar"] = grammar.Id ();
	j["parameters"] = derivation.parameters;
	j["derivation"] = derivation.symbols;
	j["blocks"] = derivation.blocks;
	j["parts"] = parts;
	j["pieces"] = build.parts.size ();
	if (opts.count ("--document"))
		j["document"] = opts.at ("--document");
	return Emit (j, 0);
}

} // namespace

int main (int argc, char **argv)
{
#ifdef _WIN32
	// Sorties UTF-8 telles quelles : pas de traduction de fin de ligne.
	_setmode (_fileno (stdout), _O_BINARY);
#endif
	const std::vector<std::string> args (argv, argv + argc);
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
		if (cmd == "temple")    return CmdTemple (args);
		if (cmd == "temple-params") return CmdTempleParams (args);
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
