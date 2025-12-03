#include "../ishare_miracast_uibc.h"
#include "../ishare_screen_uibc.h"

#include <iostream>
#include <memory>
#include <vector>

#ifndef SPDDEBUG
#define SPDDEBUG(fmt, ...) std::cout << "[DBG] " << fmt << "\n"
#endif

#ifndef SPDWARN
#define SPDWARN(fmt, ...) std::cout << "[WRN] " << fmt << "\n"
#endif

using namespace ISHARE_SDK;

class MockNetTransport : public IShareNetTransport {
public:
    void send(const std::string& msg) override {
        SPDDEBUG("Mock transport send bytes={}", msg.size());
        _packets.push_back(msg);
    }

    std::vector<std::string> _packets;
};

// Minimal source that routes UIBC requests to IShareMiracastUibc using primitive arguments.
/**
 * @class IShareMiracastSource
 * @brief Minimal source stub to route UIBC requests to Miracast controller in tests.
 *
 * Receives interface-layer messages, filters by signal type, and dispatches to
 * IShareMiracastUibc using primitive arguments.
 *
 * @author Matt
 * @date   2025-11-26
 */
class IShareMiracastSource {
public:
    explicit IShareMiracastSource(std::shared_ptr<IShareMiracastUibc> uibc) : _uibc(std::move(uibc)) {}

    /**
     * @brief Entry point mimicking interface-layer send_message.
     * @param message Incoming request message.
     */
    void send_message(const std::shared_ptr<IShareRequestMessage>& message) {
        if (!message || message->_signal_type != ENUM_MIRACAST_UIBC_SIGNAL_TYPE) {
            SPDDEBUG("MiracastSource ignore non-UIBC message");
            return;
        }
        auto uibc_req = std::dynamic_pointer_cast<IShareUibcRequest>(message);
        if (!uibc_req) {
            SPDWARN("MiracastSource receive unknown UIBC request");
            return;
        }
        handle_uibc_event(uibc_req->command());
    }

