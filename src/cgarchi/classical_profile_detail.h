#pragma once

#include <optional>
#include <string_view>
#include <vector>

#include <cgarchi/classical_profile.h>

namespace cgarchi
{
namespace classical
{
namespace detail
{

class ProfileAssembler
{
public:
	ProfileAssembler (ColumnProfile &profile, const ColumnOptions &options, std::optional<double> ionicBand,
	                  const std::vector<BandOverride> *overrides = nullptr);
	double Y () const;
	void Push (double y, const Ring &ring, int member);
	void AppendMember (const Block &block, const Member &member);
	void AppendBlock (const Block &block, bool outsideModule);
	void SetY (double y);

private:
	ColumnProfile &m_p;
	const ColumnOptions &m_o;
	std::optional<double> m_ionicBand;
	const std::vector<BandOverride> *m_overrides = nullptr;
	double m_y = 0.0;
};

const Block &RequireBlock (const OrderData &order, std::string_view key);
std::optional<double> IonicBandOf (const OrderData &order, const ColumnOptions &options);
void AppendShaft (ProfileAssembler &as, ColumnProfile &profile, const OrderData &order,
	              const ColumnOptions &options, double shaftFoot);
void AppendEntablature (ProfileAssembler &as, const OrderData &order, const ColumnOptions &options);
ColumnProfile BuildColumnProfileHandCoded (const OrderData &order, const ColumnOptions &options);

} // namespace detail
} // namespace classical
} // namespace cgarchi
