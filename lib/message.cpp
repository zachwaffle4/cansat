#include "message.hpp"

namespace cansat {

Message::Message() = default;

Message Message::standard(const std::uint16_t id) {
    Message msg;
    msg.set_standard_id(id);
    return msg;
}

Message Message::standard(const std::uint16_t id, const std::initializer_list<std::uint8_t> payload) {
    Message msg = Message::standard(id);
    msg.set_payload(payload);
    return msg;
}

Message Message::extended(const std::uint32_t id) {
    Message msg;
    msg.set_extended_id(id);
    return msg;
}

Message Message::extended(const std::uint32_t id, const std::initializer_list<std::uint8_t> payload) {
    Message msg = Message::extended(id);
    msg.set_payload(payload);
    return msg;
}

Message Message::from_native(const can2040_msg &native) {
    Message msg;
    msg.raw_id_ = native.id;
    msg.dlc_ = clamp_dlc(native.dlc);
    for (std::size_t i = 0; i < kMaxDataLen; ++i) {
        msg.data_[i] = native.data[i];
    }
    return msg;
}

can2040_msg Message::to_native() const {
    can2040_msg native{};
    native.id = raw_id_;
    native.dlc = dlc_;
    for (std::size_t i = 0; i < kMaxDataLen; ++i) {
        native.data[i] = data_[i];
    }
    return native;
}

bool Message::is_extended() const {
    return (raw_id_ & CAN2040_ID_EFF) != 0;
}

bool Message::is_remote() const {
    return (raw_id_ & CAN2040_ID_RTR) != 0;
}

std::uint32_t Message::id() const {
    return is_extended() ? (raw_id_ & kExtendedIdMask) : (raw_id_ & kStandardIdMask);
}

std::uint32_t Message::raw_id() const {
    return raw_id_;
}

void Message::set_standard_id(std::uint16_t id) {
    raw_id_ = static_cast<std::uint32_t>(id) & kStandardIdMask;
}

void Message::set_extended_id(std::uint32_t id) {
    raw_id_ = (id & kExtendedIdMask) | CAN2040_ID_EFF;
}

void Message::set_remote(bool remote) {
    if (remote) {
        raw_id_ |= CAN2040_ID_RTR;
        return;
    }
    raw_id_ &= ~CAN2040_ID_RTR;
}

std::uint8_t Message::dlc() const {
    return dlc_;
}

void Message::set_dlc(std::uint32_t dlc) {
    dlc_ = clamp_dlc(dlc);
}

void Message::set_payload(std::initializer_list<std::uint8_t> bytes) {
    std::size_t i = 0;
    for (std::uint8_t byte : bytes) {
        if (i >= kMaxDataLen) {
            break;
        }
        data_[i++] = byte;
    }
    dlc_ = static_cast<std::uint8_t>(i);
    for (; i < kMaxDataLen; ++i) {
        data_[i] = 0;
    }
}

void Message::set_payload(const std::uint8_t *bytes, std::size_t len) {
    const std::size_t copy_len = len > kMaxDataLen ? kMaxDataLen : len;
    for (std::size_t i = 0; i < copy_len; ++i) {
        data_[i] = bytes[i];
    }
    for (std::size_t i = copy_len; i < kMaxDataLen; ++i) {
        data_[i] = 0;
    }
    dlc_ = static_cast<std::uint8_t>(copy_len);
}

const std::array<std::uint8_t, Message::kMaxDataLen> &Message::data() const {
    return data_;
}

std::array<std::uint8_t, Message::kMaxDataLen> &Message::data() {
    return data_;
}

std::uint8_t Message::clamp_dlc(std::uint32_t dlc) {
    return static_cast<std::uint8_t>(dlc > kMaxDataLen ? kMaxDataLen : dlc);
}

} // namespace cansat

