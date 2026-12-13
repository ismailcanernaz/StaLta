
/**
 * @file WindowBuffer.cpp
 * @brief Implementation of the fixed-size sliding window buffer.
 *
 * @author İsmail Caner Naz
 * @email ismailcanernaz@aol.com
 * @version 2.1.0
 * @date 2026
 *
 * @copyright Copyright (c) 2026 İsmail Caner Naz
 * @license MIT
 */

#include "WindowBuffer.h"

/**
 * @brief Initializes a sliding window buffer.
 *
 * The storage memory is supplied externally.
 * No dynamic memory allocation is performed.
 *
 * @param storage Pointer to the external storage array.
 * @param capacity Maximum number of elements.
 */
WindowBuffer::WindowBuffer(float* storage, size_t capacity)
    : data_(storage),
      capacity_(capacity),
      head_(0),
      count_(0),
      sum_(0.0f) {
}

/**
 * @brief Inserts a new value into the sliding window.
 *
 * If the window is full, the oldest value is removed
 * from the running sum before inserting the new value.
 *
 * @param value New floating-point value.
 */
void WindowBuffer::push(float value) {
    if (data_ == NULL || capacity_ == 0) {
        return;
    }

    if (count_ == capacity_) {
        sum_ -= data_[head_];
    } else {
        ++count_;
    }

    data_[head_] = value;
    sum_ += value;

    head_ = (head_ + 1) % capacity_;
}

/**
 * @brief Clears the buffer state.
 *
 * Existing storage contents are ignored until overwritten.
 */
void WindowBuffer::clear() {
    head_ = 0;
    count_ = 0;
    sum_ = 0.0f;
}

/**
 * @brief Calculates the arithmetic mean of stored values.
 *
 * @return Current average, or 0.0f if the buffer is empty.
 */
float WindowBuffer::average() const {
    if (count_ == 0) {
        return 0.0f;
    }

    return sum_ / static_cast<float>(count_);
}

/**
 * @brief Checks whether the buffer is full.
 */
bool WindowBuffer::isFull() const {
    return count_ == capacity_ && capacity_ > 0;
}

/**
 * @brief Checks whether the buffer is empty.
 */
bool WindowBuffer::isEmpty() const {
    return count_ == 0;
}

/**
 * @brief Returns the number of currently stored values.
 */
size_t WindowBuffer::size() const {
    return count_;
}

/**
 * @brief Returns the maximum storage capacity.
 */
size_t WindowBuffer::capacity() const {
    return capacity_;
}

