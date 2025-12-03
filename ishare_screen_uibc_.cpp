#include "ishare_screen_uibc.h"

#include <algorithm>
#include <sstream>

#ifndef SPDDEBUG
#define SPDDEBUG(fmt, ...) do {} while (0)
#endif

#ifndef SPDWARN
#define SPDWARN(fmt, ...) do {} while (0)
#endif

namespace {

using namespace ISHARE_SDK;

std::vector<std::string> split(const std::string& text, char delimiter) {
    std::vector<std::string> tokens;
    std::string current;
    for (char ch : text) {
        if (ch == delimiter) {
            if (!current.empty()) {
                tokens.push_back(current);
                current.clear();
            }
        } else {
            current.push_back(ch);
        }
    }
    if (!current.empty()) {
        tokens.push_back(current);
    }
    return tokens;
}

std::string message_type_to_string(ENUM_UIBC_MESSAGE_TYPE type) {
    switch (type) {
    case ENUM_UIBC_MESSAGE_TYPE::GENERIC_TOUCH: return "generic_touch";
    case ENUM_UIBC_MESSAGE_TYPE::GENERIC_KEY: return "generic_key";
    case ENUM_UIBC_MESSAGE_TYPE::GENERIC_ZOOM: return "generic_zoom";
    case ENUM_UIBC_MESSAGE_TYPE::GENERIC_SCROLL: return "generic_scroll";
    case ENUM_UIBC_MESSAGE_TYPE::GENERIC_ROTATE: return "generic_rotate";
    case ENUM_UIBC_MESSAGE_TYPE::MOUSE: return "mouse";
    case ENUM_UIBC_MESSAGE_TYPE::HID_KEYBOARD: return "hid_keyboard";
    case ENUM_UIBC_MESSAGE_TYPE::HID_MULTI_TOUCH: return "hid_multi_touch";
    case ENUM_UIBC_MESSAGE_TYPE::HID_MULTI_TOUCH_FEATURE: return "hid_multi_touch_feature";
    default: return "unknown";
    }
}

std::string touch_type_to_string(ENUM_UIBC_TOUCH_EVENT_TYPE type) {
    switch (type) {
    case ENUM_UIBC_TOUCH_EVENT_TYPE::DOWN: return "down";
    case ENUM_UIBC_TOUCH_EVENT_TYPE::UP: return "up";
    case ENUM_UIBC_TOUCH_EVENT_TYPE::MOVE: return "move";
    default: return "unknown";
    }
}

std::string key_type_to_string(ENUM_UIBC_KEY_EVENT_TYPE type) {
    return type == ENUM_UIBC_KEY_EVENT_TYPE::DOWN ? "down" : "up";
}

std::string modifier_to_string(ENUM_UIBC_KEY_MODIFIER mod) {
    switch (mod) {
    case ENUM_UIBC_KEY_MODIFIER::SHIFT: return "shift";
    case ENUM_UIBC_KEY_MODIFIER::CTRL: return "ctrl";
    case ENUM_UIBC_KEY_MODIFIER::ALT: return "alt";
    default: return "none";
    }
}

std::string mouse_type_to_string(ENUM_UIBC_MOUSE_EVENT_TYPE type) {
    switch (type) {
    case ENUM_UIBC_MOUSE_EVENT_TYPE::LEFT_DOWN: return "ldown";
    case ENUM_UIBC_MOUSE_EVENT_TYPE::LEFT_UP: return "lup";
    case ENUM_UIBC_MOUSE_EVENT_TYPE::MIDDLE_DOWN: return "mdown";
    case ENUM_UIBC_MOUSE_EVENT_TYPE::MIDDLE_UP: return "mup";
    case ENUM_UIBC_MOUSE_EVENT_TYPE::RIGHT_DOWN: return "rdown";
    case ENUM_UIBC_MOUSE_EVENT_TYPE::RIGHT_UP: return "rup";
    case ENUM_UIBC_MOUSE_EVENT_TYPE::MOVE: return "move";
    case ENUM_UIBC_MOUSE_EVENT_TYPE::WHEEL: return "wheel";
    default: return "unknown";
    }
}

std::string scroll_direction_to_string(ENUM_UIBC_SCROLL_DIRECTION direction) {
    return direction == ENUM_UIBC_SCROLL_DIRECTION::HORIZONTAL ? "horizontal" : "vertical";
}

std::string points_to_string(const std::vector<ISharePoint>& points) {
    std::ostringstream oss;
    for (size_t i = 0; i < points.size(); ++i) {
        if (i > 0) {
            oss << "|";
        }
        oss << points[i].get_x() << "," << points[i].get_y();
    }
    return oss.str();
}

std::string contacts_to_string(const std::vector<IShareTouchContact>& contacts) {
    std::ostringstream oss;
    for (size_t i = 0; i < contacts.size(); ++i) {
        if (i > 0) {
            oss << "|";
        }
        const auto& contact = contacts[i];
        oss << static_cast<int>(contact.touch_state) << ":"
            << static_cast<int>(contact.touch_id) << ":"
            << contact.point.get_x() << ":" << contact.point.get_y();
    }
    return oss.str();
}


} // namespace

