#include <cgmath/geometry.h>
#include <cgmath/aabox.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "octree.h"

Octree::Octree ()
{
	m_pFather = nullptr;
	for (int i=0; i<8; i++)
		m_pChildren[i] = nullptr;
	m_nPoints = 0;
	m_pPoints = nullptr;
	m_nIndices = 0;
	m_pIndices = nullptr;
	m_nTriangles = 0;
	m_pTriangles = nullptr;
}

Octree::~Octree ()
{
	for (int i=0; i<8; i++)
		if (m_pChildren[i])
			delete m_pChildren[i];
	// All three buffers are allocated with new[] (see Build*); use delete[]
	// (delete[] on nullptr is a no-op). m_pTriangles was previously leaked.
	delete[] m_pPoints;
	delete[] m_pIndices;
	delete[] m_pTriangles;
}

void Octree::GetCenter (float center[3]) const
{
	for (int i=0; i<3; i++)
		center[i] = (m_vecMin[i]+m_vecMax[i])/2.;
}

void Octree::GetMinMax (float vecMin[3], float vecMax[3]) const
{
	memcpy (vecMin, m_vecMin, 3*sizeof(float));
	memcpy (vecMax, m_vecMax, 3*sizeof(float));
}

void Octree::ComputeBounding (const float *pPoints, int nPoints, float min[3], float max[3])
{
	for (int i=0; i<3; i++)
	{
		min[i] = pPoints[i];
		max[i] = pPoints[i];
	}
	for (int i=1; i<nPoints; i++)
	{
		for (int j=0; j<3; j++)
		{
			if (pPoints[3*i+j] < min[j]) min[j] = pPoints[3*i+j];
			if (pPoints[3*i+j] > max[j]) max[j] = pPoints[3*i+j];
		}
	}
}

// basic algorithm (store positions)
int Octree::Build (const float *pPoints, int nPoints,
				   unsigned int maxPoints,
				   unsigned int maxDepth, unsigned int currentDepth)
{
	if (!pPoints)
		return -1;
	
	// compute the bounding values
	ComputeBounding (pPoints, nPoints, m_vecMin, m_vecMax);
	
	if (currentDepth >= maxDepth || nPoints <= maxPoints)
	{
		m_nPoints = nPoints;
		m_pPoints = new float[3*nPoints];
		memcpy (m_pPoints, pPoints, 3*nPoints*sizeof(float));
		return 0;
	}

	// get the center of the node
	float center[3];
	GetCenter(center);

	// distribute the points
	unsigned int childPointCounts[8];
	memset(childPointCounts, 0, 8*sizeof(unsigned int));
	int *codes = new int[nPoints];
	memset (codes, 0, nPoints*sizeof(int));
	for (int i=0; i<nPoints; i++)
    {
		// get the current point
		float x = pPoints[3*i];
		float y = pPoints[3*i+1];
		float z = pPoints[3*i+2];

        if (x > center[0]) codes[i] |= 1;
        if (y > center[1]) codes[i] |= 2;
        if (z > center[2]) codes[i] |= 4;

        childPointCounts[codes[i]]++;
    }

	// call Build for the each child
    for (int i=0; i<8; i++)
    {
		// no points for this child
        if (!childPointCounts[i])
		{
			m_pChildren[i] = nullptr;
			continue;
		}

 		// get the points for the current child
		float *_pPoints = (float*)malloc(3*childPointCounts[i]*sizeof(float));
		int k=0;
        for (int j=0; j<nPoints; j++)
        {
            if (codes[j] == i)
            {
                _pPoints[3*k]   = pPoints[3*j];
                _pPoints[3*k+1] = pPoints[3*j+1];
                _pPoints[3*k+2] = pPoints[3*j+2];
				k++;
            }
        }

        // recurse
        m_pChildren[i] = new Octree ();
		m_pChildren[i]->m_pFather = this;
        m_pChildren[i]->Build(_pPoints, childPointCounts[i], maxPoints, maxDepth, currentDepth+1);

        // cleaning
		free (_pPoints);
	}

	delete[] codes;
	return 0;
}

void Octree::ComputeBoundingWithIndices (const float *pPoints, int nPoints, unsigned int *pIndices, int nIndices, float min[3], float max[3])
{
	for (int i=0; i<3; i++)
	{
		min[i] = pPoints[3*pIndices[0]+i];
		max[i] = pPoints[3*pIndices[0]+i];
	}
	for (int i=1; i<nIndices; i++)
	{
		for (int j=0; j<3; j++)
		{
			if (pPoints[3*pIndices[i]+j] < min[j]) min[j] = pPoints[3*pIndices[i]+j];
			if (pPoints[3*pIndices[i]+j] > max[j]) max[j] = pPoints[3*pIndices[i]+j];
		}
	}
}

