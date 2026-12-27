// SPDX-License-Identifier: MIT

/**
 * @file
 * @brief A payload that counts its constructions, copies, moves and destructions.
 */

#ifndef CPP_RESULT_TESTS_SUPPORT_TRACKED_HPP_
#define CPP_RESULT_TESTS_SUPPORT_TRACKED_HPP_

namespace test {

/**
 * @brief What happened to all tracked objects since the last reset_tracking().
 */
struct counters {
    int constructions = 0;  // by any constructor, copies and moves included
    int copies = 0;         // copy constructions and copy assignments
    int moves = 0;          // move constructions; move assignments are not counted
    int destructions = 0;

    /**
     * @brief Number of objects not destroyed yet. 0 when each was destroyed exactly once.
     *
     * @return Constructions minus destructions.
     */
    [[nodiscard]] int alive() const noexcept
    {
        return constructions - destructions;
    }
};

/**
 * @brief The counters shared by all tracked objects.
 *
 * @return Reference to them.
 */
inline counters &tracking() noexcept
{
    static counters instance;
    return instance;
}

/**
 * @brief Sets every counter to zero.
 */
inline void reset_tracking() noexcept
{
    tracking() = counters{};
}

/**
 * @brief An int that counts its constructions, copies, moves and destructions in tracking().
 */
struct tracked {
    int value;

    explicit tracked(int v) noexcept
        : value(v)
    {
        ++tracking().constructions;
    }

    tracked(const tracked &other) noexcept
        : value(other.value)
    {
        ++tracking().constructions;
        ++tracking().copies;
    }

    tracked(tracked &&other) noexcept
        : value(other.value)
    {
        ++tracking().constructions;
        ++tracking().moves;
    }

    tracked &operator=(const tracked &other) noexcept
    {
        value = other.value;
        ++tracking().copies;
        return *this;
    }

    tracked &operator=(tracked &&other) noexcept = default;

    ~tracked()
    {
        ++tracking().destructions;
    }
};

}  // namespace test

#endif  // CPP_RESULT_TESTS_SUPPORT_TRACKED_HPP_
