#pragma once

#include <string>
#include <vector>

// Compte rendu d'un export : ce que le fichier ecrit ne porte pas, et pourquoi un
// export a echoue. Destine a l'APPELANT (interface, ligne de commande), qui choisit
// ce qu'il affiche ; `kind` et les noms permettent de trier ou de traduire sans
// analyser `message`.
//
// Les ecrivains GLB, OBJ et STL le renseignent. Limites : l'OBJ ne signale pas les
// normales, que son lecteur recalcule ; le STL dit tout ce qu'il ne porte pas en une
// seule perte.

struct ExportIssue
{
	enum class Kind {
		object_skipped,      // maillage absent du fichier
		texture_omitted,     // materiau ecrit sans l'une de ses cartes
		attribute_omitted,   // segments, points, tangentes, occlusion par sommet, second jeu
		                     // d'UV, et pour le STL tout ce qui n'est pas un triangle
		approximated         // valeur sans equivalent exact, ou non finie et remplacee
	};

	Kind kind;
	std::string object;     // nom du maillage ; vide si la perte ne tient pas a lui
	std::string material;   // nom du materiau, ou nom de remplacement `material_<i>`,
	                        // propre a `object` ; vide si sans objet
	std::string message;    // phrase complete, sans retour a la ligne
};

// Identifiant stable, pour une sortie structuree.
inline const char* exportIssueKindName (ExportIssue::Kind kind)
{
	switch (kind)
	{
	case ExportIssue::Kind::object_skipped:    return "object_skipped";
	case ExportIssue::Kind::texture_omitted:   return "texture_omitted";
	case ExportIssue::Kind::attribute_omitted: return "attribute_omitted";
	case ExportIssue::Kind::approximated:      return "approximated";
	}
	return "unknown";
}

struct ExportReport
{
	std::vector<ExportIssue> issues;   // chaque perte une seule fois
	std::string error;                 // vide si l'export a reussi
	bool outOfSpace = false;           // echec faute de memoire, ou au-dela de la taille d'un GLB
};
