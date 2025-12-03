#include "../ishare_screen_uibc.h"

#include <iostream>
#include <memory>
#define QT_WIDGETS_LIB 1
#ifdef QT_WIDGETS_LIB
#include <QApplication>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QTouchDevice>
#include <QTouchEvent>
#include <QWheelEvent>
#endif

#ifndef SPDDEBUG
#define SPDDEBUG(fmt, ...) std::cout << "[DBG] " << fmt << "\n"
#endif

#ifndef SPDWARN
#define SPDWARN(fmt, ...) std::cout << "[WRN] " << fmt << "\n"
#endif

using namespace ISHARE_SDK;

// Fake channel that mimics UI->logic messaging in the app.
class FakeInterfaceChannel {
public:
    void send_message(const std::shared_ptr<IShareRequestMessage>& message) {
        if (!message) {
            SPDWARN("fake channel drop null message");
            return;
        }
        SPDDEBUG("fake channel send: name={}, signal={}, payload={}",
                 message->name(), message->_signal_type, message->serialize());
    }
};

#ifdef QT_WIDGETS_LIB
// Helpers to translate real Qt events into UIBC requests.
IShareUibcRequest::shared make_request_from_mouse(const QMouseEvent& ev) {
    ENUM_UIBC_MOUSE_EVENT_TYPE type = ENUM_UIBC_MOUSE_EVENT_TYPE::MOVE;
    if (ev.type() == QEvent::MouseButtonPress) {
        if (ev.button() == Qt::LeftButton) {
            type = ENUM_UIBC_MOUSE_EVENT_TYPE::LEFT_DOWN;
        } else if (ev.button() == Qt::RightButton) {
            type = ENUM_UIBC_MOUSE_EVENT_TYPE::RIGHT_DOWN;
        } else if (ev.button() == Qt::MiddleButton) {
            type = ENUM_UIBC_MOUSE_EVENT_TYPE::MIDDLE_DOWN;
        }
    } else if (ev.type() == QEvent::MouseButtonRelease) {
        if (ev.button() == Qt::LeftButton) {
            type = ENUM_UIBC_MOUSE_EVENT_TYPE::LEFT_UP;
        } else if (ev.button() == Qt::RightButton) {
            type = ENUM_UIBC_MOUSE_EVENT_TYPE::RIGHT_UP;
        } else if (ev.button() == Qt::MiddleButton) {
            type = ENUM_UIBC_MOUSE_EVENT_TYPE::MIDDLE_UP;
        }
    } else if (ev.type() == QEvent::MouseMove) {
        type = ENUM_UIBC_MOUSE_EVENT_TYPE::MOVE;
    }

    const QPoint pos = ev.pos();
    return IShareScreenUibc::make_mouse_request(type,
                                                static_cast<uint16_t>(pos.x()),
                                                static_cast<uint16_t>(pos.y()),
                                                0);
}

IShareUibcRequest::shared make_request_from_wheel(const QWheelEvent& ev) {
    // For wheel we map delta to a vertical scroll generic request.
    const int delta = ev.angleDelta().y();
    return IShareScreenUibc::make_scroll_request(ENUM_UIBC_SCROLL_DIRECTION::VERTICAL, 0, static_cast<int16_t>(delta));
}

IShareUibcRequest::shared make_request_from_key(const QKeyEvent& ev) {
    ENUM_UIBC_KEY_EVENT_TYPE type = ev.type() == QEvent::KeyPress
        ? ENUM_UIBC_KEY_EVENT_TYPE::DOWN
        : ENUM_UIBC_KEY_EVENT_TYPE::UP;

    ENUM_UIBC_KEY_MODIFIER mod = ENUM_UIBC_KEY_MODIFIER::NONE;
    if (ev.modifiers() & Qt::ShiftModifier) {
        mod = ENUM_UIBC_KEY_MODIFIER::SHIFT;
    } else if (ev.modifiers() & Qt::ControlModifier) {
        mod = ENUM_UIBC_KEY_MODIFIER::CTRL;
    } else if (ev.modifiers() & Qt::AltModifier) {
        mod = ENUM_UIBC_KEY_MODIFIER::ALT;
    }

    uint16_t key_value = static_cast<uint16_t>(ev.key());
    if (ev.modifiers() & Qt::KeypadModifier) {
        switch (ev.key()) {
        case Qt::Key_0: key_value = UIBC_KP_0; break;
        case Qt::Key_1: key_value = UIBC_KP_1; break;
        case Qt::Key_2: key_value = UIBC_KP_2; break;
        case Qt::Key_3: key_value = UIBC_KP_3; break;
        case Qt::Key_4: key_value = UIBC_KP_4; break;
        case Qt::Key_5: key_value = UIBC_KP_5; break;
        case Qt::Key_6: key_value = UIBC_KP_6; break;
        case Qt::Key_7: key_value = UIBC_KP_7; break;
        case Qt::Key_8: key_value = UIBC_KP_8; break;
        case Qt::Key_9: key_value = UIBC_KP_9; break;
        case Qt::Key_Period: key_value = UIBC_KP_PERIOD; break;
        case Qt::Key_Slash: key_value = UIBC_KP_DIVIDE; break;
        case Qt::Key_Asterisk: key_value = UIBC_KP_MULTIPLY; break;
        case Qt::Key_Minus: key_value = UIBC_KP_MINUS; break;
        case Qt::Key_Plus: key_value = UIBC_KP_PLUS; break;
        case Qt::Key_Enter: key_value = UIBC_KP_ENTER; break;
        default: break;
        }
    }

    return IShareScreenUibc::make_key_request(type, key_value, 0, mod);
}

