#include "color.h"
#include <algorithm>

Color::Color ()
{
	SetRGBA (255, 255, 255, 255);
}

Color::Color (unsigned char r, unsigned char g, unsigned char b)
{
	SetRGBA (r, g, b, 255);
}

void Color::SetRGB (unsigned char r, unsigned char g, unsigned char b)
{
	SetRGBA (r, g, b, 255);
}

void Color::SetRGBA (unsigned char r, unsigned char g, unsigned char b, unsigned char a)
{
	c[0] = r;
	c[1] = g;
	c[2] = b;
	c[3] = a;
}


//
// Conversions
//
void Color::Int2RGBf (int c, RGBf &rgb)
{
	rgb.r = ((c >> 16) & 255) / 255.f;
	rgb.g = ((c >> 8) & 255) / 255.f;
	rgb.b = (c & 255) / 255.f;
}

void Color::Int2RGBc (int c, RGBc &rgb)
{
	rgb.r = ((c >> 16) & 255);
	rgb.g = ((c >> 8) & 255);
	rgb.b = (c & 255);
}

int Color::RGBc2Int (unsigned char r, unsigned char g, unsigned char b)
{
	return ((int)(r) << 16) | ((int)(g) << 8) | (int)(b);
}

int Color::RGBf2Int (float r, float g, float b)
{
	return ((int)(r * 255) << 16) | ((int)(g * 255) << 8) | (int)(b * 255);
}

int Color::RGBc2Int (RGBc rgb)
{
	return RGBc2Int(rgb.r, rgb.g, rgb.b);
}

int Color::RGBAc2Int (RGBAc rgba)
{
	return RGBc2Int(rgba.r, rgba.g, rgba.b);
}

// r,g,b values are from 0 to 1
// h = [0,360], s = [0,1], v = [0,1]
//		if s == 0, then h = -1 (undefined)
void Color::RGBftoHSV (RGBf rgb, HSVf &hsv)
{
	float r = rgb.r;
	float g = rgb.g;
	float b = rgb.b;
	float h, s, v;

	float min, max, delta;
	min = std::min ({ r, g, b });
	max = std::max ({ r, g, b });
	v = max;				// v
	delta = max - min;
	if( max != 0 )
		s = delta / max;		// s
	else {
		// r = g = b = 0		// s = 0, v is undefined
		hsv.h = -1;
		hsv.s = 0;
		hsv.v = v;
		return;
	}
	if( r == max )
		h = ( g - b ) / delta;		// between yellow & magenta
	else if( g == max )
		h = 2 + ( b - r ) / delta;	// between cyan & yellow
	else
		h = 4 + ( r - g ) / delta;	// between magenta & cyan
	h *= 60;				// degrees
	if( h < 0 )
		h += 360;

	hsv.h = h;
	hsv.s = s;
	hsv.v = v;
}

void Color::HSVtoRGBf (HSVf hsv, RGBf &rgb)
{
	float h = hsv.h;
	float s = hsv.s;
	float v = hsv.v;
	float r = 0, g = 0, b = 0;

	int i;
	float f, p, q, t;
	if( s == 0 ) {
		// achromatic (grey)
		rgb.r = rgb.g = rgb.b = v;
		return;
	}
	h /= 60;			// sector 0 to 5
	i = floor( h );
	f = h - i;			// factorial part of h
	p = v * ( 1 - s );
	q = v * ( 1 - s * f );
	t = v * ( 1 - s * ( 1 - f ) );
	switch( i ) {
		case 0: r = v; g = t; b = p; break;
		case 1: r = q; g = v; b = p; break;
		case 2: r = p; g = v; b = t; break;
		case 3: r = p; g = q; b = v; break;
		case 4: r = t; g = p; b = v; break;
		case 5: r = v; g = p; b = q; break;
	}
	rgb.r = r;
	rgb.g = g;
	rgb.b = b;
}

//
void Color::RGBftoHSL (RGBf rgb, HSLf &hsl)
{
        float max = std::max ({ rgb.r, rgb.g, rgb.b });
        float min = std::min ({ rgb.r, rgb.g, rgb.b });
        float add = max + min;
        float sub = max - min;
        
        float h = 0.f;
	if (max == min) {
		h = 0;
        } else if (max == rgb.r) {
		h = (int)(60 * (rgb.g - rgb.b) / sub + 360) % 360;
        } else if (max == rgb.g) {
		h = 60 * (rgb.b - rgb.r) / sub + 120;
        } else if (max == rgb.b) {
            h = 60 * (rgb.r - rgb.g) / sub + 240;
        }
        
        float l = add / 2.;
        
	float s;
        if (max == min) {
		s = 0;
        } else if (l <= .5) {
		s = sub / add;
        } else {
		s = sub / (2 - add);
        }

	hsl.h = h;
	hsl.s = s;
	hsl.l = l;
}

