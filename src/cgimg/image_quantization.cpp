#include <cstring>
#include <limits.h>
#include <stdlib.h>
#include <map>
#include <vector>

#include <cgmath/TVector3.h>

#include "image.h"
#include "image_quantization.h"

#include "image_quantization_heckbert.h"
#include "image_quantization_wu.h"

//#include "octree.h"

//
// quantization
//
#define RGB(r,g,b) (unsigned short)(((b)&~7)<<7)|(((g)&~7)<<2)|((r)>>3)

// Color Image Quantization for Frame Buffer Display
// Paul S. Heckbert
// SIGGRAPH '82, July 1982, pp. 297-307
// BORNES DE LA PALETTE, communes aux deux algorithmes.
//
// Les deux indexent des tables DIMENSIONNEES A 256 -- `list[MAXCOLORS]` en
// statique chez Heckbert, `cube[MAXCOLOR]` et `vv[MAXCOLOR]` sur la PILE chez Wu
// -- et aucun ne validait `ncolors`. Un appelant demandant 300 couleurs
// ecrasait donc la pile de l'appelant, et rien dans l'API ne l'en dissuadait.
//
// Le plancher vaut 2 : une palette a une couleur n'a pas de sens pour un
// algorithme de coupe, et zero ou negatif faisait boucler dans le vide.
static const int kMinPaletteColors = 2;
static const int kMaxPaletteColors = 256;

static int ClampPaletteSize (int ncolors)
{
	if (ncolors < kMinPaletteColors) return kMinPaletteColors;
	if (ncolors > kMaxPaletteColors) return kMaxPaletteColors;
	return ncolors;
}

int ImgQuantize::heckbert (Img& img, int ncolors)
{
	ncolors = ClampPaletteSize (ncolors);

	// 32768 * (2 + 3) bytes = 160 KB: allocate on the heap, not the stack
	// (a stack array this large can overflow worker-thread / deep-call stacks).
	unsigned short*   Hist   = new unsigned short[32768];
	unsigned char (*ColMap)[3] = new unsigned char[32768][3];

	memset (Hist, 0, 32768*sizeof(unsigned short));
	unsigned char r, g, b, a;
	for (unsigned int j=0; j<img.m_iHeight; j++)
		for (unsigned int i=0; i<img.m_iWidth; i++)
		{
			img.get_pixel (i, j, &r, &g, &b, &a);
			Hist[RGB(r,g,b)]++;
		}

	unsigned short res = MedianCut(Hist, ColMap, ncolors);

	for (unsigned int j=0; j<img.m_iHeight; j++)
		for (unsigned int i=0; i<img.m_iWidth; i++)
		{
			img.get_pixel (i, j, &r, &g, &b, &a);
			int ci = Hist[RGB(r,g,b)];
			img.set_pixel (i, j, ColMap[ci][0], ColMap[ci][1], ColMap[ci][2], a);
		}

	delete[] Hist;
	delete[] ColMap;
	return 0;
}

