#include <gtest/gtest.h>

#include <any>
#include <cstddef>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include <cgarchi/shape_grammar_core.h>
#include <cgarchi/shape_grammar_core_library.h>
#include <cgarchi/shape_grammar_rose.h>

using namespace cgarchi::shape_grammar;

// ===========================================================================
//  Texte de rose-zones/v2 contre le chargeur reel et le contrat
// ===========================================================================
//
// Contrat : src/cgarchi/docs/rose_zones_contract.md. Le texte embarque
// (data/grammar_rose_zones.grammar, par. 7 du contrat) est charge par
// LoadGrammar, instancie et derive par le noyau, contre une bibliotheque `rose`
// factice qui declare les terminaux du contrat (cles, unites, positionnels,
// objets) et se borne a journaliser ses appels : la suite d'appels est
// comparee a la derivation a la main du par. 7.1, independamment de la
// geometrie de la bibliotheque reelle.

namespace
{
    // Texte de rose-zones/v2 : data/grammar_rose_zones.grammar, embarque dans
    // cgarchi, seule source du texte.
    const std::string &sketch()
    {
        static const std::string text(RoseZonesGrammarText());
        return text;
    }

    // Appel journalise : terminal, positionnels (chaine, ou numero de l'objet
    // recu) et cles nommees.
    struct LoggedCall
    {
        std::string terminal;
        std::string head;                    // positionnel str, vide sinon
        int object = -1;                     // numero de l'objet recu, -1 sinon
        std::map<std::string, double> named;
    };

    struct Log
    {
        std::vector<LoggedCall> calls;
        int nextObject = 0;
    };

    NamedParameter key(const char *name, const char *unit, bool required = true)
    {
        return {name, unit, required, {ArgumentForm::Expr}};
    }

    // Bibliotheque `rose` factice : declarations du contrat (par. 3), sans
    // geometrie. Un terminal a objet rend un entier : son rang parmi les
    // terminaux qui rendent un objet.
    // `lobeUnit` : unite declaree des cles lobe et recouvrement.
    LibraryDeclaration fakeRose(std::shared_ptr<Log> log, const char *lobeUnit = "ratio")
    {
        auto record = [log](const TerminalCall &call, PieceOutput &out, bool rendsObject) {
            LoggedCall c;
            c.terminal = call.terminal;
            for (const PositionalValue &p : call.positional)
            {
                if (p.genre == Genre::Str)
                    c.head = p.string;
                else if (p.genre == Genre::Object)
                    c.object = std::any_cast<int>(p.object);
            }
            for (const auto &[k, v] : call.named)
                c.named[k] = v.values.at(0);
            log->calls.push_back(c);
            if (rendsObject)
                out.Object(std::any(log->nextObject++));
        };
        auto terminal = [&](const char *name, std::vector<PositionalParameter> positional,
                            std::vector<NamedParameter> named, const char *object) {
            TerminalDeclaration t;
            t.name = name;
            t.positional = std::move(positional);
            t.named = std::move(named);
            t.object = object;
            const bool rendsObject = *object != '\0';
            t.pieces = [record, rendsObject](const TerminalCall &call, PieceOutput &out) { record(call, out, rendsObject); };
            return t;
        };
        const NamedParameter count = key("compte", "1"), level = key("niveau", "1", false);
        const NamedParameter lobe = key("lobe", lobeUnit, false), overlap = key("recouvrement", lobeUnit, false);
        LibraryDeclaration l;
        l.name = "rose";
        l.terminals.push_back(terminal("cadre", {}, {key("diametre", "m"), count, key("phase", "deg")}, ""));
        l.terminals.push_back(terminal("oeil", {}, {key("rayon", "ratio"), count, key("phase", "deg"), level}, ""));
        l.terminals.push_back(terminal("compartiment", {PositionalParameter(Genre::Str)},
                                       {count, key("rayon_interieur", "ratio"), key("rayon_exterieur", "ratio"),
                                        key("membre", "ratio"), lobe, overlap},
                                       "secteur"));
        l.terminals.push_back(terminal("couple", {ObjectParameter("secteur"), PositionalParameter(Genre::Str)},
                                       {count, key("rayon_exterieur", "ratio"), key("arcature", "ratio"),
                                        key("membre", "ratio"), lobe, overlap},
                                       "secteur"));
        l.terminals.push_back(terminal("ecoincon", {ObjectParameter("secteur")},
                                       {key("rayon_exterieur", "ratio"), key("membre", "ratio")}, "secteur"));
        l.terminals.push_back(terminal("pose", {ObjectParameter("secteur")}, {key("angle", "deg"), level}, ""));
        l.terminals.push_back(terminal("pierre", {}, {}, ""));
        l.terminals.push_back(terminal("extrusion", {}, {key("epaisseur", "m")}, ""));
        return l;
    }

