#pragma once

#include "../src/cgre/ssao.h"

#include <cmath>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

//
// ANALYSE DES ARGUMENTS DE LA COMMANDE `ssao` de la console distante : fonctions
// libres, sans wx ni GL, testees dans TU (test/tu_sinaia_ssao_console_parse.cpp).
//
// Chaque jeton est lu EN ENTIER (« 0.1x » est refuse), et la validation des
// valeurs est celle de cgre::IsValidSsaoParams, sur les valeurs converties en
// float : il n'y a qu'une source de verite pour les domaines.
//
namespace sinaia
{

inline bool ParseIntToken (const std::string& token, int& out)
{
	std::istringstream in (token);
	char rest = 0;
	return static_cast<bool> (in >> out) && !(in >> rest);
}

inline bool ParseFloatToken (const std::string& token, float& out)
{
	std::istringstream in (token);
	double v = 0.0;
	char rest = 0;
	if (!static_cast<bool> (in >> v) || (in >> rest))
		return false;
	// Hors de la plage d'un float, la conversion serait indefinie : refusee.
	// « nan » et « inf » ne sont pas lus par l'extraction de flux.
	if (std::fabs (v) > (double)(std::numeric_limits<float>::max) ())
		return false;
	out = (float)v;
	return true;
}

// `toks` : les jetons qui suivent `params`, non vide.
// Forme : [SAMPLES RADIUS_REL [INTENSITY]] [full|half] [blur on|off] -- les
// nombres d'abord (aucun, deux ou trois), puis les options, chacune au plus une
// fois. `p` porte les reglages courants a l'entree, les nouveaux a la sortie ;
// en cas de refus, il est inchange et `err` porte le message de la console.
inline bool ParseSsaoParams (const std::vector<std::string>& toks, cgre::SsaoParams& p, std::string& err)
{
	static const char* kUsage =
		"ERR usage: ssao params [SAMPLES RADIUS_REL [INTENSITY]] [full|half] [blur on|off]\n";
	cgre::SsaoParams q = p;
	std::size_t numbers = 0;
	while (numbers < toks.size () && numbers < 3)
	{
		const std::string& t = toks[numbers];
		if (t == "full" || t == "half" || t == "blur")
			break;
		++numbers;
	}
	if (numbers == 1)
	{
		err = kUsage;
		return false;
	}
	if (numbers >= 2)
	{
		if (!ParseIntToken (toks[0], q.samples) || !ParseFloatToken (toks[1], q.radiusRel)
		    || (numbers == 3 && !ParseFloatToken (toks[2], q.intensity)))
		{
			err = kUsage;
			return false;
		}
	}
	std::size_t i = numbers;
	bool seenResolution = false, seenBlur = false;
	while (i < toks.size ())
	{
		cgre::SsaoResolution res;
		if (!seenResolution && cgre::ParseSsaoResolution (toks[i], res))
		{
			q.resolution = res;
			seenResolution = true;
			++i;
		}
		else if (!seenBlur && toks[i] == "blur" && i + 1 < toks.size ()
		         && (toks[i + 1] == "on" || toks[i + 1] == "off"))
		{
			q.blur = (toks[i + 1] == "on");
			seenBlur = true;
			i += 2;
		}
		else
		{
			err = kUsage;
			return false;
		}
	}
	if (!cgre::IsValidSsaoParams (q))
	{
		std::ostringstream os;
		os << "ERR out of range: SAMPLES in [1, " << cgre::kSsaoMaxSamples << "], RADIUS_REL in ["
		   << cgre::kSsaoMinRadiusRel << ", 1], INTENSITY in ]0, " << cgre::kSsaoMaxIntensity << "]\n";
		err = os.str ();
		return false;
	}
	p = q;
	return true;
}

// `ssao noise bayer4|bayer4n|p2|flat` : un seul jeton, nom exact. Faux, `out`
// inchange, sinon.
inline bool ParseSsaoNoiseArgs (const std::vector<std::string>& toks, cgre::SsaoNoise& out)
{
	cgre::SsaoNoise n = out;
	if (toks.size () != 1 || !cgre::ParseSsaoNoise (toks[0], n))
		return false;
	out = n;
	return true;
}

// `ssao qsrc half|full`, `ssao psrc center|sub` : un seul jeton, nom exact.
// Faux, `out` inchange, sinon.
inline bool ParseSsaoQSourceArgs (const std::vector<std::string>& toks, cgre::SsaoQSource& out)
{
	cgre::SsaoQSource q = out;
	if (toks.size () != 1 || !cgre::ParseSsaoQSource (toks[0], q))
		return false;
	out = q;
	return true;
}

inline bool ParseSsaoPSourceArgs (const std::vector<std::string>& toks, cgre::SsaoPSource& out)
{
	cgre::SsaoPSource p = out;
	if (toks.size () != 1 || !cgre::ParseSsaoPSource (toks[0], p))
		return false;
	out = p;
	return true;
}

// `ssao force V|off` : V dans [0, 1], `off` rend -1.
inline bool ParseSsaoForce (const std::vector<std::string>& toks, float& value)
{
	if (toks.size () != 1)
		return false;
	if (toks[0] == "off")
	{
		value = -1.f;
		return true;
	}
	float v = 0.f;
	if (!ParseFloatToken (toks[0], v) || !(v >= 0.f && v <= 1.f))
		return false;
	value = v;
	return true;
}

} // namespace sinaia