//
void Color::HSLtoRGBf (HSLf hsl, RGBf &rgb)
{
	float q;
	if (hsl.l < 0.5f) {
		q = hsl.l * (1 + hsl.s);
        } else {
		q = hsl.l + hsl.s - (hsl.l * hsl.s);
        }

        float p = 2 * hsl.l - q;
	float hk = ((int)hsl.h % 360) / 360.f;
	float tr = hk + 1.f / 3.f;
        float tg = hk;
        float tb = hk - 1.f / 3.f;

        float tc[3] = {tr,tg,tb};
	for (int n=0; n<3; n++)
        {
            float t = tc[n];
            if (t < 0) t += 1;
            if (t > 1) t -= 1;
	    if (t < 1.f / 6.f) {
                tc[n] = p + ((q - p) * 6 * t);
            } else if (t < 0.5f) {
                tc[n] = q;
            } else if (t < 2.f / 3.f) {
                tc[n] = p + ((q - p) * 6 * (2.f / 3.f - t));
            } else {
                tc[n] = p;
            }
        }

	rgb.r = tc[0];
	rgb.g = tc[1];
	rgb.b = tc[2];
}

void Color::HSLf2HSVf(HSLf hsl, HSVf &hsv)
{
	RGBf rgb = {0, 0, 0};
	HSLtoRGBf (hsl, rgb);
	RGBftoHSV (rgb, hsv);
}

void Color::HSVf2HSLf(HSVf hsv, HSLf &hsl)
{
	RGBf rgb = {0, 0, 0};
	HSVtoRGBf (hsv, rgb);
	RGBftoHSL (rgb, hsl);
}





void color_jet(float index, float *_r, float *_g, float *_b)
{
	const float ri[5] = {0.f, 0.35f, 0.66f, 0.89f, 1.f};
	const float rv[5] = {0.f, 0.f, 1.f, 1.f, 0.5f};
	const float gi[6] = {0.f, 0.125f, 0.375f, 0.64f, 0.91f, 1.f};
	const float gv[6] = {0.f, 0.f, 1.f, 1.f, 0.f, 0.f};
	const float bi[5] = {0.f, 0.11f, 0.34f, 0.65f, 1.f};
	const float bv[5] = {0.5f, 1.f, 1.f, 0.f, 0.f};

	// Clamp so index==1.0 (or out of range) can't run the search loops past the
	// end of the 5-element ri/rv/bi/bv tables (green's tables have 6 entries).
	if (index < 0.f) index = 0.f;
	if (index > 1.f) index = 1.f;

	float r, g, b;
	int j;

	// red
	for (j=1; j<5; j++) if (ri[j] > index) break;
	if (j > 4) j = 4;
	r = ((rv[j]-rv[j-1])*index+rv[j-1]*ri[j]-rv[j]*ri[j-1])/(ri[j]-ri[j-1]);

	// green
	for (j=1; j<5; j++) if (gi[j] > index) break;
	g = ((gv[j]-gv[j-1])*index+gv[j-1]*gi[j]-gv[j]*gi[j-1])/(gi[j]-gi[j-1]);

	// blue
	for (j=1; j<5; j++) if (bi[j] > index) break;
	if (j > 4) j = 4;
	b = ((bv[j]-bv[j-1])*index+bv[j-1]*bi[j]-bv[j]*bi[j-1])/(bi[j]-bi[j-1]);

	*_r = r;
	*_g = g;
	*_b = b;
}

void color_jet_int (float index, int *_r, int *_g, int *_b)
{
	float fr, fg, fb;
	color_jet (index, &fr, &fg, &fb);

	*_r = (int)(255.*fr);
	*_g = (int)(255.*fg);
	*_b = (int)(255.*fb);
}

void color_coolwarm(float index, float *_r, float *_g, float *_b)
{
	// Moreland 2009 diverging map, interpolated in RGB through the published
	// endpoints: cool blue (59,76,192) -> light grey (221,221,221) -> warm red
	// (180,4,38). Perceptually ordered and far less misleading than jet.
	if (index < 0.f) index = 0.f;
	if (index > 1.f) index = 1.f;

	const float coolR = 0.2314f, coolG = 0.2980f, coolB = 0.7529f;
	const float midR  = 0.8667f, midG  = 0.8667f, midB  = 0.8667f;
	const float warmR = 0.7059f, warmG = 0.0157f, warmB = 0.1490f;

	float r, g, b;
	if (index < 0.5f)
	{
		const float t = index / 0.5f;
		r = coolR + t * (midR - coolR);
		g = coolG + t * (midG - coolG);
		b = coolB + t * (midB - coolB);
	}
	else
	{
		const float t = (index - 0.5f) / 0.5f;
		r = midR + t * (warmR - midR);
		g = midG + t * (warmG - midG);
		b = midB + t * (warmB - midB);
	}

	*_r = r;
	*_g = g;
	*_b = b;
}