    std::shared_ptr<const GrammarTree> load(const std::string &text, std::shared_ptr<Log> log, const char *lobeUnit = "ratio")
    {
        auto registry = std::make_shared<LibraryRegistry>();
        registry->Add(fakeRose(std::move(log), lobeUnit));
        return LoadGrammar(text, "esquisse:rose_zones.grammar", registry);
    }

    std::vector<LoggedCall> derive(const GrammarParameters &given)
    {
        auto log = std::make_shared<Log>();
        MeshSink sink;
        Derive(Instantiate(load(sketch(), log), given), sink);
        return log->calls;
    }

    // "categorie|sujet" de la premiere faute (chargement, instanciation ou
    // derivation), ou "derive".
    std::string outcome(const std::string &text, const GrammarParameters &given = {}, const char *lobeUnit = "ratio")
    {
        try
        {
            auto log = std::make_shared<Log>();
            MeshSink sink;
            Derive(Instantiate(load(text, log, lobeUnit), given), sink);
        }
        catch (const GrammarError &e)
        {
            return std::string(CategoryId(e.Category())) + "|" + e.Subject();
        }
        return "derive";
    }

    std::string replaced(std::string text, const std::string &from, const std::string &to)
    {
        const std::size_t at = text.find(from);
        EXPECT_NE(at, std::string::npos) << from;
        if (at != std::string::npos)
            text.replace(at, from.size(), to);
        return text;
    }

    LoggedCall expected(const char *terminal, std::map<std::string, double> named, const char *head = "",
                        int object = -1)
    {
        LoggedCall c;
        c.terminal = terminal;
        c.head = head;
        c.object = object;
        c.named = std::move(named);
        return c;
    }

    struct Branch
    {
        bool offset = false;          // fond = decale (F1)
        bool openSpandrels = false;   // ecoincons = ajoures
        double phiInt = 90.0;         // phi_int ; phi_ext = phi_int + 180 / 24
    };

    // Derivation a la main du contrat (par. 7.1) : parametres par defaut, sauf
    // ceux que fixe `b`. Les valeurs sont ecrites comme le contrat les calcule.
    std::vector<LoggedCall> handDerivation(const Branch &b)
    {
        const char *head = "trilobee_piedroits";
        const double phiExt = b.phiInt + 7.5;
        std::vector<LoggedCall> calls;
        calls.push_back(expected("rose.cadre", {{"diametre", 9.6}, {"compte", 24.0}, {"phase", b.phiInt}}));
        calls.push_back(
            expected("rose.oeil", {{"rayon", 0.078}, {"compte", 12.0}, {"phase", b.phiInt}, {"niveau", 0.0}}));
        calls.push_back(expected("rose.compartiment",
                                 {{"compte", 12.0},
                                  {"rayon_interieur", 0.078 + 0.024},
                                  {"rayon_exterieur", 0.265},
                                  {"membre", 0.0135},
                                  {"lobe", 0.35},
                                  {"recouvrement", 1.06}},
                                 head));
        for (int k = 0; k < 12; ++k)
            calls.push_back(expected("rose.pose", {{"angle", b.phiInt + 30.0 * k}, {"niveau", 1.0}}, "", 0));
        if (!b.offset)
        {
            calls.push_back(expected("rose.compartiment",
                                     {{"compte", 24.0},
                                      {"rayon_interieur", 0.27},
                                      {"rayon_exterieur", 0.5 - 0.02},
                                      {"membre", 0.0135},
                                      {"lobe", 0.35},
                                      {"recouvrement", 1.06}},
                                     head));
            for (int k = 0; k < 24; ++k)
                calls.push_back(expected("rose.pose", {{"angle", phiExt + 15.0 * k}, {"niveau", 2.0}}, "", 1));
        }
        else
        {
            calls.push_back(expected("rose.couple",
                                     {{"compte", 24.0},
                                      {"rayon_exterieur", 0.5 - 0.02},
                                      {"arcature", 0.0255},
                                      {"membre", 0.0135},
                                      {"lobe", 0.35},
                                      {"recouvrement", 1.06}},
                                     head, 0));
            for (int k = 0; k < 12; ++k)
                calls.push_back(expected("rose.pose", {{"angle", b.phiInt + 30.0 * k}, {"niveau", 2.0}}, "", 1));
            if (b.openSpandrels)
            {
                calls.push_back(
                    expected("rose.ecoincon", {{"rayon_exterieur", 0.5 - 0.02}, {"membre", 0.0135}}, "", 1));
                for (int k = 0; k < 12; ++k)
                    calls.push_back(
                        expected("rose.pose", {{"angle", b.phiInt + 30.0 * k}, {"niveau", 3.0}}, "", 2));
            }
        }
        calls.push_back(expected("rose.pierre", {}));
        return calls;
    }