int Octree::BuildWithIndices (const float *pPoints, int nPoints,
								unsigned int maxPoints, unsigned int maxDepth,
								unsigned int *pIndices, int nIndices, unsigned int currentDepth)
{
	if (!pPoints)
		return -1;

	// initialization
	if (currentDepth == 0 && pIndices == nullptr)
	{
		nIndices = nPoints;
		pIndices = (unsigned int*)malloc(nIndices*sizeof(unsigned int));
		for (int i=0; i<nIndices; i++)
			pIndices[i] = i;
		// The leaves copy the indices they keep; this generated array is only
		// read, so free it once the (re-entrant) build returns.
		const int r = BuildWithIndices (pPoints, nPoints, maxPoints, maxDepth, pIndices, nIndices, currentDepth);
		free (pIndices);
		return r;
	}
	
	// compute the bounding values
	ComputeBoundingWithIndices (pPoints, nPoints, pIndices, nIndices, m_vecMin, m_vecMax);
	
	// terminal condition
	if (currentDepth >= maxDepth || nPoints <= maxPoints)
	{
		m_nIndices = nIndices;
		m_pIndices = new unsigned int[nIndices];
		memcpy (m_pIndices, pIndices, nIndices*sizeof(int));
		return 0;
	}

	// get the center of the node
	float center[3];
	GetCenter(center);

	// distribute the points
	unsigned int childPointCounts[8];
	memset(childPointCounts, 0, 8*sizeof(unsigned int));
	int *codes = new int[nPoints];
	memset (codes, 0, nPoints*sizeof(int));
	for (int i=0; i<nIndices; i++)
    {
		// get the current point
		int vi = 3*pIndices[i];
		float x = pPoints[vi];
		float y = pPoints[vi+1];
		float z = pPoints[vi+2];

		if (x > center[0]) codes[i] |= 1;
		if (y > center[1]) codes[i] |= 2;
		if (z > center[2]) codes[i] |= 4;

		childPointCounts[codes[i]]++;
    }

	// call Build for the each child
    for (int i=0; i<8; i++)
    {
		// no points for this child
		if (!childPointCounts[i])
		{
			m_pChildren[i] = nullptr;
			continue;
		}

 		// get the indices for the current child
		unsigned int *_pIndices = (unsigned int*)malloc(childPointCounts[i]*sizeof(unsigned int));
		int k=0;
        for (int j=0; j<nIndices; j++)
                if (codes[j] == i)
                        _pIndices[k++] = pIndices[j];

        // recurse
        m_pChildren[i] = new Octree ();
		m_pChildren[i]->m_pFather = this;
        m_pChildren[i]->BuildWithIndices(pPoints, nPoints, maxPoints, maxDepth, _pIndices, childPointCounts[i], currentDepth+1);

        // cleaning
		free (_pIndices);
	}

	// cleaning
	delete[] codes;

	return 0;
}

//
// Fill the octree with triangles
//
void Octree::ComputeBoundinForTriangles (const float *pPoints, int nPoints, unsigned int *pTriangles, int nTriangles, float min[3], float max[3])
{
	for (int i=0; i<3; i++)
	{
		min[i] = pPoints[3*pTriangles[0]+i];
		max[i] = pPoints[3*pTriangles[0]+i];
	}
	for (int i=1; i<3*nTriangles; i++)
	{
		for (int j=0; j<3; j++)
		{
			if (pPoints[3*pTriangles[i]+j] < min[j]) min[j] = pPoints[3*pTriangles[i]+j];
			if (pPoints[3*pTriangles[i]+j] > max[j]) max[j] = pPoints[3*pTriangles[i]+j];
		}
	}
}

