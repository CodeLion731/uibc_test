#ifndef ISHARE_UIBC_TYPES_H
#define ISHARE_UIBC_TYPES_H

#include "ishare_utils.h"
#include <cstdint>
#include <memory>
#include <vector>

namespace ISHARE_SDK {

/**
 * @brief UIBC transport category negotiated during RTSP.
 */
enum class LIBISHARE_UTILS_EXPORT_API ENUM_UIBC_CATEGORY : uint8_t {
    UIBC_GENERIC = 0,
    UIBC_HIDC = 1
};

/**
 * @brief UIBC message kinds carried through the interface.
 */
enum class LIBISHARE_UTILS_EXPORT_API ENUM_UIBC_MESSAGE_TYPE : uint8_t {
    GENERIC_TOUCH = 0,
    GENERIC_KEY = 1,
    GENERIC_ZOOM = 2,
    GENERIC_SCROLL = 3,
    GENERIC_ROTATE = 4,
    MOUSE = 5,
    HID_KEYBOARD = 6,
    HID_MULTI_TOUCH = 7,
    HID_MULTI_TOUCH_FEATURE = 8
};

/**
 * @brief Touch actions expressed as DOWN/UP/MOVE.
 */
enum class LIBISHARE_UTILS_EXPORT_API ENUM_UIBC_TOUCH_EVENT_TYPE : uint8_t {
    DOWN = 0,
    UP = 1,
    MOVE = 2
};

enum class LIBISHARE_UTILS_EXPORT_API ENUM_UIBC_KEY_EVENT_TYPE : uint8_t {
    DOWN = 0,
    UP = 1
};

enum class LIBISHARE_UTILS_EXPORT_API ENUM_UIBC_MOUSE_EVENT_TYPE : uint8_t {
    LEFT_DOWN = 0,
    LEFT_UP = 1,
    MIDDLE_DOWN = 2,
    MIDDLE_UP = 3,
    RIGHT_DOWN = 4,
    RIGHT_UP = 5,
    MOVE = 6,
    WHEEL = 7
};

enum class LIBISHARE_UTILS_EXPORT_API ENUM_UIBC_KEY_MODIFIER : uint8_t {
    NONE = 0,
    SHIFT = 1,
    CTRL = 2,
    ALT = 3
};

enum class LIBISHARE_UTILS_EXPORT_API ENUM_UIBC_SCROLL_DIRECTION : uint8_t {
    VERTICAL = 0,
    HORIZONTAL = 1
};

/**
 * @brief Simple point helper used by multiple UIBC payloads.
 */
// 点结构
class LIBISHARE_UTILS_EXPORT_API ISharePoint {
public:
    using shared = std::shared_ptr<ISharePoint>;

    ISharePoint();
    virtual ~ISharePoint();

    void set_x(std::int32_t x);
    std::int32_t get_x() const;

    void set_y(std::int32_t y);
    std::int32_t get_y() const;

protected:
    std::int32_t _x;
    std::int32_t _y;
};

inline ISharePoint::ISharePoint() : _x(0), _y(0) {}

inline ISharePoint::~ISharePoint() = default;

inline void ISharePoint::set_x(std::int32_t x) {
    _x = x;
}

inline std::int32_t ISharePoint::get_x() const {
    return _x;
}

inline void ISharePoint::set_y(std::int32_t y) {
    _y = y;
}

inline std::int32_t ISharePoint::get_y() const {
    return _y;
}

// Optional keypad-specific key codes (Qt::KeypadModifier aware) shared across layers.
LIBISHARE_UTILS_EXPORT_API constexpr uint16_t UIBC_KP_DIVIDE = 0x0140;
LIBISHARE_UTILS_EXPORT_API constexpr uint16_t UIBC_KP_MULTIPLY = 0x0141;
LIBISHARE_UTILS_EXPORT_API constexpr uint16_t UIBC_KP_MINUS = 0x0142;
LIBISHARE_UTILS_EXPORT_API constexpr uint16_t UIBC_KP_PLUS = 0x0143;
LIBISHARE_UTILS_EXPORT_API constexpr uint16_t UIBC_KP_ENTER = 0x0144;
LIBISHARE_UTILS_EXPORT_API constexpr uint16_t UIBC_KP_1 = 0x0150;
LIBISHARE_UTILS_EXPORT_API constexpr uint16_t UIBC_KP_2 = 0x0151;
LIBISHARE_UTILS_EXPORT_API constexpr uint16_t UIBC_KP_3 = 0x0152;
LIBISHARE_UTILS_EXPORT_API constexpr uint16_t UIBC_KP_4 = 0x0153;
LIBISHARE_UTILS_EXPORT_API constexpr uint16_t UIBC_KP_5 = 0x0154;
LIBISHARE_UTILS_EXPORT_API constexpr uint16_t UIBC_KP_6 = 0x0155;
LIBISHARE_UTILS_EXPORT_API constexpr uint16_t UIBC_KP_7 = 0x0156;
LIBISHARE_UTILS_EXPORT_API constexpr uint16_t UIBC_KP_8 = 0x0157;
LIBISHARE_UTILS_EXPORT_API constexpr uint16_t UIBC_KP_9 = 0x0158;
LIBISHARE_UTILS_EXPORT_API constexpr uint16_t UIBC_KP_0 = 0x0159;
LIBISHARE_UTILS_EXPORT_API constexpr uint16_t UIBC_KP_PERIOD = 0x015A;

/**
 * @brief Multi-touch contact payload.
 */
struct LIBISHARE_UTILS_EXPORT_API IShareTouchContact {
    uint8_t touch_id = 0;
    uint8_t touch_state = 0;
    ISharePoint point;
};

} // namespace ISHARE_SDK

#endif // ISHARE_UIBC_TYPES_H
