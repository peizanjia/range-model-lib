#ifndef RML_DISPLAY_RANGE_H
#define RML_DISPLAY_RANGE_H

#include <algorithm>
#include <cmath>

namespace RDisplayRange
{
inline double normalize(double value, double minimum, double maximum)
{
    const double span = maximum-minimum;
    if (!std::isfinite(value) || !std::isfinite(span) || span <= 0.0)
    {
        return 0.5;
    }
    return std::clamp((value-minimum)/span,0.0,1.0);
}
}

#endif // RML_DISPLAY_RANGE_H
