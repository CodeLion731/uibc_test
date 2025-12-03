#ifndef ISHARE_SCREEN_UIBC_H
#define ISHARE_SCREEN_UIBC_H

#include <memory>
#include <string>
#include <vector>

#include "ishare_uibc_types.h"

// Minimal fallback for the request base class so the file is self contained
// in this repository. In the target project this should be replaced by the
// real IShareRequestMessage definition.
#ifndef ISHARE_REQUEST_MESSAGE_DECLARED
#define ISHARE_REQUEST_MESSAGE_DECLARED
class IShareRequestMessage {
public:
    virtual ~IShareRequestMessage() = default;
    virtual std::string serialize() const = 0;
    virtual std::string name() const { return "ishare_request"; }
    int _signal_type = 0;
};
#endif

namespace ISHARE_SDK {

/**
 * @class IShareUibcEvent
 * @brief Base interface for all UIBC event payloads.
 *
 * Defines the minimal contract for UIBC events so downstream logic can serialize
 * and dispatch them.
 *
 * @author Matt
 * @date   2025-11-26
 */
class IShareUibcEvent {
public:
    virtual ~IShareUibcEvent() = default;
    virtual ENUM_UIBC_MESSAGE_TYPE get_message_type() const = 0;
    virtual std::string serialize_payload() const = 0;
};

/**
 * @class UibcTouchEvent
 * @brief UIBC touch event payload.
 *
 * Carries touch event type and touch points for Generic UIBC paths.
 *
 * @author Matt
 * @date   2025-11-26
 */
class UibcTouchEvent : public IShareUibcEvent {
public:
    using shared = std::shared_ptr<UibcTouchEvent>;
    UibcTouchEvent() = default;
    UibcTouchEvent(ENUM_UIBC_TOUCH_EVENT_TYPE event, const std::vector<ISharePoint>& points);
    ENUM_UIBC_MESSAGE_TYPE get_message_type() const override;
    std::string serialize_payload() const override;

    ENUM_UIBC_TOUCH_EVENT_TYPE event_type = ENUM_UIBC_TOUCH_EVENT_TYPE::DOWN;
    std::vector<ISharePoint> points;
};

/**
 * @class UibcKeyEvent
 * @brief UIBC key event payload.
 *
 * Encodes key event type, values, and modifier for Generic/HIDC keyboard input.
 *
 * @author Matt
 * @date   2025-11-26
 */
class UibcKeyEvent : public IShareUibcEvent {
public:
    using shared = std::shared_ptr<UibcKeyEvent>;
    UibcKeyEvent() = default;
    UibcKeyEvent(ENUM_UIBC_KEY_EVENT_TYPE event, uint16_t key_one, uint16_t key_two, ENUM_UIBC_KEY_MODIFIER modifier);
    ENUM_UIBC_MESSAGE_TYPE get_message_type() const override;
    std::string serialize_payload() const override;

    ENUM_UIBC_KEY_EVENT_TYPE event_type = ENUM_UIBC_KEY_EVENT_TYPE::DOWN;
    uint16_t key_one = 0;
    uint16_t key_two = 0;
    ENUM_UIBC_KEY_MODIFIER modifier = ENUM_UIBC_KEY_MODIFIER::NONE;
};

/**
 * @class UibcMouseEvent
 * @brief UIBC mouse event payload.
 *
 * Contains mouse event type, absolute coordinates, and wheel delta.
 *
 * @author Matt
 * @date   2025-11-26
 */
class UibcMouseEvent : public IShareUibcEvent {
public:
    using shared = std::shared_ptr<UibcMouseEvent>;
    UibcMouseEvent() = default;
    UibcMouseEvent(ENUM_UIBC_MOUSE_EVENT_TYPE event, uint16_t abs_x, uint16_t abs_y, int8_t wheel = 0);
    ENUM_UIBC_MESSAGE_TYPE get_message_type() const override;
    std::string serialize_payload() const override;

    ENUM_UIBC_MOUSE_EVENT_TYPE event_type = ENUM_UIBC_MOUSE_EVENT_TYPE::MOVE;
    int8_t wheel_diff = 0;
    uint16_t abs_x = 0;
    uint16_t abs_y = 0;
};

/**
 * @class UibcScrollEvent
 * @brief UIBC scroll event payload.
 *
 * Encodes scroll direction, unit, and amount for Generic UIBC scrolling.
 *
 * @author Matt
 * @date   2025-11-26
 */
class UibcScrollEvent : public IShareUibcEvent {
public:
    using shared = std::shared_ptr<UibcScrollEvent>;
    UibcScrollEvent() = default;
    UibcScrollEvent(ENUM_UIBC_SCROLL_DIRECTION direction, uint8_t unit, int16_t amount);
    ENUM_UIBC_MESSAGE_TYPE get_message_type() const override;
    std::string serialize_payload() const override;

