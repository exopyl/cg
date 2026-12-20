#pragma once

// En-tete interne de la fenetre gothique, hors de l'API publique : primitives de
// trace 2D (cercle, contour d'arc, multilobes, ecoincons, motif de rosace) et
// ponts Clipper2, definies dans architecture_gothic.cpp et partagees avec les
// constructions de rosace.
//
// Repere : celui de l'appelant, sans mise a l'echelle ; les seuils
// GothicFeatureThresholds sont absolus. Pas angulaire : `maxAngleRad`, en
// radians par segment.

#include <vector>

#include <cgarchi/architecture_gothic.h>

#include "clipper2/clipper.h"   // PathD, PathsD (vendored, extern/clipper2)

namespace cgarchi::gothic::detail
{

// Contour <-> chemin Clipper2, point par point, dans le meme ordre.
Clipper2Lib::PathD toPathD (const std::vector<Vector2d> &c);
std::vector<Vector2d> fromPathD (const Clipper2Lib::PathD &p);

// Cercle de centre c et de rayon r, sens direct, premier point a l'angle 0 :
// ceil(2 pi / maxAngleRad) points, au moins 12, quel que soit r.
// Precondition : maxAngleRad > 0 (a 0, la conversion en int de ceil(inf) est
// un comportement indefini).
Clipper2Lib::PathD circlePathD (Vector2d c, double r, double maxAngleRad);

// Silhouette d'un arc brise en sens direct : arcLeft (pied droit -> sommet)
// puis arcRight (sommet -> pied gauche), le sommet une seule fois, chaque arc
// echantillonne par tessellateAdaptive(maxAngleRad). Contour ouvert : la corde
// entre les pieds le ferme.
std::vector<Vector2d> archOutlineCcw (const ArchGeom &arch, double maxAngleRad);

// Multilobe rond connexe, un seul contour direct : n lobes (n < 2 pris pour 2)
// culminant au rayon R, separes par n redents au rayon rc (borne a
// [0, 0,98 R]). Chaque lobe est l'arc du cercle passant par redent -> sommet
// -> redent : centre sur l'axe du lobe a dc = (R^2 - rc^2) / (2 (R - rc
// cos(pi / n))) de C, rayon R - dc. Pour les lobes tangents de Havemann,
// fr = R sin(pi / n) / (1 + sin(pi / n)) et rc = (R - fr) cos(pi / n), ce
// cercle est le cercle de lobe : rayon fr, centre a R - fr de C. Pour un
// autre couple (fr, rc), il ne l'est pas. Premier lobe (i = 0) a l'angle phi0,
// lobe i a phi0 + i 2 pi / n. Au moins 4 points par lobe. Vide si le rayon de
// lobe est < 1e-6.
std::vector<Vector2d> cuspedOculusCcw (Vector2d C, double R, int n, double rc,
                                       double phi0, double maxAngleRad);

// Multilobe pointu connexe, un seul contour direct : n pointes (n < 3 pris
// pour 3) au rayon R, n redents au rayon R (0,50 - 0,18 t), t = pointedness / 2
// borne a [0, 1]. Profil polaire r(theta) a theta monotone et r > 0 : contour
// simple pour tout n. Pointe i a l'angle phi0 + (i + 1) 2 pi / n. Au moins 8
// points par lobe.
std::vector<Vector2d> cuspedFlowerPointed (Vector2d C, double R, int n, double phi0,
                                           double pointedness, double maxAngleRad);

// Ecoincons : region - union(solids) (remplissage non nul), retrecis de
// `inset` (joints ronds) si inset > 0.
Clipper2Lib::PathsD filletPaths (const Clipper2Lib::PathD &region, const Clipper2Lib::PathsD &solids,
                                 double inset);

// Largeur de l'anneau de pierre entre le bord d'une rosace de rayon Rr et ses
// vides : max(thr.minRingWidth, 0,10 Rr). Commune au motif lobe et a l'oculus
// simple.
double rosetteRingWidth (double Rr, const GothicFeatureThresholds &thr);

// Motif canonique de rosace, commun a la rosace principale et aux sous-rosaces
// de la recursion : un multilobe connexe (foilType 1 pointu, sinon rond) inscrit
// au rayon Rr - rosetteRingWidth, oculus ouvert, puis les ecoincons entre le
// multilobe et l'anneau, en principe un par lobe, retrecis de
// max(thr.minEyeletInset, 0,28 largeur d'anneau) : un fort retrait peut en
// supprimer ou en scinder, et le multilobe pointu a au moins 3 lobes
// (cuspedFlowerPointed). Contours de vide, multilobe en premier, ecoincons
// d'au moins 3 points ensuite. Vide si n < 2 ou si le multilobe a moins de 3
// points. Une rosace dont le bord ou le rayon interieur est
// <= thr.minRosetteRadius n'a aucun vide : GothicBuildWarning::FeatureDropped
// dans `report` (s'il est fourni).
std::vector<std::vector<Vector2d>> rosetteVoidContours (Vector2d Cr, double Rr, int n,
                                                        int foilType, double pointedness,
                                                        double maxAngleRad,
                                                        const GothicFeatureThresholds &thr,
                                                        GothicBuildReport *report);

} // namespace cgarchi::gothic::detail