namespace ISHARE_SDK {

UibcTouchEvent::UibcTouchEvent(ENUM_UIBC_TOUCH_EVENT_TYPE event, const std::vector<ISharePoint>& in_points)
    : event_type(event), points(in_points) {}

ENUM_UIBC_MESSAGE_TYPE UibcTouchEvent::get_message_type() const {
    return ENUM_UIBC_MESSAGE_TYPE::GENERIC_TOUCH;
}

std::string UibcTouchEvent::serialize_payload() const {
    std::ostringstream oss;
    oss << "touch_type=" << touch_type_to_string(event_type) << ";";
    oss << "points=" << points_to_string(points) << ";";
    return oss.str();
}

UibcKeyEvent::UibcKeyEvent(ENUM_UIBC_KEY_EVENT_TYPE event, uint16_t key1, uint16_t key2, ENUM_UIBC_KEY_MODIFIER key_modifier)
    : event_type(event), key_one(key1), key_two(key2), modifier(key_modifier) {}

ENUM_UIBC_MESSAGE_TYPE UibcKeyEvent::get_message_type() const {
    return ENUM_UIBC_MESSAGE_TYPE::GENERIC_KEY;
}

std::string UibcKeyEvent::serialize_payload() const {
    std::ostringstream oss;
    oss << "key_action=" << key_type_to_string(event_type) << ";";
    oss << "key_one=" << key_one << ";";
    oss << "key_two=" << key_two << ";";
    oss << "modifier=" << modifier_to_string(modifier) << ";";
    return oss.str();
}

UibcMouseEvent::UibcMouseEvent(ENUM_UIBC_MOUSE_EVENT_TYPE event, uint16_t abs_x_coord, uint16_t abs_y_coord, int8_t wheel)
    : event_type(event), wheel_diff(wheel), abs_x(abs_x_coord), abs_y(abs_y_coord) {}

ENUM_UIBC_MESSAGE_TYPE UibcMouseEvent::get_message_type() const {
    return ENUM_UIBC_MESSAGE_TYPE::MOUSE;
}

std::string UibcMouseEvent::serialize_payload() const {
    std::ostringstream oss;
    oss << "mouse_type=" << mouse_type_to_string(event_type) << ";";
    oss << "wheel=" << static_cast<int>(wheel_diff) << ";";
    oss << "abs_x=" << abs_x << ";";
    oss << "abs_y=" << abs_y << ";";
    return oss.str();
}

UibcScrollEvent::UibcScrollEvent(ENUM_UIBC_SCROLL_DIRECTION direction_in, uint8_t unit_in, int16_t amount_in)
    : direction(direction_in), unit(unit_in), amount(amount_in) {}

ENUM_UIBC_MESSAGE_TYPE UibcScrollEvent::get_message_type() const {
    return ENUM_UIBC_MESSAGE_TYPE::GENERIC_SCROLL;
}

std::string UibcScrollEvent::serialize_payload() const {
    std::ostringstream oss;
    oss << "scroll_direction=" << scroll_direction_to_string(direction) << ";";
    oss << "unit=" << static_cast<int>(unit) << ";";
    oss << "amount=" << amount << ";";
    return oss.str();
}

UibcZoomEvent::UibcZoomEvent(const ISharePoint& focus_point, int8_t integer, uint8_t fraction)
    : focus(focus_point), integer_part(integer), fraction_part(fraction) {}

ENUM_UIBC_MESSAGE_TYPE UibcZoomEvent::get_message_type() const {
    return ENUM_UIBC_MESSAGE_TYPE::GENERIC_ZOOM;
}

std::string UibcZoomEvent::serialize_payload() const {
    std::ostringstream oss;
    oss << "focus_x=" << focus.get_x() << ";";
    oss << "focus_y=" << focus.get_y() << ";";
    oss << "integer_part=" << static_cast<int>(integer_part) << ";";
    oss << "fraction_part=" << static_cast<int>(fraction_part) << ";";
    return oss.str();
}

UibcRotateEvent::UibcRotateEvent(int8_t integer, uint8_t fraction)
    : integer_part(integer), fraction_part(fraction) {}

ENUM_UIBC_MESSAGE_TYPE UibcRotateEvent::get_message_type() const {
    return ENUM_UIBC_MESSAGE_TYPE::GENERIC_ROTATE;
}

std::string UibcRotateEvent::serialize_payload() const {
    std::ostringstream oss;
    oss << "integer_part=" << static_cast<int>(integer_part) << ";";
    oss << "fraction_part=" << static_cast<int>(fraction_part) << ";";
    return oss.str();
}

UibcMultiTouchEvent::UibcMultiTouchEvent(uint16_t in_width, uint16_t in_height, uint16_t in_timestamp, const std::vector<IShareTouchContact>& in_contacts)
    : width(in_width), height(in_height), timestamp(in_timestamp), contacts(in_contacts) {}

ENUM_UIBC_MESSAGE_TYPE UibcMultiTouchEvent::get_message_type() const {
    return ENUM_UIBC_MESSAGE_TYPE::HID_MULTI_TOUCH;
}

std::string UibcMultiTouchEvent::serialize_payload() const {
    std::ostringstream oss;
    oss << "width=" << width << ";";
    oss << "height=" << height << ";";
    oss << "timestamp=" << timestamp << ";";
    oss << "contacts=" << contacts_to_string(contacts) << ";";
    return oss.str();
}

IShareUibcRequest::IShareUibcRequest(std::shared_ptr<IShareUibcEvent> command_in)
    : _command(std::move(command_in)) {
    _signal_type = ENUM_MIRACAST_UIBC_SIGNAL_TYPE;
}

std::string IShareUibcRequest::serialize() const {
    std::ostringstream oss;
    oss << "version=1;";
    oss << "type=" << message_type_to_string(_command->get_message_type()) << ";";
    oss << _command->serialize_payload();
    return oss.str();
}

const IShareUibcEvent& IShareUibcRequest::command() const {
    return *_command;
}

IShareUibcRequest::shared IShareScreenUibc::make_touch_request(ENUM_UIBC_TOUCH_EVENT_TYPE type, const std::vector<ISharePoint>& points) {
    return std::make_shared<IShareUibcRequest>(std::make_shared<UibcTouchEvent>(type, points));
}

IShareUibcRequest::shared IShareScreenUibc::make_key_request(ENUM_UIBC_KEY_EVENT_TYPE type, uint16_t key_one, uint16_t key_two, ENUM_UIBC_KEY_MODIFIER modifier) {
    return std::make_shared<IShareUibcRequest>(std::make_shared<UibcKeyEvent>(type, key_one, key_two, modifier));
}

IShareUibcRequest::shared IShareScreenUibc::make_mouse_request(ENUM_UIBC_MOUSE_EVENT_TYPE type, uint16_t abs_x, uint16_t abs_y, int8_t wheel) {
    return std::make_shared<IShareUibcRequest>(std::make_shared<UibcMouseEvent>(type, abs_x, abs_y, wheel));
}

IShareUibcRequest::shared IShareScreenUibc::make_scroll_request(ENUM_UIBC_SCROLL_DIRECTION direction, uint8_t unit, int16_t amount) {
    return std::make_shared<IShareUibcRequest>(std::make_shared<UibcScrollEvent>(direction, unit, amount));
}

IShareUibcRequest::shared IShareScreenUibc::make_zoom_request(const ISharePoint& focus, int8_t integer_part, uint8_t fraction_part) {
    return std::make_shared<IShareUibcRequest>(std::make_shared<UibcZoomEvent>(focus, integer_part, fraction_part));
}

IShareUibcRequest::shared IShareScreenUibc::make_rotate_request(int8_t integer_part, uint8_t fraction_part) {
    return std::make_shared<IShareUibcRequest>(std::make_shared<UibcRotateEvent>(integer_part, fraction_part));
}

IShareUibcRequest::shared IShareScreenUibc::make_multi_touch_request(uint16_t width, uint16_t height, uint16_t timestamp, const std::vector<IShareTouchContact>& contacts) {
    return std::make_shared<IShareUibcRequest>(std::make_shared<UibcMultiTouchEvent>(width, height, timestamp, contacts));
}

} // namespace ISHARE_SDK