    ENUM_UIBC_SCROLL_DIRECTION direction = ENUM_UIBC_SCROLL_DIRECTION::VERTICAL;
    uint8_t unit = 0;
    int16_t amount = 0;
};

/**
 * @class UibcZoomEvent
 * @brief UIBC zoom event payload.
 *
 * Holds focus point and zoom scale parts for Generic zoom events.
 *
 * @author Matt
 * @date   2025-11-26
 */
class UibcZoomEvent : public IShareUibcEvent {
public:
    using shared = std::shared_ptr<UibcZoomEvent>;
    UibcZoomEvent() = default;
    UibcZoomEvent(const ISharePoint& focus, int8_t integer_part, uint8_t fraction_part);
    ENUM_UIBC_MESSAGE_TYPE get_message_type() const override;
    std::string serialize_payload() const override;

    ISharePoint focus{};
    int8_t integer_part = 0;
    uint8_t fraction_part = 0;
};

/**
 * @class UibcRotateEvent
 * @brief UIBC rotate event payload.
 *
 * Carries rotation integer and fractional parts for Generic rotate events.
 *
 * @author Matt
 * @date   2025-11-26
 */
class UibcRotateEvent : public IShareUibcEvent {
public:
    using shared = std::shared_ptr<UibcRotateEvent>;
    UibcRotateEvent() = default;
    UibcRotateEvent(int8_t integer_part, uint8_t fraction_part);
    ENUM_UIBC_MESSAGE_TYPE get_message_type() const override;
    std::string serialize_payload() const override;

    int8_t integer_part = 0;
    uint8_t fraction_part = 0;
};

/**
 * @class UibcMultiTouchEvent
 * @brief UIBC HIDC multi-touch event payload.
 *
 * Contains surface size, timestamp, and contacts for HIDC multi-touch input.
 *
 * @author Matt
 * @date   2025-11-26
 */
class UibcMultiTouchEvent : public IShareUibcEvent {
public:
    using shared = std::shared_ptr<UibcMultiTouchEvent>;
    UibcMultiTouchEvent() = default;
    UibcMultiTouchEvent(uint16_t width, uint16_t height, uint16_t timestamp, const std::vector<IShareTouchContact>& contacts);
    ENUM_UIBC_MESSAGE_TYPE get_message_type() const override;
    std::string serialize_payload() const override;

    uint16_t width = 0;
    uint16_t height = 0;
    uint16_t timestamp = 0;
    std::vector<IShareTouchContact> contacts;
};

// Carrier message that UI code creates and logic code consumes through send_message.
// Thread safe for const access; mutable operations are delegated to the owning layer.
/**
 * @brief Lightweight UIBC request envelope passed from UI to logic layer.
 *
 * Holds only the command payload and the signal type marker so that downstream
 * send_message can route it to the Miracast control implementation.
 */
/**
 * @class IShareUibcRequest
 * @brief Lightweight UIBC request envelope passed from UI to logic layer.
 *
 * Carries a concrete UIBC event and the signal marker so send_message can route it.
 *
 * @author Matt
 * @date   2025-11-26
 */
class IShareUibcRequest : public IShareRequestMessage {
public:
    using shared = std::shared_ptr<IShareUibcRequest>;
    explicit IShareUibcRequest(std::shared_ptr<IShareUibcEvent> command);

    std::string serialize() const override;
    std::string name() const override { return "ishare_uibc_request"; }

    const IShareUibcEvent& command() const;

private:
    std::shared_ptr<IShareUibcEvent> _command;
};

/**
 * @class IShareScreenUibc
 * @brief UI-facing helpers to build strongly typed UIBC requests.
 *
 * Provides convenience factory methods so UI code does not need to know serialization
 * details; each method is thread safe and returns a ready-to-send request object.
 *
 * @author Matt
 * @date   2025-11-26
 */
class IShareScreenUibc {
public:
    // Factory helpers for UI layer to build typed requests.
    static IShareUibcRequest::shared make_touch_request(ENUM_UIBC_TOUCH_EVENT_TYPE type, const std::vector<ISharePoint>& points);
    // For keypad inputs, pass one of UIBC_KP_* constants when Qt::KeypadModifier is present.
    static IShareUibcRequest::shared make_key_request(ENUM_UIBC_KEY_EVENT_TYPE type, uint16_t key_one, uint16_t key_two, ENUM_UIBC_KEY_MODIFIER modifier = ENUM_UIBC_KEY_MODIFIER::NONE);
    static IShareUibcRequest::shared make_mouse_request(ENUM_UIBC_MOUSE_EVENT_TYPE type, uint16_t abs_x, uint16_t abs_y, int8_t wheel = 0);
    static IShareUibcRequest::shared make_scroll_request(ENUM_UIBC_SCROLL_DIRECTION direction, uint8_t unit, int16_t amount);
    static IShareUibcRequest::shared make_zoom_request(const ISharePoint& focus, int8_t integer_part, uint8_t fraction_part);
    static IShareUibcRequest::shared make_rotate_request(int8_t integer_part, uint8_t fraction_part);
    static IShareUibcRequest::shared make_multi_touch_request(uint16_t width, uint16_t height, uint16_t timestamp, const std::vector<IShareTouchContact>& contacts);
};

} // namespace ISHARE_SDK

#endif // ISHARE_SCREEN_UIBC_H
