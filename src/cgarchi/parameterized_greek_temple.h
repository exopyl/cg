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
// vide si ses douze parties sont toutes construites ou completes
// (classical::ReportMonumentParts du document entier, sans maillage ni retrait de
// l'interieur) :
//   « monument partiel : construit : krepis ; absentes du document : colonnes,
//   entablement, ... ; incompletes : cella (manquent cella.x cella.y) ;
//   bloquees : porches (depend de cella) »
// Chaque liste n'apparait que si elle est non vide, ses parties dans l'ordre de
// classical::MonumentPart. Le peristyle complet sans geometrie propre
// (CompleteNotBuilt) n'est ni construit ni manquant : il n'est pas nomme.
// Leve std::invalid_argument pour un nom inconnu (EmbeddedMonument).
std::string GreekTempleMonumentWarning (const std::string &name);

// Temple grec d'un monument releve du depot, construit par
// classical::BuildMonumentMesh depuis son document embarque : les parties
// completement renseignees, sans raffinement optique.
//
// « Monument » : Hephaistos (Hephaisteion d'Athenes, toutes les parties), Ares
// et Parthenon (krepis seule dans leurs documents). « Interior » (coche par
// defaut) garde la cella et l'interieur ; decoche, le document est d'abord
// prive de la cella et des blocs qui l'exigent (classical::MonumentExterior) :
// le temple exterieur seul. Sans effet sur un document sans cella.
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
	void SetMonument (int monument) { m_monument = monument; }
	void SetInterior (bool interior) { m_interior = interior; }

private:
	int  m_monument = static_cast<int> (GreekTempleMonument::Hephaistos);
	bool m_interior = true;
	std::string m_lastError, m_warnings;
};

} // namespace cgarchi
