# Changelog

All notable changes to **Overtune 3 (ot3)** will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

---

## [3.5.0] - 2026-12-22

Supported platforms: Windows 10 (64-bit, version 1809 or later) and Windows 11, x64.

### Added
- **N-Point Moving Average FIR Design**: Added uniform moving-average FIR filters (2-point to 256-point, defaulting to 2-point $y[n] = \frac{1}{2}(x[n] + x[n-1])$) under **FIR > FIR Method**, plus a `moving_avg_2pt` preset.
- **Linear-Phase FIR Types I–IV**: Added canonical Type I, Type II, Type III, and Type IV linear-phase FIR examples under **FIR > FIR Method** with difference equations, impulse responses, and exact group delays.
- **Impulse Symmetry Classification**: Added live `Symmetric (Type I/II)`, `Antisymmetric (Type III/IV)`, and `Asymmetric` badges to the Impulse plot and Design summary card.

### Fixed & Improved
- **Flat Group Delay at Spectral Nulls**: Linear-phase FIR filters now evaluate their exact constant $(N-1)/2$ group delay at transmission zeros instead of spiking from off-unit-circle regularization.
- **Antisymmetric FIR Verification**: Updated `FilterAnalysis::verify` and `FilterMathTests` to verify both symmetric and antisymmetric linear-phase FIR designs.

---

## [3.4.0] - 2026-10-28

Supported platforms: Windows 10 (64-bit, version 1809 or later) and Windows 11, x64.

### Added
- **Multi-Format CSV Dataset Ingestion**: Robust support for CSV, TSV, TXT, and DAT files with automatic delimiter detection (comma, semicolon, tab, pipe, space) and European decimal comma support (`0,5`).
- **Dedicated CSV Dataset Inspector**: Clean dataset preview modal with first-20-rows preview table, column statistics (Min, Max, Peak-to-Peak $V_{pp}$, Mean, RMS), and live re-parsing with delimiter and header overrides.
- **Physical Sampling Rate Ingestion & Sync**: Automatic detection of timebase columns with sampling rate ($f_s$) and signal duration calculation. One-click button to synchronize the DSP filter's sampling rate to real-world CSV measurements.
- **Multi-Channel In-Memory Caching**: Quick channel selector combo in the Simulation toolbar allows instantaneous switching between data streams without re-reading the file from disk.

### Improved
- **Streamlined Simulation Studio**: Clean, uncluttered toolbar and status bar matching the studio theme, with unblocked signal preset switching and drag-and-drop file ingestion.
- **Fail-Safe DSP Pipeline**: In-memory column caching and non-destructive error handling protect active filter state during data import.

---

## [3.3.0] - 2026-10-26

Supported platforms: Windows 10 (64-bit, version 1809 or later) and Windows 11, x64.

### Added
- **FIR filter design**: linear-phase windowed-sinc low-pass, high-pass, band-pass and band-stop filters, order 1–256, with 16 windows (Rectangular, Hann, Hamming, Blackman, Kaiser, Bartlett, Bartlett-Hann, Blackman-Harris, Nuttall, Blackman-Nuttall, Flat Top, Gaussian, Tukey, Lanczos, Cosine, Dolph-Chebyshev), validated against SciPy.
- **IIR | FIR structure selector** on the Design page, with a separate IIR family list, per-family and per-window hints, and each structure remembering its own order.
- Design page captions explain what the cutoff means for the current family (−3 dB, passband edge, stopband edge or −6 dB for FIR) and show FIR tap count and delay.
- **Discard** button for pending Design page edits; Filter Inspector shows the structure and biquad section count.
- MATLAB/Octave, Rust, WebAudio JavaScript and CSV code exporters for IIR and FIR designs.

### Fixed
- Bessel filters of order 3 and above used inaccurate prototype poles (off by up to 0.12 at order 10); the table now matches SciPy to about 1e-12.
- Low-pass and high-pass designs with a cutoff above the hidden second cutoff (2 kHz by default) failed to design, including the 10 kHz high-pass preset; Verify Design could also raise an unhandled error.
- Exported Python `process_zi` started from a non-zero state, so chunked streaming output differed from `process()`.
- Applying Design page edits or application presets no longer runs half-updated intermediate designs that could show false errors.
- Stability and maximum pole radius in the Filter Inspector and pole-zero plot now refresh with each design.
- File dialogs on Windows, WAV/CSV import edge cases, exporter headers and several settings that had no effect.

