
/**
 * @file WindowBuffer.h
 * @brief Fixed-size sliding window buffer with running average calculation.
 *
 * @author İsmail Caner Naz
 * @email ismailcanernaz@aol.com
 * @version 2.1.1
 * @date 2026
 *
 * @copyright Copyright (c) 2026 İsmail Caner Naz
 * @license MIT
 *
 * This file is part of an independently developed STA/LTA library.
 */

#ifndef WINDOW_BUFFER_H
#define WINDOW_BUFFER_H

#include <stddef.h>

/**
 * @class WindowBuffer
 * @brief Maintains a fixed-size sliding window of floating-point values.
 *
 * Uses externally allocated storage and an incremental running sum
 * to calculate the average in constant time.
 *
 * No dynamic memory allocation is performed.
 */
class WindowBuffer {
public:

    /**
     * @brief Creates a window buffer using externally supplied storage.
     * @param storage Pointer to the storage array.
     * @param capacity Maximum number of elements.
     */
    WindowBuffer(float* storage, size_t capacity);

    /**
     * @brief Adds a value to the window.
     * @param value New value to insert.
     */
    void push(float value);

    /**
     * @brief Resets the buffer and its running sum.
     */
    void clear();

    /**
     * @brief Returns the current arithmetic mean.
     * @return Average of stored values, or 0 if empty.
     */
    float average() const;

    /**
     * @brief Checks whether the buffer has reached its capacity.
     */
    bool isFull() const;

    /**
     * @brief Checks whether the buffer contains no values.
     */
    bool isEmpty() const;

    /**
     * @brief Returns the current number of stored values.
     */
    size_t size() const;

    /**
     * @brief Returns the maximum buffer capacity.
     */
    size_t capacity() const;

private:
    float* data_;
    size_t capacity_;
    size_t head_;
    size_t count_;
    float sum_;
};

#endif // WINDOW_BUFFER_H

