#pragma once

#include <string>

#include "parameterized_shapes.h"   // ParameterizedMesh

namespace cgarchi
{

// Choix de « Monument », dans l'ordre de ses choix (valeur persistee : indice).
enum class GreekTempleMonument { Hephaistos, Ares, Parthenon };

constexpr int kGreekTempleMonumentCount = 3;

// Document embarque du monument (classical::EmbeddedMonument) : "temple-hephaistos",
// "temple-ares" ou "temple-parthenon". Leve std::invalid_argument, prefixe
// « Greek Temple : », pour un indice hors de [0, kGreekTempleMonumentCount).
const char *GreekTempleDocumentName (int monument);

// Avertissement de monument partiel du document `name` (classical::EmbeddedMonument),
// vide si ses quatorze parties sont toutes construites ou completes
// (classical::ReportMonumentParts du document entier, sans maillage ni retrait de
// l'interieur) :
//   « monument partiel : construit (document) : krepis ; absentes du document :
//   colonnes, entablement, ... ; incompletes : cella (manquent cella.x cella.y) ;
//   bloquees : porches (depend de cella) »
// « construit (document) » nomme les parties construites par le document entier,
// Interior coche ou non : sans Interior, la cella et les porches y restent.
// Chaque liste n'apparait que si elle est non vide, ses parties dans l'ordre de
// classical::MonumentPart. Le peristyle complet sans geometrie propre
// (CompleteNotBuilt) n'est ni construit ni manquant : il n'est pas nomme. Une
// partie absente que des blocs presents excluent, directement ou parce que ses blocs
// en exigent un exclu (MonumentPartExcludedBy, decisions P9-18 et F2), ne l'est pas
// non plus : le Parthenon n'a pas d'avertissement de monument partiel. La couverture
// (Roof) absente n'est pas nommee (decision P10-9).
// Leve std::invalid_argument pour un nom inconnu (EmbeddedMonument).
std::string GreekTempleMonumentWarning (const std::string &name);

// Temple grec d'un monument releve du depot, construit par
// classical::BuildMonumentMesh depuis son document embarque : les parties
// completement renseignees, sans raffinement optique.
//
// « Monument » : Hephaistos (Hephaisteion d'Athenes, toutes les parties), Ares
// (krepis seule dans son document) et Parthenon (krepis, colonnes du
// peristyle, entablement, fronton, cella et porches). « Interior » (coche par
// defaut) garde la cella et l'interieur ; decoche, le document est d'abord
// prive de la cella et des blocs qui l'exigent (classical::MonumentExterior) :
// le temple exterieur seul. Sans effet sur un document sans cella (Ares).
// « Materials » (Yes, No ; No par defaut) : Yes donne a chaque piece le materiau de
// sa matiere (classical::MonumentMatterView) ; No, aucun materiau. Meme geometrie.
//
// Repere et unites : ceux d'opus (opus.cli/main.cpp) ; le temple de
// classical_temple.h (metres, Z vers le haut, facade d'entree le long de X en
// Y < 0, origine au centre du stylobate), mis a l'echelle 1000 : millimetres.
//
// Construction differee : le constructeur ne construit rien et GetMesh () est
// nul jusqu'au premier Regenerate. Le maillage par defaut (Hephaistos complet)
// depasse le million et demi de faces ; un consommateur qui n'instancie la forme
// que pour lire ses parametres (noeud du graphe, getParams de maker) ne le paie
// pas.
//
// Propriete du maillage et regime d'erreur : ceux de
// ParameterizedClassicalColonnade. Regenerate capture toute std::exception : en
// echec, le maillage est vide, LastError () non vide et Warnings () vide.
class ParameterizedGreekTemple : public ParameterizedMesh
{
public:
	ParameterizedGreekTemple () = default;
	std::vector<Parameter> GetParameters () override;
	void Regenerate () override;
	std::string GetName () const override { return "Greek Temple"; }

	// Message de la derniere generation en echec ; vide si elle a reussi.
	const std::string &LastError () const { return m_lastError; }

	// Avertissements de la derniere generation reussie, un par ligne (separes
	// par '\n'), vide s'il n'y en a pas :
	//   - monument partiel (GreekTempleMonumentWarning) ;
	//   - au-dela de kGreekTempleFaceWarning faces : « maillage lourd : <n> faces
	//     (au-dela de <seuil>) : <conseil> », le conseil invitant a decocher
	//     Interior s'il est coche.
	const std::string &Warnings () const { return m_warnings; }

	// Seuil de l'avertissement de taille : celui de la colonnade.
	static constexpr unsigned kGreekTempleFaceWarning = 300000;

	int  Monument () const { return m_monument; }
	bool Interior () const { return m_interior; }
	bool Materials () const { return m_materials == 0; }
	void SetMonument (int monument) { m_monument = monument; }
	void SetInterior (bool interior) { m_interior = interior; }
	void SetMaterials (bool materials) { m_materials = materials ? 0 : 1; }

private:
	int  m_monument = static_cast<int> (GreekTempleMonument::Hephaistos);
	bool m_interior = true;
	int  m_materials = 1;   // 0 : oui, 1 : non
	std::string m_lastError, m_warnings;
};

} // namespace cgarchi
