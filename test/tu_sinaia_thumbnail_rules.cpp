//
// Règles des vignettes de sinaia (sinaia/ThumbnailRules.h, sans wxWidgets).
//
#include <gtest/gtest.h>

#include "../sinaia/ThumbnailRules.h"

using sinaia::FileStamp;
using sinaia::WriteGate;

TEST (SinaiaThumbnailRules, OldFileIsReadyAtOnce)
{
	WriteGate gate;
	EXPECT_EQ (gate.Observe ({ 10, 1000 }, false, 100000), 0);
}

TEST (SinaiaThumbnailRules, OpenForWritingIsNeverReady)
{
	WriteGate gate;
	EXPECT_EQ (gate.Observe ({ 10, 1000 }, true, 100000), 1000);
	EXPECT_EQ (gate.Observe ({ 10, 1000 }, true, 101000), 2000);
	EXPECT_EQ (gate.Observe ({ 10, 1000 }, true, 103000), 4000);
	EXPECT_EQ (gate.Observe ({ 10, 1000 }, true, 107000), 10000);
	EXPECT_EQ (gate.Observe ({ 10, 1000 }, true, 117000), 10000);
	EXPECT_EQ (gate.Observe ({ 10, 1000 }, false, 127000), 0);
}

TEST (SinaiaThumbnailRules, RecentFileNeedsTwoAgreeingObservations)
{
	WriteGate gate;
	EXPECT_GT (gate.Observe ({ 10, 100000 }, false, 100100), 0);
	EXPECT_GT (gate.Observe ({ 10, 100000 }, false, 100600), 0);   // trop rapproche
	EXPECT_EQ (gate.Observe ({ 10, 100000 }, false, 101100), 0);
}

TEST (SinaiaThumbnailRules, GrowingFileWaits)
{
	WriteGate gate;
	EXPECT_GT (gate.Observe ({ 10, 100000 }, false, 100100), 0);
	EXPECT_GT (gate.Observe ({ 20, 101000 }, false, 101100), 0);
	EXPECT_GT (gate.Observe ({ 30, 103000 }, false, 103100), 0);
	EXPECT_EQ (gate.Observe ({ 30, 103000 }, false, 107100), 0);
}

// Une longue attente pendant l'écriture ne doit pas retarder la suite.
TEST (SinaiaThumbnailRules, DelayIsShortOnceClosed)
{
	WriteGate gate;
	for (const std::int64_t t : { 100000, 101000, 103000, 107000 })
		gate.Observe ({ 10, t }, true, t);
	EXPECT_EQ (gate.Observe ({ 20, 117000 }, false, 117100), 1000);
	EXPECT_EQ (gate.Observe ({ 20, 117000 }, false, 118100), 0);
}

TEST (SinaiaThumbnailRules, FutureDateFallsBackToStability)
{
	WriteGate gate;
	EXPECT_GT (gate.Observe ({ 10, 900000 }, false, 100000), 0);
	EXPECT_EQ (gate.Observe ({ 10, 900000 }, false, 101000), 0);
}

TEST (SinaiaThumbnailRules, KeyDependsOnEveryInput)
{
	const std::string k = sinaia::ThumbnailKey ("c:/a.obj", { { 1, 2 }, { 3, 4 } });
	EXPECT_EQ (k.size (), 32u);
	EXPECT_EQ (k, sinaia::ThumbnailKey ("c:/a.obj", { { 1, 2 }, { 3, 4 } }));
	EXPECT_NE (k, sinaia::ThumbnailKey ("c:/b.obj", { { 1, 2 }, { 3, 4 } }));
	EXPECT_NE (k, sinaia::ThumbnailKey ("c:/a.obj", { { 1, 5 }, { 3, 4 } }));
	EXPECT_NE (k, sinaia::ThumbnailKey ("c:/a.obj", { { 1, 2 }, { 3, 5 } }));
	EXPECT_NE (k, sinaia::ThumbnailKey ("c:/a.obj", { { 1, 2 } }));
}

TEST (SinaiaThumbnailRules, SlowFormatsAndBigFilesAreOnDemand)
{
	EXPECT_TRUE  (sinaia::IsAutomaticThumbnail ("STL", 1000));
	EXPECT_FALSE (sinaia::IsAutomaticThumbnail ("stl", sinaia::kThumbnailAutoMaxBytes + 1));
	for (const char* ext : { "step", "STP", "iges", "igs", "scad" })
		EXPECT_FALSE (sinaia::IsAutomaticThumbnail (ext, 1000)) << ext;
}

TEST (SinaiaThumbnailRules, Companions)
{
	EXPECT_EQ (sinaia::CompanionExtension ("OBJ"), "mtl");
	EXPECT_EQ (sinaia::CompanionExtension ("gltf"), "bin");
	EXPECT_EQ (sinaia::CompanionExtension ("stl"), "");
}
