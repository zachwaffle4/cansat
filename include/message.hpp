#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <initializer_list>

#include "can2040.h"

namespace cansat {

/**
 * Type-safe CAN message container with automatic DLC validation.
 *
 * The Message class provides a safe C++ wrapper around CAN 2.0 messages,
 * supporting both standard (11-bit) and extended (29-bit) identifiers,
 * remote transmission requests (RTR), and automatic data length code (DLC)
 * clamping to valid CAN frame sizes.
 *
 * Example usage:
 * @code
 * auto msg = cansat::Message::standard(0x123);
 * msg.set_payload({0xDE, 0xAD, 0xBE, 0xEF});
 * @endcode
 */
class Message final {
public:
    /// Bitmask for standard 11-bit CAN identifiers
    static constexpr std::uint32_t kStandardIdMask = 0x7FF;

    /// Bitmask for extended 29-bit CAN identifiers
    static constexpr std::uint32_t kExtendedIdMask = 0x1FFFFFFF;

    /// Maximum CAN data payload length in bytes
    static constexpr std::size_t kMaxDataLen = 8;

    /**
     * Constructs an empty message with ID 0 and no data.
     */
    Message();

    /**
     * Creates a message with a standard 11-bit identifier.
     * @param id Standard CAN ID (0x000-0x7FF), values above are masked
     * @return Message configured with standard ID format
     */
    static Message standard(std::uint16_t id);

    /**
   * Creates a message with a standard 11-bit identifier.
   * @param id Standard CAN ID (0x000-0x7FF), values above are masked
   * @param payload Payload bytes (max 8), excess bytes are ignored
   * @return Message configured with standard ID format and given payload
   */
    static Message standard(std::uint16_t id, std::initializer_list<std::uint8_t> payload);

    /**
     * Creates a message with an extended 29-bit identifier.
     * @param id Extended CAN ID (0x00000000-0x1FFFFFFF), values above are masked
     * @return Message configured with extended ID format
     */
    static Message extended(std::uint32_t id);

    /**
     * Creates a message with an extended 29-bit identifier.
     * @param id Extended CAN ID (0x00000000-0x1FFFFFFF), values above are masked
     * @param payload Payload bytes (max 8), excess bytes are ignored
     * @return Message configured with extended ID format and given payload
     */
    static Message extended(std::uint32_t id, std::initializer_list<std::uint8_t> payload);

    /**
     * Converts a native can2040_msg structure to a Message.
     * @param native Source can2040 message structure
     * @return Message containing the same data
     */
    static Message from_native(const can2040_msg &native);

    /**
     * Converts this message to a native can2040_msg structure.
     * @return Native can2040 message structure suitable for transmission
     */
    [[nodiscard]] can2040_msg to_native() const;

    /**
     * Checks if this message uses extended identifier format.
     * @return true if extended (29-bit) ID, false if standard (11-bit) ID
     */
    [[nodiscard]] bool is_extended() const;

    /**
     * Checks if this message is a remote transmission request (RTR).
     * @return true if RTR frame, false if data frame
     */
    [[nodiscard]] bool is_remote() const;

    /**
     * Returns the masked CAN identifier.
     * @return 11-bit ID for standard frames, 29-bit ID for extended frames
     */
    [[nodiscard]] std::uint32_t id() const;

    /**
     * Returns the raw identifier with format flags.
     * @return Raw ID value including CAN2040_ID_EFF and CAN2040_ID_RTR flags
     */
    [[nodiscard]] std::uint32_t raw_id() const;

    /**
     * Sets a standard 11-bit identifier, clearing extended flag.
     * @param id Standard CAN ID (0x000-0x7FF), values above are masked
     */
    void set_standard_id(std::uint16_t id);

    /**
     * Sets an extended 29-bit identifier with extended flag.
     * @param id Extended CAN ID (0x00000000-0x1FFFFFFF), values above are masked
     */
    void set_extended_id(std::uint32_t id);

    /**
     * Sets or clears the remote transmission request (RTR) flag.
     * @param remote true to set RTR flag, false to clear it
     */
    void set_remote(bool remote);

    /**
     * Returns the data length code (number of data bytes).
     * @return DLC value in range [0, 8]
     */
    [[nodiscard]] std::uint8_t dlc() const;

    /**
     * Sets the data length code, clamping to maximum valid size.
     * @param dlc Desired DLC, clamped to [0, 8]
     */
    void set_dlc(std::uint32_t dlc);

    /**
     * Sets payload from an initializer list, updating DLC automatically.
     * @param bytes Payload bytes (max 8), excess bytes are ignored
     */
    void set_payload(std::initializer_list<std::uint8_t> bytes);

    /**
     * Sets payload from a byte array, updating DLC automatically.
     * @param bytes Pointer to payload data
     * @param len Number of bytes to copy (max 8), excess bytes are ignored
     */
    void set_payload(const std::uint8_t *bytes, std::size_t len);

    /**
     * Returns a const reference to the data payload array.
     * @return Const reference to 8-byte data array
     */
    [[nodiscard]] const std::array<std::uint8_t, kMaxDataLen> &data() const;

    /**
     * Returns a mutable reference to the data payload array.
     * @return Mutable reference to 8-byte data array
     */
    [[nodiscard]] std::array<std::uint8_t, kMaxDataLen> &data();

private:
    /**
     * Clamps DLC to valid CAN range [0, 8].
     * @param dlc Input DLC value
     * @return Clamped DLC in range [0, 8]
     */
    static std::uint8_t clamp_dlc(std::uint32_t dlc);

    std::uint32_t raw_id_ = 0;  ///< Raw CAN ID with format flags
    std::uint8_t dlc_ = 0;      ///< Data length code [0, 8]
    std::array<std::uint8_t, kMaxDataLen> data_{};  ///< Payload data bytes
};

} // namespace cansat

