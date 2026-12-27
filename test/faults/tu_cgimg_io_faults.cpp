#include <gtest/gtest.h>

#include <vector>

#include "../../src/cgimg/image_cel.h"
#include "thread_allocations.h"

// Un decodeur d'image sans memoire rend un echec, sans exception.
TEST (TEST_cgimg_io_faults, a_decoder_without_memory_fails_quietly)
{
	std::vector<unsigned char> cel (800 + 6 * 4, 0);
	cel[0] = 0x19;
	cel[1] = 0x91;
	cel[2] = 6;
	cel[4] = 4;
	cel[10] = 8;
	cel[12] = 24;
	unsigned int w = 0, h = 0;
	std::vector<unsigned char> rgba;
	ASSERT_TRUE (cgcel::decode (cel.data (), cel.size (), w, h, rgba));
	rgba = std::vector<unsigned char> ();
	ArmThreadAllocationFailure (1, 96);
	bool ok = true;
	EXPECT_NO_THROW (ok = cgcel::decode (cel.data (), cel.size (), w, h, rgba));
	EXPECT_TRUE (DisarmThreadAllocationFailure ());
	EXPECT_FALSE (ok);
}