int Octree::BuildForTriangles (const float *pPoints, int nPoints,
			      unsigned int maxTriangles, unsigned int maxDepth,
			      unsigned int *pTriangles, int nTriangles, unsigned int currentDepth)
{
	if (!pPoints || !pTriangles)
		return -1;
	
	// compute the bounding values
	ComputeBoundinForTriangles (pPoints, nPoints, pTriangles, nTriangles, m_vecMin, m_vecMax);
	
	if (currentDepth >= maxDepth || nTriangles <= maxTriangles)
	{
		m_nTriangles = nTriangles;
		m_pTriangles = new unsigned int[3*nTriangles];
		memcpy (m_pTriangles, pTriangles, 3*nTriangles*sizeof(unsigned int));
		return 0;
	}
	
	// get the center of the node
	float center[3];
	GetCenter(center);

	// distribute the triangles
	unsigned int childTriangleCounts[8];
	memset(childTriangleCounts, 0, 8*sizeof(unsigned int));
	int *codes = new int[nTriangles];
	memset (codes, 0, nTriangles*sizeof(int));

	// The 8 child boxes are identical for every triangle in this node -> build
	// them once, outside the loop (they depend only on the node bounds).
	AABox aabox0 (center[0], center[1], center[2]); aabox0.AddVertex (m_vecMin[0], m_vecMin[1], m_vecMin[2]);
	AABox aabox1 (center[0], center[1], center[2]); aabox1.AddVertex (m_vecMin[0], m_vecMax[1], m_vecMin[2]);
	AABox aabox2 (center[0], center[1], center[2]); aabox2.AddVertex (m_vecMax[0], m_vecMin[1], m_vecMin[2]);
	AABox aabox3 (center[0], center[1], center[2]); aabox3.AddVertex (m_vecMax[0], m_vecMax[1], m_vecMin[2]);
	AABox aabox4 (center[0], center[1], center[2]); aabox4.AddVertex (m_vecMin[0], m_vecMin[1], m_vecMax[2]);
	AABox aabox5 (center[0], center[1], center[2]); aabox5.AddVertex (m_vecMin[0], m_vecMax[1], m_vecMax[2]);
	AABox aabox6 (center[0], center[1], center[2]); aabox6.AddVertex (m_vecMax[0], m_vecMin[1], m_vecMax[2]);
	AABox aabox7 (center[0], center[1], center[2]); aabox7.AddVertex (m_vecMax[0], m_vecMax[1], m_vecMax[2]);

	// One reused Triangle. Default-constructed, it keeps m_pAABox == nullptr,
	// so filling its vertices directly (instead of Triangle::Init) avoids a
	// per-triangle heap allocation — the box tests read only m_v.
	Triangle tri;
	for (int i=0; i<nTriangles; i++)
    {
		const unsigned int a = pTriangles[3*i], b = pTriangles[3*i+1], c = pTriangles[3*i+2];
		tri.m_v[0].Set (pPoints[3*a], pPoints[3*a+1], pPoints[3*a+2]);
		tri.m_v[1].Set (pPoints[3*b], pPoints[3*b+1], pPoints[3*b+2]);
		tri.m_v[2].Set (pPoints[3*c], pPoints[3*c+1], pPoints[3*c+2]);

		if (aabox0.contains (tri) || aabox0.intersection (tri)) { codes[i] |= 1;   childTriangleCounts[0]++; }
		if (aabox1.contains (tri) || aabox1.intersection (tri)) { codes[i] |= 2;   childTriangleCounts[1]++; }
		if (aabox2.contains (tri) || aabox2.intersection (tri)) { codes[i] |= 4;   childTriangleCounts[2]++; }
		if (aabox3.contains (tri) || aabox3.intersection (tri)) { codes[i] |= 8;   childTriangleCounts[3]++; }
		if (aabox4.contains (tri) || aabox4.intersection (tri)) { codes[i] |= 16;  childTriangleCounts[4]++; }
		if (aabox5.contains (tri) || aabox5.intersection (tri)) { codes[i] |= 32;  childTriangleCounts[5]++; }
		if (aabox6.contains (tri) || aabox6.intersection (tri)) { codes[i] |= 64;  childTriangleCounts[6]++; }
		if (aabox7.contains (tri) || aabox7.intersection (tri)) { codes[i] |= 128; childTriangleCounts[7]++; }
    }

	// Anti-degeneration guard. If the split barely shrank the largest child
	// (triangles straddle the cut planes and are duplicated into nearly every
	// octant — typical on thin / anisotropic meshes), recursing would only
	// deepen the tree and multiply duplication without improving query pruning.
	// Stop here and make this node a leaf instead.
	{
		unsigned int maxChild = 0;
		for (int i = 0; i < 8; i++)
			if (childTriangleCounts[i] > maxChild) maxChild = childTriangleCounts[i];

		if (maxChild >= (unsigned int)(0.90f * (float)nTriangles))
		{
			delete[] codes;
			m_nTriangles = nTriangles;
			m_pTriangles = new unsigned int[3*nTriangles];
			memcpy (m_pTriangles, pTriangles, 3*nTriangles*sizeof(unsigned int));
			return 0;
		}
	}

	// call Build for each child
    for (int i=0; i<8; i++)
    {
		// no triangle for this child
		if (!childTriangleCounts[i])
		{
			m_pChildren[i] = nullptr;
			continue;
		}

 		// get the triangles for the current child
		unsigned int *_pTriangles = (unsigned int*)malloc(3*childTriangleCounts[i]*sizeof(unsigned int));
		int k=0;
        for (int j=0; j<nTriangles; j++)
                if (codes[j] & (1<<i))
				{
                        _pTriangles[k++] = pTriangles[3*j];
                        _pTriangles[k++] = pTriangles[3*j+1];
                        _pTriangles[k++] = pTriangles[3*j+2];
				}

        // recurse
        m_pChildren[i] = new Octree ();
		m_pChildren[i]->m_pFather = this;
        m_pChildren[i]->BuildForTriangles(pPoints, nPoints, maxTriangles, maxDepth, _pTriangles, childTriangleCounts[i], currentDepth+1);

        // cleaning
		free (_pTriangles);
	}

	delete[] codes;
	return 0;
}


