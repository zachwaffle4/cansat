#include "cansat.hpp"

#include <cstdint>
#include <utility>

namespace cansat {

std::array<CanSat *, CanSat::kMaxInstances> CanSat::instances_{};

CanSat::CanSat(std::uint32_t pio_num) {
    register_instance();
    can2040_setup(&driver_, pio_num);
    can2040_callback_config(&driver_, &CanSat::callback_trampoline);
}

CanSat::~CanSat() {
    stop();
    unregister_instance();
}

void CanSat::set_callback(Callback callback, void *user_data) {
    callback_ = std::move(callback);
    user_data_ = user_data;
}

void CanSat::start(std::uint32_t sys_clock_hz, std::uint32_t bitrate,
                   std::uint32_t gpio_rx, std::uint32_t gpio_tx) {
    can2040_start(&driver_, sys_clock_hz, bitrate, gpio_rx, gpio_tx);
    started_ = true;
}

void CanSat::stop() {
    if (!started_) {
        return;
    }
    can2040_stop(&driver_);
    started_ = false;
}

void CanSat::on_pio_irq() {
    can2040_pio_irq_handler(&driver_);
}

bool CanSat::can_transmit() const {
    return can2040_check_transmit(const_cast<can2040 *>(&driver_)) != 0;
}

bool CanSat::transmit(const cansat::Message &message) {
    can2040_msg native = message.to_native();
    return can2040_transmit(&driver_, &native) == 0;
}

bool CanSat::transmit(const can2040_msg &message) {
    can2040_msg copy = message;
    return can2040_transmit(&driver_, &copy) == 0;
}

can2040_stats CanSat::statistics() const {
    can2040_stats value{};
    can2040_get_statistics(const_cast<can2040 *>(&driver_), &value);
    return value;
}

can2040 *CanSat::native_handle() {
    return &driver_;
}

void CanSat::callback_trampoline(can2040 *driver, std::uint32_t notify, can2040_msg *message) {
    CanSat *self = from_driver(driver);
    if (self == nullptr || !self->callback_ || message == nullptr) {
        return;
    }
    cansat::Message wrapped = cansat::Message::from_native(*message);
    self->callback_(Notify::from_raw(notify), wrapped, self->user_data_);
}

CanSat *CanSat::from_driver(can2040 *driver) {
    for (CanSat *instance : instances_) {
        if (instance != nullptr && &instance->driver_ == driver) {
            return instance;
        }
    }
    return nullptr;
}

void CanSat::register_instance() {
    for (std::size_t i = 0; i < instances_.size(); ++i) {
        if (instances_[i] == nullptr) {
            instances_[i] = this;
            slot_ = i;
            return;
        }
    }
}

void CanSat::unregister_instance() {
    if (slot_ < instances_.size() && instances_[slot_] == this) {
        instances_[slot_] = nullptr;
    }
    slot_ = instances_.size();
}

} // namespace cansat

