#pragma once

// Lecture rapide de nombres decimaux, IDENTIQUE au bit pres a std::from_chars.
//
// En-tete INTERNE a cgmesh (lecteurs OBJ et STL ASCII) : pas d'API publique.

#include <charconv>
#include <cstdint>
#include <cstring>
#include <system_error>

namespace cgmesh_internal
{
	// Chemin rapide de lecture d'un flottant decimal, IDENTIQUE au bit pres a
	// std::from_chars quand il repond.
	//
	// std::from_chars<float> de MSVC coutait ~50 ns par valeur : la moitie de
	// l'import d'un gros OBJ. Le cas courant (`70.102058`, `-1.5e-3`) a au plus
	// 15 chiffres significatifs et un exposant decimal modere ; la valeur se
	// calcule alors exactement (algorithme de Clinger) : mantisse et 10^k sont
	// representables exactement en double, et UNE multiplication ou division
	// correctement arrondie donne le double le plus proche du decimal.
	//
	// Le passage double -> float est un second arrondi, faux seulement si le
	// double tombe PILE au milieu de deux float (aucun milieu ne peut se trouver
	// strictement entre le decimal et son double le plus proche, sinon ce milieu
	// -- lui-meme un double -- serait plus proche). Ce cas est detecte et rendu
	// a from_chars, comme tout ce qui sort du chemin rapide (inf, nan, mantisse
	// trop longue, exposant extreme).
	//
	// Rend false sans rien ecrire quand il ne conclut pas.
	inline bool FastParseFloat (const char *p, const char *e, float &out, const char *&end)
	{
		static const double kPow10[23] = {
			1e0, 1e1, 1e2, 1e3, 1e4, 1e5, 1e6, 1e7, 1e8, 1e9, 1e10, 1e11,
			1e12, 1e13, 1e14, 1e15, 1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22 };

		const char *q = p;
		const bool neg = (q < e && *q == '-');
		if (neg) q++;

		std::uint64_t mant = 0;
		int nd = 0, exp10 = 0;
		bool any = false;
		for (; q < e && (unsigned)(*q - '0') < 10u; q++)
		{
			any = true;
			const unsigned d = (unsigned)(*q - '0');
			if (mant == 0 && d == 0) continue;            // zero de tete
			if (++nd > 15) return false;
			mant = mant * 10 + d;
		}
		if (q < e && *q == '.')
		{
			for (q++; q < e && (unsigned)(*q - '0') < 10u; q++)
			{
				any = true;
				const unsigned d = (unsigned)(*q - '0');
				exp10--;
				if (mant == 0 && d == 0) continue;        // 0.00x : decalage seul
				if (++nd > 15) return false;
				mant = mant * 10 + d;
			}
		}
		if (!any)
			return false;

		// Exposant : consomme seulement s'il porte au moins un chiffre, comme
		// from_chars (« 1e » se lit 1, et s'arrete avant le e).
		if (q < e && (*q == 'e' || *q == 'E'))
		{
			const char *r = q + 1;
			bool eneg = false;
			if (r < e && (*r == '+' || *r == '-')) { eneg = (*r == '-'); r++; }
			if (r < e && (unsigned)(*r - '0') < 10u)
			{
				int x = 0;
				for (; r < e && (unsigned)(*r - '0') < 10u; r++)
					if (x < 100000) x = x * 10 + (*r - '0');
				exp10 += eneg ? -x : x;
				q = r;
			}
		}

		if (exp10 < -22 || exp10 > 22)
			return false;

		double d = (double)mant;   // exact : au plus 15 chiffres
		d = (exp10 < 0) ? d / kPow10[-exp10] : d * kPow10[exp10];

		std::uint64_t bits;
		memcpy (&bits, &d, sizeof(bits));
		if ((bits & 0x1FFFFFFFull) == 0x10000000ull)
			return false;          // milieu exact de deux float : cf. ci-dessus

		out = (float)(neg ? -d : d);
		end = q;
		return true;
	}