    std::vector<std::string> keysOf(const std::map<std::string, double> &named)
    {
        std::vector<std::string> keys;
        for (const auto &[k, v] : named)
            keys.push_back(k);
        return keys;
    }

    // Chaque appel : terminal, tete, objet recu, ensemble exact des cles nommees
    // et leurs valeurs.
    void expectCalls(const std::vector<LoggedCall> &actual, const std::vector<LoggedCall> &wanted)
    {
        ASSERT_EQ(actual.size(), wanted.size());
        for (std::size_t i = 0; i < wanted.size(); ++i)
        {
            const LoggedCall &a = actual[i];
            const LoggedCall &w = wanted[i];
            EXPECT_EQ(a.terminal, w.terminal) << "appel " << i;
            EXPECT_EQ(a.head, w.head) << "appel " << i << ' ' << w.terminal;
            EXPECT_EQ(a.object, w.object) << "appel " << i << ' ' << w.terminal;
            EXPECT_EQ(keysOf(a.named), keysOf(w.named)) << "appel " << i << ' ' << w.terminal;
            for (const auto &[k, v] : w.named)
            {
                const auto found = a.named.find(k);
                if (found != a.named.end())
                    EXPECT_DOUBLE_EQ(found->second, v) << "appel " << i << ' ' << w.terminal << '.' << k;
            }
        }
    }
} // namespace

TEST(TEST_cgarchi_gothic_rose_zones_sketch, the_sketch_loads_against_the_real_loader)
{
    const std::shared_ptr<const GrammarTree> tree = load(sketch(), std::make_shared<Log>());
    EXPECT_EQ(tree->id, "rose-zones/v2");
}

// F0 : les 41 appels du contrat (par. 7.1), dont un compartiment interieur et
// un exterieur, chacun lie une fois.
TEST(TEST_cgarchi_gothic_rose_zones_sketch, each_zone_rule_binds_its_sector_once_on_the_arc_bottom)
{
    expectCalls(derive({{"fond", "arc"}, {"ecoincons", "aveugles"}}), handDerivation({}));
}

// F1 (lot R4-4) : la paire exterieure lit le secteur interieur, l'ecoincon lit
// la paire ; chacun est lie une fois et pose n_int fois. Les defauts sont F1
// a ecoincons ajoures. Sans ecoincons ajoures, ni l'ecoincon ni ses poses.
TEST(TEST_cgarchi_gothic_rose_zones_sketch, the_offset_branch_binds_the_pair_and_the_spandrel_once)
{
    Branch openSpandrels;
    openSpandrels.offset = true;
    openSpandrels.openSpandrels = true;
    expectCalls(derive({}), handDerivation(openSpandrels));
    expectCalls(derive({{"fond", "decale"}, {"ecoincons", "ajoures"}}), handDerivation(openSpandrels));

    Branch blindSpandrels;
    blindSpandrels.offset = true;
    expectCalls(derive({{"fond", "decale"}, {"ecoincons", "aveugles"}}), handDerivation(blindSpandrels));
}

// rayon_sur_axe : les deux zones tournent ensemble, en F1 (defauts) et en F0.
TEST(TEST_cgarchi_gothic_rose_zones_sketch, the_phase_rotates_both_zones_together)
{
    Branch phase;
    phase.phiInt = 105.0;
    expectCalls(derive({{"phase", "rayon_sur_axe"}, {"fond", "arc"}, {"ecoincons", "aveugles"}}), handDerivation(phase));

    phase.offset = true;
    phase.openSpandrels = true;
    expectCalls(derive({{"phase", "rayon_sur_axe"}}), handDerivation(phase));
}