IShareUibcRequest::shared make_request_from_touch(const QTouchEvent& ev) {
    std::vector<IShareTouchContact> contacts;
    for (const auto& tp : ev.touchPoints()) {
        IShareTouchContact contact;
        contact.touch_id = static_cast<uint8_t>(tp.id());
        contact.touch_state = tp.state() == Qt::TouchPointReleased ? 0 : 1;
        contact.point.set_x(static_cast<uint16_t>(tp.pos().x()));
        contact.point.set_y(static_cast<uint16_t>(tp.pos().y()));
        contacts.push_back(contact);
    }

    uint16_t width = 1920;
    uint16_t height = 1080;
    uint16_t timestamp = static_cast<uint16_t>(ev.timestamp() & 0xFFFF);
    auto cmd = std::make_shared<UibcMultiTouchEvent>(width, height, timestamp, contacts);
    return std::make_shared<IShareUibcRequest>(cmd);
}
#endif

// QtWidget-like UI harness that creates UIBC requests for tests.
class QtWidgetUibcHarness {
public:
    void simulate_touch(FakeInterfaceChannel& channel) {
        std::vector<ISharePoint> points;
        ISharePoint p1;
        p1.set_x(100);
        p1.set_y(200);
        points.push_back(p1);

        ISharePoint p2;
        p2.set_x(300);
        p2.set_y(400);
        points.push_back(p2);
        auto req = IShareScreenUibc::make_touch_request(ENUM_UIBC_TOUCH_EVENT_TYPE::DOWN, points);
        channel.send_message(req);
    }

    void simulate_key(FakeInterfaceChannel& channel) {
        auto req = IShareScreenUibc::make_key_request(ENUM_UIBC_KEY_EVENT_TYPE::DOWN, 'A', 0, ENUM_UIBC_KEY_MODIFIER::SHIFT);
        channel.send_message(req);
    }

    void simulate_scroll(FakeInterfaceChannel& channel) {
        auto req = IShareScreenUibc::make_scroll_request(ENUM_UIBC_SCROLL_DIRECTION::VERTICAL, 0, 120);
        channel.send_message(req);
    }

#ifdef QT_WIDGETS_LIB
    void simulate_qt_mouse(FakeInterfaceChannel& channel) {
        QMouseEvent press(QEvent::MouseButtonPress, QPoint(150, 250), Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
        channel.send_message(make_request_from_mouse(press));

        QMouseEvent move(QEvent::MouseMove, QPoint(200, 300), Qt::NoButton, Qt::NoButton, Qt::NoModifier);
        channel.send_message(make_request_from_mouse(move));

        QMouseEvent release(QEvent::MouseButtonRelease, QPoint(200, 300), Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
        channel.send_message(make_request_from_mouse(release));
    }

    void simulate_qt_key(FakeInterfaceChannel& channel) {
        QKeyEvent press(QEvent::KeyPress, Qt::Key_B, Qt::ShiftModifier);
        channel.send_message(make_request_from_key(press));
        QKeyEvent release(QEvent::KeyRelease, Qt::Key_B, Qt::ShiftModifier);
        channel.send_message(make_request_from_key(release));
    }

    void simulate_qt_wheel(FakeInterfaceChannel& channel) {
        QWheelEvent wheel(QPointF(300, 400), QPointF(300, 400), QPoint(0, 0), QPoint(0, 120), Qt::NoButton, Qt::NoModifier, Qt::ScrollUpdate, false);
        channel.send_message(make_request_from_wheel(wheel));
    }

    void simulate_qt_touch(FakeInterfaceChannel& channel) {
        QTouchDevice device;
        device.setType(QTouchDevice::TouchScreen);
        QList<QTouchEvent::TouchPoint> touchPoints;

        QTouchEvent::TouchPoint p1(0);
        p1.setState(Qt::TouchPointPressed);
        p1.setPos(QPointF(100, 150));
        p1.setScreenPos(QPointF(100, 150));
        touchPoints.push_back(p1);

        QTouchEvent touch(QEvent::TouchBegin, &device, Qt::NoModifier, Qt::TouchPointPressed, touchPoints);
        channel.send_message(make_request_from_touch(touch));
    }
#endif
};

void run_ui_layer_uibc_demo(int argc = 0, char** argv = nullptr) {
    FakeInterfaceChannel channel;
    QtWidgetUibcHarness harness;

#ifdef QT_WIDGETS_LIB
    QApplication app(argc, argv);
    harness.simulate_qt_mouse(channel);
    harness.simulate_qt_key(channel);
    harness.simulate_qt_wheel(channel);
    harness.simulate_qt_touch(channel);
#else
    harness.simulate_touch(channel);
    harness.simulate_key(channel);
    harness.simulate_scroll(channel);
#endif
}
