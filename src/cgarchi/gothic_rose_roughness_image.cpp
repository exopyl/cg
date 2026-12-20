#include <cgarchi/gothic_rose_roughness_image.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>

#include <cgimg/image.h>

namespace cgarchi::roughness
{

GreyImage LoadGreyImage (const std::filesystem::path &path)
{
	std::ifstream in (path, std::ios::binary);
	if (!in)
		throw std::runtime_error ("image : lecture impossible : " + path.u8string ());
	const std::vector<unsigned char> bytes ((std::istreambuf_iterator<char> (in)), std::istreambuf_iterator<char> ());
	Img img;
	if (img.load_from_memory (bytes.data (), bytes.size ()) != 0 || img.width () == 0 || img.height () == 0)
		throw std::runtime_error ("image : decodage impossible : " + path.u8string ());

	GreyImage grey;
	grey.width = static_cast<int> (img.width ());
	grey.height = static_cast<int> (img.height ());
	grey.pixels.resize (static_cast<std::size_t> (grey.width) * static_cast<std::size_t> (grey.height));
	for (int y = 0; y < grey.height; ++y)
		for (int x = 0; x < grey.width; ++x)
		{
			unsigned char r = 0, g = 0, b = 0, a = 0;
			img.get_pixel (static_cast<unsigned> (x), static_cast<unsigned> (y), &r, &g, &b, &a);
			grey.pixels[static_cast<std::size_t> (y) * static_cast<std::size_t> (grey.width) + static_cast<std::size_t> (x)] =
			    static_cast<std::uint8_t> ((19595u * r + 38470u * g + 7471u * b + 0x8000u) >> 16);
		}
	return grey;
}

GreyImage CropGrey (const GreyImage &image, int x0, int y0, int x1, int y1)
{
	if (!(0 <= x0 && x0 < x1 && x1 <= image.width && 0 <= y0 && y0 < y1 && y1 <= image.height))
		throw std::invalid_argument ("image : recadrage vide ou hors de l'image");
	GreyImage crop;
	crop.width = x1 - x0;
	crop.height = y1 - y0;
	crop.pixels.reserve (static_cast<std::size_t> (crop.width) * static_cast<std::size_t> (crop.height));
	for (int y = y0; y < y1; ++y)
		for (int x = x0; x < x1; ++x)
			crop.pixels.push_back (image.At (x, y));
	return crop;
}

Bitmap BitmapFromGrey (const GreyImage &image, int width, int threshold)
{
	if (width <= 0)
		throw std::invalid_argument ("image : largeur nulle");
	const auto dark = [&] (int x, int y) { return static_cast<int> (image.At (x, y)) < threshold; };
	int bx0 = image.width, by0 = image.height, bx1 = -1, by1 = -1;
	for (int y = 0; y < image.height; ++y)
		for (int x = 0; x < image.width; ++x)
			if (dark (x, y))
			{
				bx0 = std::min (bx0, x);
				by0 = std::min (by0, y);
				bx1 = std::max (bx1, x);
				by1 = std::max (by1, y);
			}
	if (bx1 < 0)
		throw std::invalid_argument ("image : aucun pixel sombre");
	const int tw = bx1 - bx0 + 1, th = by1 - by0 + 1;
	// std::nearbyint dans le mode d'arrondi par defaut : au plus proche, au pair sur un ,5.
	const int height = std::max (1, static_cast<int> (std::nearbyint (static_cast<double> (th) * width / tw)));

	Bitmap bitmap (width, height);
	const double sx = static_cast<double> (tw) / width, sy = static_cast<double> (th) / height;
	for (int y = 0; y < height; ++y)
	{
		const int iy = std::min (th - 1, static_cast<int> ((y + 0.5) * sy));
		for (int x = 0; x < width; ++x)
		{
			const int ix = std::min (tw - 1, static_cast<int> ((x + 0.5) * sx));
			if (dark (bx0 + ix, by0 + iy))
				bitmap.Set (x, y);
		}
	}
	return bitmap;
}

} // namespace cgarchi::roughness
