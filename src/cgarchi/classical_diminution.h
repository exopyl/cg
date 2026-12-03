#pragma once

#include <optional>

#include <cgarchi/classical_orders.h>

namespace cgarchi
{
namespace classical
{

// ============================================================================
//  Diminution du fut (Vignole, pl. XXXI)
// ============================================================================
//
// y est compte depuis le pied du fut (sommet de la base), H est la hauteur du
// fut ; rayons et hauteurs dans la meme unite.
//
// Methode 1 (toscan, dorique) : r = R jusqu'a H/3, puis
//   r(y) = R cos(u arccos(r_sup / R)),  u = (y - H/3) / (2H/3).
//
// Methode 2 (ionique, corinthien, composite) : conchoide de Nicomede. Origine
// sur l'axe au tiers ; k = sqrt(CD^2 - r_sup^2) ; e = r_sup (2H/(3k) - 1) ; la
// droite issue de E(-e, 0) coupe l'axe en (0, t), d = sqrt(e^2 + t^2), et le
// point du contour est (CD e / d, H/3 + t (1 + CD/d)). y(t) est strictement
// croissant. Le rayon est maximal (= CD) au tiers : le contour n'est PAS
// monotone, il croit jusqu'a H/3 puis decroit.

double CosineShaftRadius (double y, double H, double lowerRadius, double upperRadius);

class Conchoid
{
public:
	// Leve std::invalid_argument si CD <= r_sup ou si e <= 0.
	Conchoid (double H, double upperRadius, double cd);

	double Cd () const { return m_cd; }

	// Rayon a la hauteur y, y dans [0, H] (bornee par la bissection en t).
	double Radius (double y) const;

	// Point (rayon, hauteur) du parametre t.
	void At (double t, double &radius, double &y) const;

private:
	double m_H, m_cd, m_e;
};

// CD qui donne un rayon `lowerRadius` au pied du fut (y = 0). C'est la regle du
// generateur : Vignole ne l'enonce pas, il grave CD = 29/27 M.
double SolveConchoidCD (double H, double upperRadius, double lowerRadius);

// Contour du fut d'un ordre, en parties : H = fut_M x parties par module x
// heightFactor, R = diam_inf / 2, r_sup = diam_sup / 2.
//
// `heightFactor` (elancement) allonge le fut : la methode de diminution de la
// source est appliquee a la hauteur H ainsi multipliee (methode 1 : le
// contour est etire verticalement ; methode 2 : CD est resolu pour H).
// `entasis` false remplace la methode de la source par le tronc de cone
// r(y) = R + (r_sup - R) y / H : memes rayons en y = 0 et y = H, sans
// renflement ni courbure. Defauts (1, true) : contour de la source, au bit pres.
// Convention du generateur, non tiree des sources (registre des conventions,
// classical_orders_implementation.md §10.21, EL-1 et EL-2).
// Leve std::invalid_argument si heightFactor n'est pas fini et > 0.
class ShaftProfile
{
public:
	explicit ShaftProfile (const OrderData &order, double heightFactor = 1.0, bool entasis = true);

	double Height () const { return m_H; }
	double LowerRadius () const { return m_lower; }
	double UpperRadius () const { return m_upper; }
	DiminutionMethod Method () const { return m_method; }
	bool Entasis () const { return m_entasis; }
	double ConchoidCd () const { return m_cd; }   // 0 en methode 1 et sans entasis

	double Radius (double y) const;

private:
	double m_H = 0.0, m_lower = 0.0, m_upper = 0.0, m_cd = 0.0;
	DiminutionMethod m_method = DiminutionMethod::Cosine;
	bool m_entasis = true;
	std::optional<Conchoid> m_conchoid;
};

} // namespace classical
} // namespace cgarchi
