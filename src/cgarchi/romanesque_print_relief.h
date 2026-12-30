#pragma once

// Options communes aux reliefs d'impression : tuiles (romanesque_tile_relief.h) et pierres
// (romanesque_stone_relief.h).

namespace cgarchi::shape_grammar
{

struct PrintReliefOptions
{
	double scale = 100.0;     // echelle d'impression : 100 pour 1/100
	double minDetail = 0.2;   // mm sur la piece imprimee : plus petit detail rendu
};

// Leve std::invalid_argument si l'echelle n'est pas finie ou sort de [1, 1000], relief ou non.
void CheckPrintScale (double scale);

} // namespace cgarchi::shape_grammar