//
// Raffinement de Lloyd (k-means) de la palette. Cf. le commentaire de
// declaration dans image.h pour les mesures et le pourquoi.
//
int ImgQuantize::refine (Img& img, const Img &reference, int iterations)
{
	if (reference.width() != img.m_iWidth || reference.height() != img.m_iHeight)
		return -1;
	if (img.bUsePalette || reference.uses_palette())
		return -1;   // les deux buffers doivent etre en RGBA8 (cf. data())
	if (iterations <= 0 || img.m_iWidth == 0 || img.m_iHeight == 0)
		return 0;

	const unsigned int nPixels = img.m_iWidth * img.m_iHeight;
	const unsigned char *pRef = reference.data();

	// Palette courante = couleurs distinctes de l'image quantifiee.
	std::map<unsigned int, int> index;
	std::vector<int> palR, palG, palB;
	for (unsigned int i = 0; i < nPixels; i++)
	{
		const unsigned int key = ((unsigned int)img.m_pPixels[4*i] << 16)
		                       | ((unsigned int)img.m_pPixels[4*i+1] << 8)
		                       |  (unsigned int)img.m_pPixels[4*i+2];
		if (index.emplace(key, (int)palR.size()).second)
		{
			palR.push_back(img.m_pPixels[4*i]);
			palG.push_back(img.m_pPixels[4*i+1]);
			palB.push_back(img.m_pPixels[4*i+2]);
		}
	}
	const int K = (int)palR.size();
	if (K <= 1)
		return K;   // rien a raffiner

	std::vector<int> assign(nPixels, 0);
	for (int it = 0; it < iterations; it++)
	{
		// 1) affectation au plus proche, en RGB 8 bits pleins
		for (unsigned int i = 0; i < nPixels; i++)
		{
			const int r = pRef[4*i], g = pRef[4*i+1], b = pRef[4*i+2];
			int best = 0;
			long bestD = LONG_MAX;
			for (int k = 0; k < K; k++)
			{
				const long dr = r - palR[k], dg = g - palG[k], db = b - palB[k];
				const long d = dr*dr + dg*dg + db*db;
				if (d < bestD) { bestD = d; best = k; }
			}
			assign[i] = best;
		}

		// 2) recalcul des centroides sur les valeurs de REFERENCE
		std::vector<double> sr(K, 0.), sg(K, 0.), sb(K, 0.), cnt(K, 0.);
		for (unsigned int i = 0; i < nPixels; i++)
		{
			const int k = assign[i];
			sr[k] += pRef[4*i];
			sg[k] += pRef[4*i+1];
			sb[k] += pRef[4*i+2];
			cnt[k] += 1.;
		}
		for (int k = 0; k < K; k++)
			if (cnt[k] > 0.)
			{
				palR[k] = (int)(sr[k] / cnt[k] + .5);
				palG[k] = (int)(sg[k] / cnt[k] + .5);
				palB[k] = (int)(sb[k] / cnt[k] + .5);
			}
		// Une couleur qui n'a plus aucun pixel est laissee telle quelle : elle ne
		// sera simplement plus utilisee a l'ecriture finale.
	}

	for (unsigned int i = 0; i < nPixels; i++)
	{
		const int k = assign[i];
		img.m_pPixels[4*i]   = (unsigned char)palR[k];
		img.m_pPixels[4*i+1] = (unsigned char)palG[k];
		img.m_pPixels[4*i+2] = (unsigned char)palB[k];
	}
	return K;
}

//
// http://www.ece.mcmaster.ca/~xwu/cq.c
//
int ImgQuantize::wu (Img& img, int ncolors)
{
	ncolors = ClampPaletteSize (ncolors);
	int res = MedianCut_Wu (img.m_pPixels, img.m_iWidth*img.m_iHeight, ncolors);

	return 0;
}