	// Meme chemin rapide, en DOUBLE : le resultat de l'algorithme de Clinger est
	// deja le double le plus proche du decimal, sans second arrondi. Identique
	// au bit pres a strtod / std::from_chars<double> quand il repond.
	inline bool FastParseDouble (const char *p, const char *e, double &out, const char *&end)
	{
		static const double kPow10[23] = {
			1e0, 1e1, 1e2, 1e3, 1e4, 1e5, 1e6, 1e7, 1e8, 1e9, 1e10, 1e11,
			1e12, 1e13, 1e14, 1e15, 1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22 };

		const char *q = p;
		const bool neg = (q < e && *q == '-');
		if (neg) q++;

		std::uint64_t mant = 0;
		int nd = 0, exp10 = 0;
		bool any = false;
		for (; q < e && (unsigned)(*q - '0') < 10u; q++)
		{
			any = true;
			const unsigned d = (unsigned)(*q - '0');
			if (mant == 0 && d == 0) continue;            // zero de tete
			if (++nd > 15) return false;
			mant = mant * 10 + d;
		}
		if (q < e && *q == '.')
		{
			for (q++; q < e && (unsigned)(*q - '0') < 10u; q++)
			{
				any = true;
				const unsigned d = (unsigned)(*q - '0');
				exp10--;
				if (mant == 0 && d == 0) continue;        // 0.00x : decalage seul
				if (++nd > 15) return false;
				mant = mant * 10 + d;
			}
		}
		if (!any)
			return false;

		// Exposant : consomme seulement s'il porte au moins un chiffre, comme
		// from_chars (« 1e » se lit 1, et s'arrete avant le e).
		if (q < e && (*q == 'e' || *q == 'E'))
		{
			const char *r = q + 1;
			bool eneg = false;
			if (r < e && (*r == '+' || *r == '-')) { eneg = (*r == '-'); r++; }
			if (r < e && (unsigned)(*r - '0') < 10u)
			{
				int x = 0;
				for (; r < e && (unsigned)(*r - '0') < 10u; r++)
					if (x < 100000) x = x * 10 + (*r - '0');
				exp10 += eneg ? -x : x;
				q = r;
			}
		}

		if (exp10 < -22 || exp10 > 22)
			return false;

		double d = (double)mant;   // exact : au plus 15 chiffres
		d = (exp10 < 0) ? d / kPow10[-exp10] : d * kPow10[exp10];

		out = neg ? -d : d;
		end = q;
		return true;
	}

	// Flottant en tete de [p, e) : chemin rapide, puis std::from_chars pour ce
	// qu'il ne conclut pas. '+' de tete accepte, comme sscanf("%f"). Rend false
	// sans rien ecrire si rien n'est lisible ; sinon `end` pointe apres le
	// nombre (qui peut ne couvrir qu'un PREFIXE de [p, e), comme from_chars).
	inline bool ParseFloat (const char *p, const char *e, float &out, const char *&end)
	{
		if (p < e && *p == '+') p++;
		float v;
		if (FastParseFloat (p, e, v, end))
		{
			out = v;
			return true;
		}
		const std::from_chars_result r = std::from_chars (p, e, v);
		if (r.ec != std::errc ())
			return false;
		out = v;
		end = r.ptr;
		return true;
	}


	// Double en tete de [p, e) : chemin rapide, puis std::from_chars<double>.
	// '+' de tete accepte, comme strtod.
	inline bool ParseDouble (const char *p, const char *e, double &out, const char *&end)
	{
		if (p < e && *p == '+') p++;
		double v;
		if (FastParseDouble (p, e, v, end))
		{
			out = v;
			return true;
		}
		const std::from_chars_result r = std::from_chars (p, e, v);
		if (r.ec != std::errc ())
			return false;
		out = v;
		end = r.ptr;
		return true;
	}
}