### Improved
- **Smoother plots**: live edits redesign on a background thread at up to one update per frame, so the curve follows a dragged cutoff instead of freezing; results reach the plots as packed buffers (about 40× less per-plot overhead), hidden plots skip work until shown, cutoff handles redraw on their own layer, and curves are decimated per pixel column without losing peaks or nulls.
- FIR response and group-delay analysis is about 7× faster, and 256-tap FIR design about 75× faster.

## [3.2.5] - 2026-10-02

### Fixed
- Corrected filter specification normalization and strengthened numerical verification across supported families and topologies.
- Improved frequency, phase, group-delay, pole-zero, and impulse-response analysis around critical poles and zeros.
- Synchronized Windows application and installer version metadata.

## [3.2.4] - 2026-10-02

### Fixed
- Windows setup now installs the executable and deployed Qt runtime in the paths used by shortcuts and the installer launcher.
- Installer and update status now reports file-copy and system-integration failures instead of claiming success.
- Installer, updater, and What's New windows follow the app's selected appearance and use the bundled banner.
- Windows Installed Apps and app version labels use the release version.

### Improved
- Windows setup opens the installed app from its finish page and keeps custom install-directory support.
- Installer/update copy and plot-label spacing have been refined.

## [3.2.3] - 2026-10-02

### Added
- **Native Installation Directory Browser**:
  - Setup wizard and installer allow browsing and selecting custom installation targets via native system folder picker.
- **Solid Black Plot Badges & Zero Number Overlap**:
  - All axis labels (`FrequencyPlot`, `PoleZeroPlot`, `ImpulseStepPlot`, `SignalPlot`) feature solid black (`#000000`) squircle backgrounds with clear margins preventing any overlap with grid tick numbers.
- **Complete Authentic Codicon Mapping**:
  - Integrated full 461-glyph Codicon icon font dictionary, eliminating all missing glyph fallbacks across Settings, Updater, and Navigation.
- **Adaptive Dark / Light Theming**:
  - Standalone modals and installers dynamically adapt backgrounds, surfaces, and borders to the application's dark/light settings.
- **Clean Apple-Grade UI Polish**:
  - Version transition display (`v3.2.2 → v3.2.3`), dynamic button width auto-scaling, and clean minimal copywriting.

---

## [3.2.2] - 2026-10-02

### Added
- **Solid Squircle Plot Axis Badges**:
  - Implemented solid squircle badge containers (`#12151E` in dark mode, `#FFFFFF` in light mode, with `radius: 6`, 1px borders, and balanced padding) behind all primary and secondary axis labels across the DSP workstation:
    - **Frequency Plot**: Rotated Y-axis badge and bottom X-axis badge.
    - **Pole-Zero Plot**: Solid squircle badges for $\text{Re}\{z\}$, $\text{Im}\{z\}$, and the $|z| = 1.0$ unit circle indicator, preventing line intersections and occlusions.
    - **Impulse & Step Response Plot**: Crisp squircle badges for $h[n]/s[n]$ and discrete time sample index $n$.
    - **Live Signal Simulation Plot**: Dedicated squircle badges for signal amplitudes $x[n], y[n]$ and sample index $n$.
- **LaTeX-Compiled Mathematical Typography**:
  - Embedded high-DPI transparent LaTeX formula renderings with solid, medium mathematical typography for $|H(e^{j\omega})|$ (Magnitude in dB and Linear $|H(e^{j\omega})|$), $\angle H(e^{j\omega})$ (Phase), $\tau_g(\omega)$ (Group Delay), $f\text{ [Hz]}$, $\omega\text{ [rad/sample]}$, $\text{Re}\{z\}$, $\text{Im}\{z\}$, $|z| = 1.0$, $h[n]$, $s[n]$, and $x[n], y[n]$.
  - Combined with clean medium typography in unified QML badges for maximum readability and scientific publication elegance.

---

## [3.2.1] - 2026-10-02

### Added
- **One-Click Native Executable Installer (`ot3-installer.exe`)**:
  - Running `ot3-installer.exe` (or `ot3.exe --install`) automatically launches the integrated GUI installation wizard.
  - Fully customizable installation parameters: user-selected target directory, optional Desktop shortcut, and optional Start Menu shortcut.
  - Bundled directly inside distribution packages with zero external dependencies (no third-party setup prerequisites).
