#pragma once

// ============================================================================
//  Arc brise
// ============================================================================
//
// Longueurs en metres. Un demi-arc a son centre sur la ligne de naissance, au-dela
// de l'axe quand l'arc est moins aigu que l'equilateral (rayon < portee), sur l'autre
// naissance quand il l'est. Registre des conventions :
// src/cgarchi/docs/gothic_church_plan.md.
//
// Refus (std::invalid_argument) : cote non finie ou nulle, fleche au-dessous du plein
// cintre, compte de segments nul.

#include <vector>

#include <cgarchi/romanesque_wall.h>   // Point2

namespace cgarchi
{
namespace gothic
{

using romanesque::Point2;
using romanesque::Point3;

// Arc de portee `span` et de fleche `rise`, sur des pieds-droits de hauteur `raise`.
struct PointedArc
{
	double span = 0.0, rise = 0.0, raise = 0.0;

	double Radius () const;   // (rise^2 + span^2 / 4) / span
	double Sweep () const;    // angle d'un demi-arc, en radians
};

// Fleche d'un arc de demi-ouverture `half` et de rayon `radius`.
double ArcRise (double half, double radius);

// Segments d'un demi-arc d'angle `sweep`, pour `segments` segments au tour complet ; deux au moins.
int ArcSegments (double sweep, int segments);

// Points (recul depuis la naissance vers l'axe, hauteur) d'un demi-arc et de son pied-droit, a
// pas egal le long de l'ensemble : n + 1 points, de (0, 0) a (span / 2, raise + rise).
std::vector<Point2> HalfArc (const PointedArc &arc, int n);

// Contour direct d'une baie d'axe `axis` : appui de gauche a droite, puis arc brise de droite a
// gauche, n segments par demi-arc ; 2 n + 3 points, symetriques par rapport a l'axe.
std::vector<Point2> PointedBay (double axis, double sill, double half, double springing, double radius, int n);

} // namespace gothic
} // namespace cgarchi
