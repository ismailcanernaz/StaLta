#pragma once

#include <Arduino.h>

#ifndef WEBDASHBOARD_MARKER
#define WEBDASHBOARD_MARKER
#endif

/**
 * @file HTMLFallback.h
 * @brief Generates the fallback HTML interface for the seismic monitoring system.
 *
 * @author İsmail Caner Naz
 * @email ismailcanernaz@aol.com
 * @version 2.1.1
 * @date 2026
 *
 * @copyright Copyright (c) 2026 İsmail Caner Naz
 * @license MIT
 *
 * Provides an HTML page generator using Arduino String objects.
 * The generated page displays seismic event counters, alarm values,
 * initial sensor readings and a counter reset link.
 */

/**
 * @brief Builds the HTML dashboard for the seismic monitoring system.
 *
 * @param countXString X-axis event counter.
 * @param countYString Y-axis event counter.
 * @param countZString Z-axis event counter.
 * @param alarmXString X-axis alarm value.
 * @param alarmYString Y-axis alarm value.
 * @param alarmZString Z-axis alarm value.
 * @param initialXString Initial X-axis sensor reading.
 * @param initialYString Initial Y-axis sensor reading.
 * @param initialZString Initial Z-axis sensor reading.
 *
 * @return Generated HTML page as an Arduino String.
 */
inline String buildRootPage(
    const String& countXString,
    const String& countYString,
    const String& countZString,

    const String& alarmXString,
    const String& alarmYString,
    const String& alarmZString,

    const String& initialXString,
    const String& initialYString,
    const String& initialZString
) {
    String html;

    html.reserve(2500);

    html += "<html><head>";
    html += "<meta name='viewport' content='width=device-width, initial-scale=1'>";
    html += "<title>Seismic Node</title>";
    html += "</head><body>";
    html += "<h2>Seismic Monitoring System</h2>";
    html += "<h3>Detected Events:</h3>";
    html += "<label>North - South X: </label>";
    html += countXString;
    html += "<br>";
    html += " <input type='text' value='" + alarmXString + "' readonly><br>";
    html += "<label>East - West Y: </label>";
    html += countYString;
    html += "<br>";
    html += " <input type='text' value='" + alarmYString + "' readonly><br>";
    html += "<label>Zenith - Nadir Z: </label>";
    html += countZString;
    html += "<br>";
    html += " <input type='text' value='" + alarmZString + "' readonly><br>";
    html += "<h4>Initial Sensor Readings:</h4>";
    html += "<label>X:</label><br>";
    html += "<input type='text' value='" + initialXString + "' readonly><br>";
    html += "<label>Y:</label><br>";
    html += "<input type='text' value='" + initialYString + "' readonly><br>";
    html += "<label>Z:</label><br>";
    html += "<input type='text' value='" + initialZString + "' readonly><br>";
    html += "<p><a href='/reset'>Reset Event Counters</a></p>";
    html += "<h3>ESP-01 & ADXL345 v.2.1.1</h3>";
    html += "</body></html>";

    return html;
}
