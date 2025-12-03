#ifndef ISHARE_MIRACAST_UIBC_H
#define ISHARE_MIRACAST_UIBC_H

#include "ishare_uibc_types.h"

#include <array>
#include <mutex>

namespace ISHARE_SDK {
// Minimal fallback for the network transport required by this adapter.
#ifndef ISHARE_NET_TRANSPORT_DECLARED
#define ISHARE_NET_TRANSPORT_DECLARED
class IShareNetTransport {
public:
    virtual ~IShareNetTransport() = default;
    virtual void send(const std::string& msg) = 0;
};
#endif

/**
 * @class IIShareMiracastUibc
 * @brief Base interface for Miracast UIBC control operations.
 *
 * Exposes the public APIs used by upper layers to send UIBC events and configure
 * the controller.
 *
 * @author Matt
 * @date   2025-11-26
 */
class IIShareMiracastUibc {
public:
    virtual ~IIShareMiracastUibc() = default;

    virtual void set_transport(std::shared_ptr<IShareNetTransport> transport) = 0;
    virtual void set_enable(bool enable) = 0;
    virtual bool get_enable() const = 0;
    virtual void set_category(ENUM_UIBC_CATEGORY category) = 0;
    virtual ENUM_UIBC_CATEGORY get_category() const = 0;
    virtual void set_hid_type(uint8_t hid_type_flags) = 0;
    virtual uint8_t get_hid_type() const = 0;

    virtual void send_hid_descriptors() = 0;
    virtual void send_hid_mouse(ENUM_UIBC_MOUSE_EVENT_TYPE event_type, int8_t xdiff, int8_t ydiff, int8_t wheel) = 0;
    virtual void send_hid_keyboard(ENUM_UIBC_KEY_EVENT_TYPE event_type, ENUM_UIBC_KEY_MODIFIER modifier, uint16_t key_value) = 0;
    virtual void send_hid_multi_touch(uint16_t width, uint16_t height, uint16_t timestamp, const std::vector<IShareTouchContact>& contacts) = 0;
    virtual void send_hid_multi_touch_feature(uint8_t max_contacts) = 0;

    virtual void send_generic_touch(ENUM_UIBC_TOUCH_EVENT_TYPE event_type, const std::vector<ISharePoint>& points) = 0;
    virtual void send_generic_key(ENUM_UIBC_KEY_EVENT_TYPE event_type, uint16_t key_one, uint16_t key_two) = 0;
    virtual void send_generic_zoom(const ISharePoint& focus, int8_t integer_part, uint8_t fraction_part) = 0;
    virtual void send_generic_scroll(ENUM_UIBC_SCROLL_DIRECTION direction, uint8_t unit, int16_t amount) = 0;
    virtual void send_generic_rotate(int8_t integer_part, uint8_t fraction_part) = 0;
};

/**
 * @class IShareMiracastUibc
 * @brief Concrete Miracast UIBC controller.
 *
 * Serializes HIDC/Generic UIBC events and dispatches them via IShareNetTransport.
 * Maintains minimal input state (keyboard modifiers, mouse buttons).
 *
 * @author Matt
 * @date   2025-11-26
 */
class IShareMiracastUibc : public IIShareMiracastUibc {
public:
    explicit IShareMiracastUibc(std::shared_ptr<IShareNetTransport> transport = nullptr);
    ~IShareMiracastUibc() = default;

    void set_transport(std::shared_ptr<IShareNetTransport> transport) override;
    void set_enable(bool enable) override;
    bool get_enable() const override;
    /**
     * @brief Configure negotiated UIBC category (Generic vs HIDC).
     */
    void set_category(ENUM_UIBC_CATEGORY category) override;
    ENUM_UIBC_CATEGORY get_category() const override;
    void set_hid_type(uint8_t hid_type_flags) override;
    uint8_t get_hid_type() const override;

    // Send HID descriptors once a UIBC channel is ready.
    void send_hid_descriptors() override;

    // Event senders exposed for tests or direct control path. Thread safe.
    void send_hid_mouse(ENUM_UIBC_MOUSE_EVENT_TYPE event_type, int8_t xdiff, int8_t ydiff, int8_t wheel) override;
    void send_hid_keyboard(ENUM_UIBC_KEY_EVENT_TYPE event_type, ENUM_UIBC_KEY_MODIFIER modifier, uint16_t key_value) override;
    void send_hid_multi_touch(uint16_t width, uint16_t height, uint16_t timestamp, const std::vector<IShareTouchContact>& contacts) override;
    void send_hid_multi_touch_feature(uint8_t max_contacts) override;

    void send_generic_touch(ENUM_UIBC_TOUCH_EVENT_TYPE event_type, const std::vector<ISharePoint>& points) override;
    void send_generic_key(ENUM_UIBC_KEY_EVENT_TYPE event_type, uint16_t key_one, uint16_t key_two) override;
    void send_generic_zoom(const ISharePoint& focus, int8_t integer_part, uint8_t fraction_part) override;
    void send_generic_scroll(ENUM_UIBC_SCROLL_DIRECTION direction, uint8_t unit, int16_t amount) override;
    void send_generic_rotate(int8_t integer_part, uint8_t fraction_part) override;

    static constexpr size_t MAX_KEYBOARD_REPORT = 6;

private:
    static constexpr uint16_t LOGICAL_MAXIMUM = 32767;
    static constexpr uint8_t INPUT_GENERIC = 0;
    static constexpr uint8_t INPUT_HIDC = 1;

    static constexpr uint8_t HID_TYPE_KEYBOARD = 0;
    static constexpr uint8_t HID_TYPE_MOUSE = 1;
    static constexpr uint8_t HID_TYPE_MULTITOUCH = 3;

    static constexpr uint8_t HID_TYPE_FLAG_KEYBOARD = 0x01;
    static constexpr uint8_t HID_TYPE_FLAG_MOUSE = 0x02;
    static constexpr uint8_t HID_TYPE_FLAG_MULTITOUCH = 0x08;

    void send_descriptor(uint8_t hid_type, const std::vector<uint8_t>& descriptor);
    void send_uibc_event(uint8_t category, const std::vector<uint8_t>& body);
    static uint16_t to_be16(uint16_t value);
    static void append_be16(std::vector<uint8_t>& buffer, uint16_t value);

    std::shared_ptr<IShareNetTransport> _transport;
    mutable std::mutex _mtx;
    bool _enable = true;
    ENUM_UIBC_CATEGORY _category = ENUM_UIBC_CATEGORY::UIBC_GENERIC;
    uint8_t _hid_type_flags = 0;
    bool _multi_touch_feature_sent = false;
    std::array<uint16_t, MAX_KEYBOARD_REPORT> _pending_keys{};
    bool _shift_down = false;
    bool _alt_down = false;
    bool _ctrl_down = false;
    uint8_t _last_buttons = 0;
};

} // namespace ISHARE_SDK

#endif // ISHARE_MIRACAST_UIBC_H