- **In-App Full System Uninstallation**:
  - Direct uninstallation button embedded in both the **Settings** page (*System Integration & Uninstall*) and the **Installer & Updater** modal.
  - Performs surgical cleanup: removes Windows Desktop `.lnk` shortcuts, Start Menu folder and shortcut, removes `HKCU\Software\Microsoft\Windows\CurrentVersion\Uninstall\Overtune3` registry registration, and safely triggers a self-deleting deferred cleanup script (`ot3_cleaner.bat`) followed by graceful application shutdown.
- **Symmetric Squircle Application Icon Suite**:
  - Master $1024 \times 1024$ continuous-curvature squircle icon with 4-fold rotational symmetry and centered DSP constellation core.
  - Multi-resolution Windows icon (`.ico`) containing all 7 standard mipmap sizes: 16x16, 24x24, 32x32, 48x48, 64x64, 128x128, and 256x256 RGBA.
  - Synchronized across application resources (`app/icons/logo.png`, `app/icons/logo.ico`, `assets/logo.png`, `assets/logo.ico`, and `resources.qrc`).

### Fixed
- **Sidebar & Configuration Panel Overflow UI**:
  - Eliminated the stark white unstyled Windows default scrollbar track in Qt Quick Controls. Replaced with a sleek 6px translucent OLED dark-themed rounded scrollbar (`radius: 3`, accent highlight on interaction).
  - Raised sidebar panel minimum width to 280px (`Math.min(360, Math.max(280, width * 0.28))`) with 14px lateral margin padding (`width: configFlick.width - 28`), preventing control elements and sliders from clipping against the scrollbar.
  - Added text elision (`Text.ElideLeft` / `Text.ElideRight`) and max-width boundaries to `FlatRow` items in the **Filter Inspector**, preventing long labels (e.g., "Butterworth", center frequencies, bandwidths) from clipping or breaking row layout.
  - Removed double squircle border wrappers around sidebar logo presentation.
- **Taskbar & Titlebar Icon Display**:
  - Corrected Windows AppUserModelID initialization to `"Overtune.FilterDesigner.3.2.1"` to ensure proper taskbar grouping and crisp icon rendering on Windows 10 and Windows 11.
- **Documentation**:
  - Updated LaTeX `installation_guide.tex` and recompiled `Installation_Guide.pdf` to reflect v3.2.1 deployment options and uninstallation workflows.
  - Updated `README_WINDOWS.txt` with clear step-by-step instructions for `ot3-installer.exe`, portable execution, and uninstallation.

---

## [3.2.0] - 2026-10-01

### Added
- **Stage 2 Verification Suite**:
  - Dedicated compliance verifier modal evaluating mathematical filter integrity, pole-zero stability margins, passband ripple, and stopband attenuation against sub-millidecibel tolerances.
- **What's New Modal Window**:
  - Interactive OLED modal highlighting recent DSP features, SIMD acceleration upgrades, and UI refinements.
- **Windows Shareware & Deployment Infrastructure**:
  - Full portable bundle structure with `ot3.bat`, `run.bat`, and `shareware/windows/install_windows.ps1`.
  - Windows registry registration for system *Installed Apps* list.
  - Compiled LaTeX PDF installation manual.

### Changed
- Refactored build scripts (`build.bat`, `package_windows.bat`) to support automated Qt runtime deployment via `windeployqt`.

---

## [3.1.0] - 2026-09-15

### Added
- Real-time interactive audio sweep generator and live DSP filter listening lab.
- Pole-Zero interactive plot with pole frequency mapping and stability indicators.
- High-precision export formats: C++ header (`BiquadCoefficients.h`), MATLAB / Octave script, Python NumPy/SciPy script, and raw JSON filter graph.

### Changed
- Switched biquad cascade calculation to AVX2/SSE4 SIMD vectorization.

---

## [3.0.0] - 2026-08-01

### Added
- Initial release of Overtune 3 Digital Filter Designer.
- Pure C++20 DSP synthesis engine: Butterworth, Chebyshev I & II, Elliptic, and Bessel approximations.
- QML 6 / Qt Quick OLED Dark interface with hardware-accelerated charting.
