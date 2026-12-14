
/**
 * @file StaLta.h
 * @brief Independent STA/LTA seismic event detection interface.
 *
 * @author İsmail Caner Naz
 * @email ismailcanernaz@aol.com
 * @version 2.1.1
 * @date 2026
 *
 * @copyright Copyright (c) 2026 İsmail Caner Naz
 * @license MIT
 *
 * This library provides a platform-independent STA/LTA detector.
 * It uses fixed-size buffers and performs no dynamic allocation.
 */

#ifndef STA_LTA_H
#define STA_LTA_H

#include <stddef.h>
#include "WindowBuffer.h"

/**
 * @class StaLtaDetector
 * @brief Detects seismic events using the Short-Term Average /
 *        Long-Term Average (STA/LTA) method.
 *
 * Each push() call processes one acceleration sample.
 * Time is supplied externally, allowing operation without
 * platform-specific clock dependencies.
 */
class StaLtaDetector {
public:

    static constexpr float DEFAULT_HPF_ALPHA = 0.9f;
    static constexpr float DEFAULT_TRIGGER_RATIO = 2.4f;
    static constexpr float DEFAULT_NOISE_FLOOR = 0.04f;
    static constexpr float DEFAULT_LTA_FLOOR = 0.01f;

    static constexpr size_t STA_WINDOW = 100;
    static constexpr size_t LTA_WINDOW = 1000;

    static constexpr unsigned long COOLDOWN_MS = 5000;
    static constexpr float INITIAL_RAW = 9.81f;

    /**
     * @brief Creates an STA/LTA detector.
     *
     * @param hpfAlpha High-pass filter coefficient.
     * @param triggerRatio STA/LTA trigger threshold.
     * @param noiseFloor Minimum signal amplitude.
     */
    explicit StaLtaDetector(
        float hpfAlpha = DEFAULT_HPF_ALPHA,
        float triggerRatio = DEFAULT_TRIGGER_RATIO,
        float noiseFloor = DEFAULT_NOISE_FLOOR
    );

    /**
     * @brief Sets the initial raw sensor reading.
     *
     * Initializes the high-pass filter reference value.
     *
     * @param initialRaw Initial acceleration sample.
     */
    void setInitialRaw(float initialRaw);

    /**
     * @brief Processes one acceleration sample.
     *
     * @param rawValue Current acceleration sample.
     * @param nowMs Current time in milliseconds.
     *
     * @return True when a new event is triggered.
     */
    bool push(float rawValue, unsigned long nowMs);

    /**
     * @brief Returns the most recently calculated STA/LTA ratio.
     */
    float lastRatio() const;

    /**
     * @brief Returns the most recently calculated STA value.
     */
    float lastSTA() const;

private:

    float hpfAlpha_;
    float triggerRatio_;
    float noiseFloor_;

    float filtered_;
    float prevRaw_;

    float staStorage_[STA_WINDOW];
    float ltaStorage_[LTA_WINDOW];

    WindowBuffer staBuffer_;
    WindowBuffer ltaBuffer_;

    bool inAlarm_;
    unsigned long alarmStartMs_;

    float sta_;
    float ratio_;
};

/**
 * @brief Compatibility alias for existing SeismicDetector projects.
 */
typedef StaLtaDetector SeismicDetector;

#endif // STA_LTA_H

