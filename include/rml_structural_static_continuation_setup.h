#ifndef RML_STRUCTURAL_STATIC_CONTINUATION_SETUP_H
#define RML_STRUCTURAL_STATIC_CONTINUATION_SETUP_H

#include <QtGlobal>

//! Model-bound configuration for a structural static continuation study.
struct RStructuralStaticContinuationSetup
{
    bool enabled = false;
    double displacementScaleM = 1.0;
    double arcIncrement = 0.02;
    double normalizedTolerance = 5e-13;
    uint acceptedIncrements = 150;
    uint maximumCorrections = 12;

    //! Throw RError::InvalidInput for invalid settings, including disabled ones.
    void validate() const;
    bool operator==(const RStructuralStaticContinuationSetup &other) const;
    bool operator!=(const RStructuralStaticContinuationSetup &other) const;
};

#endif // RML_STRUCTURAL_STATIC_CONTINUATION_SETUP_H