void Octree::Dump (void)
{
	printf ("Stats :\n");
	printf ("number of leaves : %d\n", GetNLeaves ());
	printf ("max depth : %d\n", GetMaxDepth ());
}

int Octree::GetKNeighbours (const Vector3f &pt, float distance)
{
	if (m_nPoints)
	{
		Vector3f tmp;
		int res = 0;
		for (int i=0; i<m_nPoints; i++)
		{
			tmp.Set (m_pPoints[3*i], m_pPoints[3*i+1], m_pPoints[3*i+2]);
			if ((pt).getDistance (tmp) < distance)
				res++;
		}
		return res;
	}
	else
	{
		int neighbours = 0;
	        for (int i=0; i<8; i++)
			if (m_pChildren[i])
			{
				if (pt[0] >= m_vecMin[0]-distance &&
				    pt[0] <= m_vecMax[0]+distance &&
				    pt[1] >= m_vecMin[1]-distance &&
				    pt[1] <= m_vecMax[1]+distance &&
				    pt[2] >= m_vecMin[2]-distance &&
				    pt[2] <= m_vecMax[2]+distance)
					neighbours += m_pChildren[i]->GetKNeighbours (pt, distance);
			}
		return neighbours;
	}
}

int Octree::GetClosestPoints (const Vector3f &pt, float distance, float **pNeighbours, unsigned int *nNeighbours)
{
	if (m_nPoints)
	{
		Vector3f tmp;
		int res = 0;
		for (int i=0; i<m_nPoints; i++)
		{
			tmp.Set (m_pPoints[3*i], m_pPoints[3*i+1], m_pPoints[3*i+2]);
			if ((pt).getDistance (tmp) < distance)
			{
				// Grow the output buffer by one point. realloc(nullptr, n) acts
				// as malloc, so this handles both the first and later points;
				// the size is (*nNeighbours + 1) — the previous code allocated
				// one short (and had the malloc/realloc branches inverted),
				// overflowing the buffer on every collected point.
				*pNeighbours = (float*)realloc (*pNeighbours, 3*((*nNeighbours)+1)*sizeof(float));
				(*pNeighbours)[3*(*nNeighbours)]   = tmp[0];
				(*pNeighbours)[3*(*nNeighbours)+1] = tmp[1];
				(*pNeighbours)[3*(*nNeighbours)+2] = tmp[2];
				(*nNeighbours)++;
				res++;
			}
		}
		return res;
	}
	else
	{
		int neighbours = 0;
		for (int i=0; i<8; i++)
			if (m_pChildren[i])
			{
				if (pt[0] >= m_vecMin[0]-distance &&
					pt[0] <= m_vecMax[0]+distance &&
					pt[1] >= m_vecMin[1]-distance &&
					pt[1] <= m_vecMax[1]+distance &&
					pt[2] >= m_vecMin[2]-distance &&
					pt[2] <= m_vecMax[2]+distance)
					neighbours += m_pChildren[i]->GetClosestPoints (pt, distance, pNeighbours, nNeighbours);
			}
			return neighbours;
	}
}

