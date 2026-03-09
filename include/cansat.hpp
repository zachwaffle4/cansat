#pragma once

#include <array>
#include <cstddef>
#include <functional>

#include "can2040.h"
#include "message.hpp"

namespace cansat {

/**
 * CAN bus controller driver for RP2040 using PIO-based can2040 implementation.
 *
 * CanSat provides a C++ wrapper around the can2040 software CAN controller,
 * managing lifecycle, interrupt handling, message transmission/reception, and
 * callback registration. It supports up to kMaxInstances concurrent CAN
 * controllers on different PIOs.
 *
 * Example usage:
 * @code
 * cansat::CanSat can(0);  // Use PIO0
 * can.set_callback([](auto notify, auto &msg, void*) {
 *     if (notify.has(cansat::CanSat::NotifyFlag::Rx)) {
 *         // Process received message
 *     }
 * });
 * can.start(125000000, 500000, 4, 5);  // 125MHz sysclk, 500kbps, GPIO4/5
 * @endcode
 */
class CanSat final {
public:
    /// Maximum number of concurrent CanSat instances
    static constexpr std::size_t kMaxInstances = 4;

    /**
     * Notification event flags for CAN bus events.
     */
    enum class NotifyFlag : std::uint32_t {
        Rx = CAN2040_NOTIFY_RX,        ///< Message received
        Tx = CAN2040_NOTIFY_TX,        ///< Message transmitted successfully
        Error = CAN2040_NOTIFY_ERROR,  ///< Bus error occurred
    };

    /**
     * Type-safe notification wrapper for CAN events.
     *
     * Provides methods to query notification flags in a type-safe manner
     * instead of raw bitmask operations.
     */
    class Notify final {
    public:
        /**
         * Creates a Notify object from a raw notification bitmask.
         * @param raw Raw notification flags from can2040
         * @return Notify object wrapping the flags
         */
        static constexpr Notify from_raw(std::uint32_t raw) {
            return Notify(raw);
        }

        /**
         * Checks if a specific notification flag is set.
         * @param flag Flag to check
         * @return true if the flag is set, false otherwise
         */
        [[nodiscard]] constexpr bool has(NotifyFlag flag) const {
            return (raw_ & static_cast<std::uint32_t>(flag)) != 0;
        }

        /**
         * Returns the raw notification bitmask.
         * @return Raw notification flags
         */
        [[nodiscard]] constexpr std::uint32_t raw() const {
            return raw_;
        }

    private:
        explicit constexpr Notify(std::uint32_t raw) : raw_(raw) {}

        std::uint32_t raw_ = 0;
    };

    /**
     * Callback function type for CAN bus events.
     *
     * The callback is invoked from interrupt context when CAN events occur.
     * Keep processing minimal and avoid blocking operations.
     *
     * @param notify Event notification flags
     * @param msg Received or transmitted message
     * @param user_data User-provided context pointer
     */
    using Callback = std::function<void(Notify, cansat::Message &, void *)>;

    /**
     * Constructs a CanSat controller for the specified PIO.
     * @param pio_num PIO number (0 or 1 for RP2040, 0-2 for RP2350)
     */
    explicit CanSat(std::uint32_t pio_num);

    /**
     * Destructor stops the controller and releases resources.
     */
    ~CanSat();

    CanSat(const CanSat &) = delete;
    CanSat &operator=(const CanSat &) = delete;
    CanSat(CanSat &&) = delete;
    CanSat &operator=(CanSat &&) = delete;

    /**
     * Registers a callback for CAN bus events.
     * @param callback Function to call on CAN events (may be lambda with captures)
     * @param user_data Optional user context pointer passed to callback
     */
    void set_callback(Callback callback, void *user_data = nullptr);

    /**
     * Starts the CAN controller with specified parameters.
     * @param sys_clock_hz System clock frequency in Hz (typically 125000000)
     * @param bitrate CAN bus bitrate in bps (e.g., 125000, 250000, 500000, 1000000)
     * @param gpio_rx GPIO pin number for CAN RX
     * @param gpio_tx GPIO pin number for CAN TX
     */
    void start(std::uint32_t sys_clock_hz, std::uint32_t bitrate,
               std::uint32_t gpio_rx, std::uint32_t gpio_tx);

    /**
     * Stops the CAN controller and disables interrupts.
     */
    void stop();

    /**
     * Handles PIO interrupt for CAN processing.
     *
     * Call this from your PIO IRQ handler. This processes received bits,
     * invokes callbacks, and manages transmission state.
     */
    void on_pio_irq();

    /**
     * Checks if the transmit queue has space available.
     * @return true if a message can be queued for transmission, false if queue is full
     */
    [[nodiscard]] bool can_transmit() const;

    /**
     * Queues a message for transmission.
     * @param message Message to transmit
     * @return true if queued successfully, false if queue is full
     */
    [[nodiscard]] bool transmit(const cansat::Message &message);

    /**
     * Queues a native can2040 message for transmission.
     * @param message Native can2040 message structure
     * @return true if queued successfully, false if queue is full
     */
    [[nodiscard]] bool transmit(const can2040_msg &message);

    /**
     * Returns current bus statistics.
     * @return Statistics structure with RX/TX counts and error counters
     */
    [[nodiscard]] can2040_stats statistics() const;

    /**
     * Returns a pointer to the underlying can2040 driver structure.
     * @return Pointer to native can2040 structure for low-level access
     */
    [[nodiscard]] can2040 *native_handle();

private:
    /**
     * C callback trampoline that bridges can2040 C API to C++ callback.
     * @param driver Pointer to can2040 driver instance
     * @param notify Raw notification flags
     * @param message Pointer to received/transmitted message
     */
    static void callback_trampoline(can2040 *driver, std::uint32_t notify, can2040_msg *message);

    /**
     * Looks up the CanSat instance owning a given can2040 driver.
     * @param driver Pointer to can2040 driver
     * @return Pointer to owning CanSat, or nullptr if not found
     */
    static CanSat *from_driver(can2040 *driver);

    /**
     * Registers this instance in the global instance table.
     */
    void register_instance();

    /**
     * Removes this instance from the global instance table.
     */
    void unregister_instance();

    /// Global registry of active CanSat instances for callback routing
    static std::array<CanSat *, kMaxInstances> instances_;

    can2040 driver_{};          ///< Underlying can2040 driver state
    Callback callback_{};       ///< User-provided event callback
    void *user_data_ = nullptr; ///< User context pointer for callback
    std::size_t slot_ = kMaxInstances;  ///< Instance slot in registry
    bool started_ = false;      ///< Whether the controller is running
};

} // namespace cansat
