#include "cansat.hpp"

namespace {

constexpr std::uint32_t kPio = 0;
constexpr std::uint32_t kSysClockHz = 125000000;
constexpr std::uint32_t kCanBitrate = 500000;
constexpr std::uint32_t kCanRxGpio = 4;
constexpr std::uint32_t kCanTxGpio = 5;

// Example ISR hook: call this from your real PIO IRQ handler.
void handle_can_irq(cansat::CanSat &can) {
    can.on_pio_irq();
}

} // namespace

int main() {
    cansat::CanSat can(kPio);

    can.set_callback([](cansat::CanSat::Notify notify, cansat::Message &msg, void *) {
        if (notify.has(cansat::CanSat::NotifyFlag::Rx)) {
            const auto id = msg.id();
            (void)id;
        }
        if (notify.has(cansat::CanSat::NotifyFlag::Error)) {
            // Handle bus errors here (logging, counters, recovery policy, etc).
        }
    });

    can.start(kSysClockHz, kCanBitrate, kCanRxGpio, kCanTxGpio);

    auto tx = cansat::Message::standard(0x123, {0xBE, 0xEF});

    if (can.can_transmit()) {
        (void)can.transmit(tx);
    }

    // In real life this is called by the PIO interrupt, not from the main loop.
    handle_can_irq(can);

    can.stop();
    return 0;
}