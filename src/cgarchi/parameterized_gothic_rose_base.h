#pragma once

#include <string>

#include <cgarchi/architecture_gothic.h>   // GothicBuildReport
#include <cgarchi/shape_grammar_core.h>    // GrammarParameters
#include <cgarchi/shape_grammar_rose.h>    // RoseDerivation, RoseDerivationContext
#include "parameterized_shapes.h"          // ParameterizedMesh

namespace cgarchi
{

// ---------------------------------------------------------------------------
// Base commune des roses gothiques du catalogue
// ---------------------------------------------------------------------------
//
// Une rose du catalogue enveloppe une grammaire embarquee de la bibliotheque
// `rose` (shape_grammar_rose.h). La base porte la generation et ses diagnostics ;
// la classe derivee fournit ses reglages (ClampSettings, GetParameters), leur
// traduction (DerivationParameters), sa grammaire (GrammarId, Derive) et son nom.
//
// Une combinaison de reglages hors du domaine faisable rend un maillage VIDE, et
// LastError () nomme l'erreur du rapport. Une exception de la derivation
// (std::exception) est rapportee de meme, en construction_failed
// « exception : ... ». Une pierre extrudee malgre une region invalide
// (MeshNotStrict) garde son maillage ; Report () la porte, et Warnings () aussi.
//
// Regenerate appelle des methodes virtuelles : c'est le constructeur de la classe
// derivee, et non celui de la base, qui produit le premier maillage.
class ParameterizedGothicRoseBase : public ParameterizedMesh
{
public:
	// Borne les reglages en place, remet a zero LastError, Warnings et Layers,
	// puis derive.
	void Regenerate () override;

	// Erreur de la derniere generation, « code (parametre) : message » ; vide
	// si elle a produit un maillage.
	const std::string &LastError () const { return m_lastError; }

	// Avertissements de la derniere generation (FeatureDropped, garde,
	// MeshNotStrict...), un par ligne ; vide s'il n'y en a pas.
	const std::string &Warnings () const { return m_warnings; }

	// Rapport et calques de la derniere derivation (repere canonique).
	const GothicBuildReport &Report () const { return m_layers.report; }
	const shape_grammar::RoseDerivationContext &Layers () const { return m_layers; }

protected:
	// Ramene les reglages courants dans leurs intervalles.
	virtual void ClampSettings () = 0;

	// Reglages courants traduits en parametres de la grammaire.
	virtual shape_grammar::GrammarParameters DerivationParameters () const = 0;

	// Identifiant de la grammaire, pour les messages : « rose-roue/v2 ».
	virtual const char *GrammarId () const = 0;

	// Derivation de la grammaire. Une classe derivee d'une rose peut la remplacer
	// (autre grammaire, derivation instrumentee).
	virtual shape_grammar::RoseDerivation Derive (const shape_grammar::GrammarParameters &params) const = 0;

private:
	shape_grammar::RoseDerivationContext m_layers;
	std::string m_lastError, m_warnings;
};

// Texte d'un parametre reel de grammaire : max_digits10 du double, relu a
// l'identique.
std::string GothicRoseReal (double x);

} // namespace cgarchi
