/**
 * @file    Debouncer.hpp
 * @brief   Generic debounce filter for fault conditions.
 */
#ifndef BMS_DEBOUNCER_HPP
#define BMS_DEBOUNCER_HPP

#include <cstdint>

namespace bms {

/**
 * @brief Sets a fault only after @p Cycles consecutive "bad" samples and clears
 *        it only after @p Cycles consecutive "good" samples.
 *
 * This avoids reacting to single noisy measurements.
 *
 * @tparam Cycles Number of consecutive samples required (1..255).
 */
template <std::uint8_t Cycles>
class Debouncer {
    static_assert(Cycles >= 1U, "Debounce needs at least one cycle");

  public:
    /**
     * @brief  Feeds one sample.
     * @param  conditionPresent True if the fault condition is present in this cycle.
     * @return Debounced state: true while the fault is active.
     */
    bool update(bool conditionPresent) {
        if (conditionPresent == active_) {
            counter_ = 0U;
        } else {
            ++counter_;
            if (counter_ >= Cycles) {
                active_ = conditionPresent;
                counter_ = 0U;
            }
        }
        return active_;
    }

    /// @return Current debounced state.
    [[nodiscard]] bool isActive() const { return active_; }

    /// Resets to the inactive state.
    void reset() {
        active_ = false;
        counter_ = 0U;
    }

  private:
    bool active_{false};        ///< Debounced output state.
    std::uint8_t counter_{0U};  ///< Consecutive samples that disagree with active_.
};

}  // namespace bms

#endif  // BMS_DEBOUNCER_HPP
