
/**
 * @file StaLta.cpp
 * @brief Implementation of the STA/LTA seismic event detector.
 *
 * @author İsmail Caner Naz
 * @email ismailcanernaz@aol.com
 * @version 2.1.0
 * @date 2026
 *
 * @copyright Copyright (c) 2026 İsmail Caner Naz
 * @license MIT
 *
 * This implementation uses a high-pass filter followed by
 * short-term and long-term moving average calculations.
 */

#include "StaLta.h"

/**
 * @brief Initializes the STA/LTA detector.
 *
 * @param hpfAlpha High-pass filter coefficient.
 * @param triggerRatio STA/LTA trigger threshold.
 * @param noiseFloor Minimum signal amplitude.
 */
StaLtaDetector::StaLtaDetector(
    float hpfAlpha,
    float triggerRatio,
    float noiseFloor
)
    : hpfAlpha_(hpfAlpha),
      triggerRatio_(triggerRatio),
      noiseFloor_(noiseFloor),
      filtered_(0.0f),
      prevRaw_(INITIAL_RAW),
      staBuffer_(staStorage_, STA_WINDOW),
      ltaBuffer_(ltaStorage_, LTA_WINDOW),
      inAlarm_(false),
      alarmStartMs_(0),
      sta_(0.0f),
      ratio_(0.0f) {
}

/**
 * @brief Sets the initial raw sensor reading.
 *
 * Resets the high-pass filter reference and output.
 * Existing STA/LTA window contents are not cleared.
 *
 * @param initialRaw Initial acceleration sample.
 */
void StaLtaDetector::setInitialRaw(float initialRaw) {
    prevRaw_ = initialRaw;
    filtered_ = 0.0f;
}

/**
 * @brief Processes a new acceleration sample.
 *
 * Processing stages:
 * 1. High-pass filtering.
 * 2. Absolute signal extraction.
 * 3. Noise-floor suppression.
 * 4. STA and LTA window updates.
 * 5. STA/LTA ratio calculation.
 * 6. Trigger and cooldown evaluation.
 *
 * @param rawValue Current acceleration sample.
 * @param nowMs Current time in milliseconds.
 *
 * @return True when a new event is triggered.
 */
bool StaLtaDetector::push(
    float rawValue,
    unsigned long nowMs
) {
    // First-order high-pass filter.
    filtered_ = hpfAlpha_ * (filtered_ + rawValue - prevRaw_);
    prevRaw_ = rawValue;

    // Extract absolute signal amplitude.
    float signal = (filtered_ < 0.0f)
        ? -filtered_
        : filtered_;

    // Suppress signals below the noise threshold.
    if (signal < noiseFloor_) {
        signal = 0.0f;
    }

    // Update short-term and long-term windows.
    staBuffer_.push(signal);
    ltaBuffer_.push(signal);

    // Wait until the long-term window is full.
    if (!ltaBuffer_.isFull()) {
        return false;
    }

    // Calculate moving averages.
    sta_ = staBuffer_.average();
    float lta = ltaBuffer_.average();

    // Prevent division by an excessively small LTA value.
    if (lta < DEFAULT_LTA_FLOOR) {
        lta = DEFAULT_LTA_FLOOR;
    }

    // Calculate the STA/LTA ratio.
    ratio_ = sta_ / lta;

    bool triggered = false;

    // Evaluate event trigger conditions.
    if (
        ratio_ >= triggerRatio_ &&
        sta_ > noiseFloor_ &&
        !inAlarm_
    ) {
        inAlarm_ = true;
        alarmStartMs_ = nowMs;
        triggered = true;
    }

    // Rearm the detector after the cooldown period.
    if (
        inAlarm_ &&
        (nowMs - alarmStartMs_ > COOLDOWN_MS)
    ) {
        inAlarm_ = false;
    }

    return triggered;
}

/**
 * @brief Returns the most recently calculated STA/LTA ratio.
 */
float StaLtaDetector::lastRatio() const {
    return ratio_;
}

/**
 * @brief Returns the most recently calculated STA value.
 */
float StaLtaDetector::lastSTA() const {
    return sta_;
}

