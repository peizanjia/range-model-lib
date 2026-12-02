#include <cmath>
#include <tuple>
#include <rbl_error.h>

#include "rml_structural_static_continuation_setup.h"

void RStructuralStaticContinuationSetup::validate() const
{
    if (!std::isfinite(displacementScaleM) || displacementScaleM <= 0.0
        || !std::isfinite(arcIncrement) || arcIncrement <= 0.0
        || !std::isfinite(normalizedTolerance) || normalizedTolerance <= 0.0 || normalizedTolerance >= 1.0
        || acceptedIncrements < 1 || acceptedIncrements > 10000
        || maximumCorrections < 1 || maximumCorrections > 1000)
        throw RError(RError::Type::InvalidInput,R_ERROR_REF,"Invalid structural static continuation settings.");
}

bool RStructuralStaticContinuationSetup::operator==(const RStructuralStaticContinuationSetup &other) const
{
    return std::tie(enabled,displacementScaleM,arcIncrement,normalizedTolerance,acceptedIncrements,maximumCorrections)
        == std::tie(other.enabled,other.displacementScaleM,other.arcIncrement,other.normalizedTolerance,other.acceptedIncrements,other.maximumCorrections);
}

bool RStructuralStaticContinuationSetup::operator!=(const RStructuralStaticContinuationSetup &other) const
{
    return !(*this == other);
}