// Le chargeur sait refuser la construction que l'esquisse evite : une liaison
// dans une regle de multiplicite > 1 (specification, par. 8.3).
TEST(TEST_cgarchi_gothic_rose_zones_sketch, a_zone_rule_called_twice_is_a_duplicate_binding)
{
    EXPECT_EQ(outcome(replaced(sketch(), "    ZoneInterieure\n", "    ZoneInterieure\n    ZoneInterieure\n")),
              "ancre-dupliquee|si");
    EXPECT_EQ(outcome(replaced(sketch(), "    ZoneExterieure\n    rose.pierre",
                               "    for z in 1 .. 2 : ZoneExterieure\n    rose.pierre")),
              "ancre-dupliquee|se");
}

// A recouvrement = 1,06, la borne de `lobe` vaut 1 / (1 + 2 x 1,06) = 0,32051 ;
// 0,318 et 0,324 l'encadrent, et 0,324 la separe d'une borne voisine,
// 1 / (2 + 1,06) = 0,32680. `recouvrement` n'a pas de `require` : son domaine
// est celui du parametre, lobes tangents (1) compris. A n_int = 3, C1-P n'a
// de domaine que pour recouvrement > 1 (contrat, par. 3.4).
TEST(TEST_cgarchi_gothic_rose_zones_sketch, the_requires_name_their_parameter)
{
    EXPECT_EQ(outcome(sketch(), {{"n_ext", "20"}}), "contrainte|n_ext");
    EXPECT_EQ(outcome(sketch(), {{"recouvrement", "1.6"}}), "parametre-domaine|recouvrement");
    EXPECT_EQ(outcome(sketch(), {{"recouvrement", "1"}}), "derive");
    EXPECT_EQ(outcome(sketch(), {{"lobe", "0.3"}}), "contrainte|lobe");
    EXPECT_EQ(outcome(sketch(), {{"lobe", "0.318"}}), "contrainte|lobe");
    EXPECT_EQ(outcome(sketch(), {{"lobe", "0.324"}}), "derive");
    EXPECT_EQ(outcome(sketch(), {{"lobe", "0.3"}, {"tete", "plein_cintre"}}), "derive");
    EXPECT_EQ(outcome(sketch(), {{"n_int", "3"}, {"n_ext", "6"}, {"recouvrement", "1"}}), "contrainte|n_int");
    EXPECT_EQ(outcome(sketch(), {{"n_int", "3"}, {"n_ext", "6"}}), "derive");
    EXPECT_EQ(outcome(sketch(), {{"n_int", "3"}, {"n_ext", "6"}, {"recouvrement", "1"}, {"tete", "plein_cintre"}}),
              "derive");
    EXPECT_EQ(outcome(sketch(), {{"fond", "arc"}}), "contrainte|ecoincons");
    EXPECT_EQ(outcome(sketch(), {{"fond", "arc"}, {"ecoincons", "aveugles"}, {"fond_exterieur", "0.26"}}),
              "contrainte|fond_exterieur");
    EXPECT_EQ(outcome(sketch(), {{"fond_exterieur", "0.26"}}), "derive");
    EXPECT_EQ(outcome(sketch(), {{"anneau_oeil", "0.1"}, {"oeil", "0.2"}}), "contrainte|anneau_oeil");
    EXPECT_EQ(outcome(sketch(), {{"fond", "decale"}, {"arcature", "0.1"}, {"cle_interieure", "0.4"}}),
              "contrainte|arcature");
}

// RC-12 : un rapport sans dimension ne peut pas passer par l'unite `1`, que le
// noyau arrondit a l'entier (comptes).
TEST(TEST_cgarchi_gothic_rose_zones_sketch, a_ratio_under_the_count_unit_is_refused)
{
    std::string asCount = sketch();
    for (int k = 0; k < 3; ++k)   // ZoneInterieure, ZoneExterieure (arc), rose.couple
        asCount = replaced(replaced(asCount, "lobe = lobe ratio", "lobe = lobe 1"), "recouvrement = recouvrement ratio",
                           "recouvrement = recouvrement 1");
    EXPECT_EQ(asCount.find("lobe ratio"), std::string::npos);
    EXPECT_EQ(outcome(asCount, {}, "1"), "evaluation|");
    EXPECT_EQ(outcome(asCount, {}, "ratio"), "type|lobe");
}
