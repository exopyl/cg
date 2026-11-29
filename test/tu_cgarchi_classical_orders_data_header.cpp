// classical_orders_data.h inclus seul, en premier : il se suffit a lui-meme et
// n'apporte pas classical_orders.h.
#include <cgarchi/classical_orders_data.h>

#include <type_traits>

namespace cgarchi
{
namespace classical
{
// Entre en conflit avec struct OrderData (classical_orders.h) si cet en-tete
// est apporte par classical_orders_data.h : la compilation echoue.
using OrderData = int;
} // namespace classical
} // namespace cgarchi

#include <gtest/gtest.h>

TEST (TEST_cgarchi_classical_orders_data_header, the_default_source_is_vignole_without_the_orders_header)
{
	static_assert (std::is_same<cgarchi::classical::OrderData, int>::value, "classical_orders.h ne doit pas etre inclus");
	EXPECT_EQ (cgarchi::ClassicalOrdersJson ().data (), cgarchi::VignoleOrdersJson ().data ());
	EXPECT_EQ (cgarchi::ClassicalOrdersJson (cgarchi::classical::OrderSource {}).data (), cgarchi::VignoleOrdersJson ().data ());
	EXPECT_EQ (cgarchi::ClassicalOrdersJson (static_cast<cgarchi::classical::OrderSource> (2)).data (),
	           cgarchi::SerlioOrdersJson ().data ());
}
