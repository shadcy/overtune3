#pragma once
#include <cstdint>
#include <string>

namespace dsp {

enum class FilterType {
    LowPass,
    HighPass,
    BandPass,
    BandStop
};

enum class FilterResponse {
    Butterworth,
    ChebyshevI,
    ChebyshevII,
    Elliptic,
    Bessel,
    FIR          // Linear-phase FIR (windowed-sinc, moving average, or Type I-IV examples)
};

// FIR design mode (used when response == FilterResponse::FIR).
enum class FirMode {
    WindowedSinc,
    MovingAverage, // Uniform N-point moving average (N = order + 1)
    TypeI,         // Symmetric, odd length N=3:   y[n] = 0.5*(x[n] + x[n-2])
    TypeII,        // Symmetric, even length N=2:  y[n] = 0.5*(x[n] + x[n-1])
    TypeIII,       // Antisymmetric, odd length N=3:  y[n] = 0.5*(x[n] - x[n-2])
    TypeIV         // Antisymmetric, even length N=2: y[n] = 0.5*(x[n] - x[n-1])
};

// FIR window functions. Values are persisted in presets, so only append.
enum class FirWindow {
    Rectangular,
    Hann,
    Hamming,
    Blackman,
    Kaiser,          // beta derived from stopbandDb
    Bartlett,        // triangular
    BartlettHann,
    BlackmanHarris,
    Nuttall,
    BlackmanNuttall,
    FlatTop,
    Gaussian,        // sigma = firWindowParam (fraction of half-length)
    Tukey,           // alpha = firWindowParam (0 = rectangular, 1 = Hann)
    Lanczos,
    Cosine,
    DolphChebyshev   // equal sidelobes at -stopbandDb
};

struct FilterSpec {
    FilterType     type     = FilterType::LowPass;
    FilterResponse response = FilterResponse::Butterworth;
    int            order    = 4;
    double         sampleRate = 48000.0;   // Hz
    double         cutoffFreq = 1000.0;    // Hz  (LPF / HPF)
    double         cutoffFreq2 = 2000.0;   // Hz  (BPF / BSF upper)
    double         rippleDb  = 1.0;        // Chebyshev / Elliptic passband ripple
    double         stopbandDb = 60.0;      // Elliptic stopband attenuation / Kaiser FIR target
    FirWindow      firWindow = FirWindow::Hamming; // FIR window function
    double         firWindowParam = 0.5;    // Gaussian sigma / Tukey alpha
    FirMode        firMode = FirMode::WindowedSinc;

    [[nodiscard]] std::string typeName()     const noexcept;
    [[nodiscard]] std::string responseName() const noexcept;
    [[nodiscard]] std::string windowName()   const noexcept;
    [[nodiscard]] std::string windowLabel()  const;             // name plus its parameter
    [[nodiscard]] double      kaiserBeta()   const noexcept;    // from stopbandDb
    [[nodiscard]] bool        windowUsesParam() const noexcept; // Gaussian / Tukey
    [[nodiscard]] bool        windowUsesAtten() const noexcept; // Kaiser / Dolph-Chebyshev
    [[nodiscard]] bool        isFir()        const noexcept { return response == FilterResponse::FIR; }
    [[nodiscard]] bool        isMovingAverage() const noexcept { return isFir() && firMode == FirMode::MovingAverage; }
    [[nodiscard]] bool        isWindowedSinc()  const noexcept { return isFir() && firMode == FirMode::WindowedSinc; }
};

} // namespace dsp