int ImgQuantize::kmean (Img& img, float threshold)
{
	int n = img.m_iWidth*img.m_iHeight;
	printf ("n pixels : %d\n", n);

	// convert unsigned char to float
	float *pPixels = (float*)malloc(3*n*sizeof(float));
	for (int i=0; i<n; i++)
	{
		pPixels[3*i]   = img.m_pPixels[4*i]/255.;
		pPixels[3*i+1] = img.m_pPixels[4*i+1]/255.;
		pPixels[3*i+2] = img.m_pPixels[4*i+2]/255.;
	}

	// select random colors for clusters
	srand (5);
	int nclusters = 64;
	float *pClusters = (float*)malloc(3*nclusters*sizeof(float));
	for (int i=0; i<nclusters; i++)
	{
		int ind = (int)((float)n*rand()/RAND_MAX);
		pClusters[3*i]   = pPixels[3*ind];
		pClusters[3*i+1] = pPixels[3*ind+1];
		pClusters[3*i+2] = pPixels[3*ind+2];
	}

	//
	int *pInCluster1 = (int*)malloc(n*sizeof(int));
	int *pInCluster2 = (int*)malloc(n*sizeof(int));
	memset (pInCluster1, 0, n*sizeof(int));
	memset (pInCluster2, 0, n*sizeof(int));

	float *pAccum = (float*)malloc(3*nclusters*sizeof(float));
	int *pPopulation = (int*)malloc(nclusters*sizeof(int));
	float *pClustersDistances = (float*)malloc(nclusters*sizeof(float));
	//int *pClustersIndices = (int*)malloc(nclusters*sizeof(int));

	// loop
	bool bStillMoving = true;
	int ite = 0;
	while (bStillMoving && ite < 20)//for (int ite=0; ite<10; ite++)
	{
		//printf ("Iteration %d\n", ite);

		memset (pAccum, 0, 3*nclusters*sizeof(float));
		memset (pPopulation, 0, nclusters*sizeof(int));
		memset (pClustersDistances, 0, nclusters*sizeof(float));
		for (int i=0; i<n; i++)
		{
			Vector3f c, mean;
			c.Set (pPixels[3*i], pPixels[3*i+1], pPixels[3*i+2]);
			for (int j=0; j<nclusters; j++)
			{
				mean.Set (pClusters[3*j], pClusters[3*j+1], pClusters[3*j+2]);
				pClustersDistances[j] = (c).getSquaredDistance (mean);

			}
			int ci = 0;
			for (int j=1; j<nclusters; j++)
			{
				if (pClustersDistances[ci]>pClustersDistances[j])
				{
					ci = j;
					pInCluster2[i] = j;
				}
			}
			pAccum[3*ci]   += c[0];
			pAccum[3*ci+1] += c[1];
			pAccum[3*ci+2] += c[2];
			pPopulation[ci]++;
		}

		for (int i=0; i<nclusters; i++)
		{
			if (pPopulation[i] == 0)
				continue;
			pClusters[3*i]   = pAccum[3*i]/pPopulation[i];
			pClusters[3*i+1] = pAccum[3*i+1]/pPopulation[i];
			pClusters[3*i+2] = pAccum[3*i+2]/pPopulation[i];
			//printf ("%f %f %f\n", pClusters[3*i], pClusters[3*i+1], pClusters[3*i+2]);
		}

		// still moving ?
		bStillMoving = false;
		for (int i=0; i<nclusters; i++)
		{
			if (pInCluster1[i] != pInCluster2[i])
			{
				bStillMoving = true;
				break;
			}
		}
		memcpy (pInCluster1, pInCluster2, nclusters*sizeof(int));
		ite++;
	}

	for (int i=0; i<n; i++)
	{
		Vector3f c, cnew;
		float dmin;
		c.Set (pPixels[3*i], pPixels[3*i+1], pPixels[3*i+2]);
		cnew.Set (pClusters[0], pClusters[1], pClusters[2]);
		// Distances au CARRE : seul leur ordre compte ici, et la racine ne le
		// change pas. Un sqrt par candidat et par pixel disparait.
		dmin = (c).getSquaredDistance (cnew);
		for (int j=1; j<nclusters; j++)
		{
			Vector3f cwalk;
			cwalk.Set (pClusters[3*j], pClusters[3*j+1], pClusters[3*j+2]);
			float d = (c).getSquaredDistance (cwalk);
			if (d < dmin)
			{
				dmin = d;
				cnew = cwalk;
			}
		}
		img.m_pPixels[4*i]   = (int)255.*cnew[0];
		img.m_pPixels[4*i+1] = (int)255.*cnew[1];
		img.m_pPixels[4*i+2] = (int)255.*cnew[2];
		img.m_pPixels[4*i+3] = 255;
	}


	// look for the final number of colors
	//int *pIndices = (int*)malloc(img.m_iWidth*img.m_iHeight*sizeof(int));
	unsigned char *pPalette = (unsigned char*)malloc(3*img.m_iWidth*img.m_iHeight*sizeof(unsigned char));
	int ncolors = 0;
	for (int i=0; i<3*nclusters; i++)
		pPalette[i] = (int)(255.*pClusters[i]);
	for (int i=0; i<nclusters-1; i++)
	{
		int r = pPalette[3*i];
		int g = pPalette[3*i+1];
		int b = pPalette[3*i+2];
		for (int j=i+1; j<nclusters;j++)
		{
			int r2 = pPalette[3*j];
			int g2 = pPalette[3*j+1];
			int b2 = pPalette[3*j+2];
			if (r==r2 && g==g2 && b==b2)
			{
				pPalette[3*j]   = pPalette[3*(nclusters-1)];
				pPalette[3*j+1] = pPalette[3*(nclusters-1)+1];
				pPalette[3*j+2] = pPalette[3*(nclusters-1)+2];
				nclusters--;
			}
		}
	}
	printf ("found %d colors\n", nclusters);
	//for (int i=0; i<nclusters; i++)
	//	printf ("%d %d %d\n", pPalette[3*i], pPalette[3*i+1], pPalette[3*i+2]);

	// cleaning : libère tous les buffers alloués (étaient tous fuités)
	free (pPixels);
	free (pClusters);
	free (pInCluster1);
	free (pInCluster2);
	free (pAccum);
	free (pPopulation);
	free (pClustersDistances);
	free (pPalette);

	return 0;
}