int Octree::GetClosestIndicesPoints (const float *pVertices, const Vector3f &pt, float distance, unsigned int **pNeighbours, unsigned int *nNeighbours)
{
	if (m_nIndices)
	{
		Vector3f tmp;
		int res = 0;
		for (int i=0; i<m_nIndices; i++)
		{
			unsigned int vi = m_pIndices[i];
			tmp.Set (pVertices[3*vi], pVertices[3*vi+1], pVertices[3*vi+2]);
			if ((pt).getDistance (tmp) < distance)
			{
				// Grow by one index. realloc(nullptr,..) == malloc; the previous
				// code's else-branch did malloc((*nNeighbours)) — i.e. malloc(0)
				// on the first hit — then wrote index 0 out of bounds.
				*pNeighbours = (unsigned int*)realloc (*pNeighbours, ((*nNeighbours)+1)*sizeof(unsigned int));
				(*pNeighbours)[*nNeighbours] = vi;
				(*nNeighbours)++;
				res++;
			}
		}
		return res;
	}
	else
	{
		int neighbours = 0;
		for (int i=0; i<8; i++)
			if (m_pChildren[i])
			{
				if (pt[0] >= m_vecMin[0]-distance &&
					pt[0] <= m_vecMax[0]+distance &&
					pt[1] >= m_vecMin[1]-distance &&
					pt[1] <= m_vecMax[1]+distance &&
					pt[2] >= m_vecMin[2]-distance &&
					pt[2] <= m_vecMax[2]+distance)
					neighbours += m_pChildren[i]->GetClosestIndicesPoints (pVertices, pt, distance, pNeighbours, nNeighbours);
			}
			return neighbours;
	}
}

int Octree::GetSumNeighbours (const Vector3f &pt, float distance, Vector3f &accum)
{
	if (m_nPoints)
	{
		Vector3f tmp;
		int res = 0;
		for (int i=0; i<m_nPoints; i++)
		{
			tmp.Set (m_pPoints[3*i], m_pPoints[3*i+1], m_pPoints[3*i+2]);
			if ((pt).getDistance (tmp) <= distance)
			{
				accum = accum + tmp;
				res++;
			}
		}
		return res;
	}
	else
	{
		int neighbours = 0;
	        for (int i=0; i<8; i++)
			if (m_pChildren[i])
			{
				if (pt[0] >= m_vecMin[0]-distance &&
				    pt[0] <= m_vecMax[0]+distance &&
				    pt[1] >= m_vecMin[1]-distance &&
				    pt[1] <= m_vecMax[1]+distance &&
				    pt[2] >= m_vecMin[2]-distance &&
				    pt[2] <= m_vecMax[2]+distance)
					neighbours += m_pChildren[i]->GetSumNeighbours (pt, distance, accum);
			}
		return neighbours;
	}
}

int Octree::GetNLeaves (void)
{
	if (IsLeaf())
		return 1;
	else
	{
		int res = 0;
		for (int i=0; i<8; i++)
			if (m_pChildren[i])
				res += m_pChildren[i]->GetNLeaves ();
		return res;
	}
}

bool Octree::IsLeaf (void) const
{
	for (int i=0; i<8; i++)
		if (m_pChildren[i])
			return false;

	return true;
}

int Octree::GetMaxDepth (void)
{
	if (IsLeaf())
		return 0;
	else
	{
		int res = 0;
		for (int i=0; i<8; i++)
			if (m_pChildren[i])
			{
				 int tmp = 1+m_pChildren[i]->GetMaxDepth ();
				 if (res < tmp)
					 res = tmp;
			}
		return res;
	}
}

/*
//
// iterator
//
OctreeIt::OctreeIt (const Octree *pOctree)
{
	m_pOctree = pOctree;
	m_pOctreeCurrentOctree = m_pOctree;
}

OctreeIt::~OctreeIt ()
{
}

Octree* OctreeIt::First ()
{
	if (m_nIndices)
		return m_pOctree;

	for (int i=0; i<8; i++)
		if (m_pOctree->GetChildren()[i])
			return m_pOctree->GetChildren()[i])->First ();

	return nullptr;
}

Octree* OctreeIt::Next ()
{
	if (m_pCurrentNode->m_pFather)
	{
		int i=0;
		for (i=0; i<8; i++)
		{
			if (m_pChildren[i] == m_pCurrentNode)
			{
				i++;
				break;
			}
			if (i<8)
			{

				return m_pChildren[i]->First();
			}
			else

		}
	}
}

bool OctreeIt::Last ()
{
	return (m_pCurrentNode->m_pFather);
}
*/