    /**
     * @brief Dispatch a concrete UIBC command to the Miracast controller.
     * @param command Parsed UIBC event.
     */
    void handle_uibc_event(const IShareUibcEvent& command) {
        switch (command.get_message_type()) {
        case ENUM_UIBC_MESSAGE_TYPE::MOUSE: {
            const auto* payload = dynamic_cast<const UibcMouseEvent*>(&command);
            if (payload) {
                if (_uibc->get_category() == ENUM_UIBC_CATEGORY::UIBC_HIDC) {
                    int8_t xdiff = 0;
                    int8_t ydiff = 0;
                    if (_has_last_mouse) {
                        xdiff = static_cast<int8_t>(static_cast<int32_t>(payload->abs_x) - static_cast<int32_t>(_last_mouse_abs_x));
                        ydiff = static_cast<int8_t>(static_cast<int32_t>(payload->abs_y) - static_cast<int32_t>(_last_mouse_abs_y));
                    }
                    _last_mouse_abs_x = payload->abs_x;
                    _last_mouse_abs_y = payload->abs_y;
                    _has_last_mouse = true;
                    _uibc->send_hid_mouse(payload->event_type, xdiff, ydiff, payload->wheel_diff);
                } else {
                    if (payload->abs_x == 0 && payload->abs_y == 0) {
                        SPDWARN("Generic mouse needs absolute coordinates; got 0,0");
                    }
                    ISharePoint point;
                    point.set_x(payload->abs_x);
                    point.set_y(payload->abs_y);
                    std::vector<ISharePoint> points = { point };
                    ENUM_UIBC_TOUCH_EVENT_TYPE touch_event = ENUM_UIBC_TOUCH_EVENT_TYPE::MOVE;
                    if (payload->event_type == ENUM_UIBC_MOUSE_EVENT_TYPE::LEFT_DOWN) {
                        touch_event = ENUM_UIBC_TOUCH_EVENT_TYPE::DOWN;
                    } else if (payload->event_type == ENUM_UIBC_MOUSE_EVENT_TYPE::LEFT_UP) {
                        touch_event = ENUM_UIBC_TOUCH_EVENT_TYPE::UP;
                    } else if (payload->event_type == ENUM_UIBC_MOUSE_EVENT_TYPE::MOVE) {
                        touch_event = ENUM_UIBC_TOUCH_EVENT_TYPE::MOVE;
                    } else {
                        SPDWARN("Generic category ignores non-left mouse event_type {}", static_cast<int>(payload->event_type));
                    }
                    _uibc->send_generic_touch(touch_event, points);
                }
            }
            break;
        }
        case ENUM_UIBC_MESSAGE_TYPE::HID_KEYBOARD: {
            const auto* payload = dynamic_cast<const UibcKeyEvent*>(&command);
            if (payload) {
                _uibc->send_hid_keyboard(payload->event_type, payload->modifier, payload->key_one);
            }
            break;
        }
        case ENUM_UIBC_MESSAGE_TYPE::HID_MULTI_TOUCH: {
            const auto* payload = dynamic_cast<const UibcMultiTouchEvent*>(&command);
            if (payload) {
                _uibc->send_hid_multi_touch(payload->width, payload->height, payload->timestamp, payload->contacts);
            }
            break;
        }
        case ENUM_UIBC_MESSAGE_TYPE::GENERIC_TOUCH: {
            const auto* payload = dynamic_cast<const UibcTouchEvent*>(&command);
            if (payload) {
                _uibc->send_generic_touch(payload->event_type, payload->points);
            }
            break;
        }
        case ENUM_UIBC_MESSAGE_TYPE::GENERIC_KEY: {
            const auto* payload = dynamic_cast<const UibcKeyEvent*>(&command);
            if (payload) {
                _uibc->send_generic_key(payload->event_type, payload->key_one, payload->key_two);
            }
            break;
        }
        case ENUM_UIBC_MESSAGE_TYPE::GENERIC_SCROLL: {
            const auto* payload = dynamic_cast<const UibcScrollEvent*>(&command);
            if (payload) {
                _uibc->send_generic_scroll(payload->direction, payload->unit, payload->amount);
            }
            break;
        }
        case ENUM_UIBC_MESSAGE_TYPE::GENERIC_ZOOM: {
            const auto* payload = dynamic_cast<const UibcZoomEvent*>(&command);
            if (payload) {
                _uibc->send_generic_zoom(payload->focus, payload->integer_part, payload->fraction_part);
            }
            break;
        }
        case ENUM_UIBC_MESSAGE_TYPE::GENERIC_ROTATE: {
            const auto* payload = dynamic_cast<const UibcRotateEvent*>(&command);
            if (payload) {
                _uibc->send_generic_rotate(payload->integer_part, payload->fraction_part);
            }
            break;
        }
        default:
            SPDWARN("MiracastSource unsupported UIBC message");
            break;
        }
    }

private:
    std::shared_ptr<IShareMiracastUibc> _uibc;
    uint16_t _last_mouse_abs_x = 0;
    uint16_t _last_mouse_abs_y = 0;
    bool _has_last_mouse = false;
};

void run_miracast_uibc_demo() {
    auto transport = std::make_shared<MockNetTransport>();
    auto uibc = std::make_shared<IShareMiracastUibc>(transport);
    uibc->set_hid_type(0x0F); // enable keyboard/mouse/multitouch for test
    uibc->set_category(ENUM_UIBC_CATEGORY::UIBC_HIDC);
    uibc->send_hid_descriptors();

    IShareMiracastSource source(uibc);
    auto mouse_cmd = std::make_shared<UibcMouseEvent>(ENUM_UIBC_MOUSE_EVENT_TYPE::MOVE, 5, -5, 0);
    auto req = std::make_shared<IShareUibcRequest>(mouse_cmd);
    source.send_message(req);
}
