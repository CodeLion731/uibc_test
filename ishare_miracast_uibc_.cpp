#include "ishare_miracast_uibc.h"

#include <algorithm>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

#ifndef SPDDEBUG
#define SPDDEBUG(fmt, ...) do {} while (0)
#endif

#ifndef SPDWARN
#define SPDWARN(fmt, ...) do {} while (0)
#endif

namespace {

using namespace ISHARE_SDK;

constexpr uint8_t KEYBOARD_DOWN = 0;
constexpr uint8_t KEYBOARD_UP = 1;
constexpr uint8_t MODIFY_SHIFT = 1;
constexpr uint8_t MODIFY_CTRL = 2;
constexpr uint8_t MODIFY_ALT = 3;

constexpr size_t HIDC_INPUT_HEADER_LENGTH = 5;
constexpr size_t HIDC_INPUT_MOUSE_BODY_LENGTH = 6;
constexpr size_t HIDC_INPUT_MOUSE_TOTAL = HIDC_INPUT_HEADER_LENGTH + HIDC_INPUT_MOUSE_BODY_LENGTH;

constexpr size_t HIDC_INPUT_KEYBOARD_BODY_LENGTH = 1 + 1 + 1 + ISHARE_SDK::IShareMiracastUibc::MAX_KEYBOARD_REPORT;
constexpr size_t HIDC_INPUT_KEYBOARD_TOTAL = HIDC_INPUT_HEADER_LENGTH + HIDC_INPUT_KEYBOARD_BODY_LENGTH;

constexpr uint8_t HIDC_INPUT_MULTITOUCH_FINGERS = 10;
constexpr size_t HIDC_INPUT_MULTITOUCH_BODY_LENGTH = 1 + 6 * HIDC_INPUT_MULTITOUCH_FINGERS + 3;
constexpr size_t HIDC_INPUT_MULTITOUCH_TOTAL = HIDC_INPUT_HEADER_LENGTH + HIDC_INPUT_MULTITOUCH_BODY_LENGTH;

constexpr size_t HIDC_INPUT_MULTITOUCH_FEATURE_BODY_LENGTH = 1 + 2;
constexpr size_t HIDC_INPUT_MULTITOUCH_FEATURE_TOTAL = HIDC_INPUT_HEADER_LENGTH + HIDC_INPUT_MULTITOUCH_FEATURE_BODY_LENGTH;

// Mapping from Qt::Key values (UTF-16/Qt codes) to HID usage codes.
const std::map<uint16_t, uint8_t> kKeyboardToHidMap = {
    // Letters A-Z
    {0x41, 0x04}, {0x42, 0x05}, {0x43, 0x06}, {0x44, 0x07}, {0x45, 0x08},
    {0x46, 0x09}, {0x47, 0x0A}, {0x48, 0x0B}, {0x49, 0x0C}, {0x4A, 0x0D},
    {0x4B, 0x0E}, {0x4C, 0x0F}, {0x4D, 0x10}, {0x4E, 0x11}, {0x4F, 0x12},
    {0x50, 0x13}, {0x51, 0x14}, {0x52, 0x15}, {0x53, 0x16}, {0x54, 0x17},
    {0x55, 0x18}, {0x56, 0x19}, {0x57, 0x1A}, {0x58, 0x1B}, {0x59, 0x1C},
    {0x5A, 0x1D},

    // Digits 0-9
    {0x30, 0x27}, {0x31, 0x1E}, {0x32, 0x1F}, {0x33, 0x20}, {0x34, 0x21},
    {0x35, 0x22}, {0x36, 0x23}, {0x37, 0x24}, {0x38, 0x25}, {0x39, 0x26},

    // Control keys
    {0x01000030, 0x2A}, // Backspace (Qt::Key_Backspace)
    {0x01000001, 0x2B}, // Tab (Qt::Key_Tab)
    {0x01000005, 0x28}, // Enter (Qt::Key_Enter/Return)
    {0x01000000, 0x29}, // Escape (Qt::Key_Escape)
    {0x20, 0x2C},       // Space

    // Function keys F1-F12
    {0x01000030 + 1, 0x3A}, {0x01000030 + 2, 0x3B}, {0x01000030 + 3, 0x3C},
    {0x01000030 + 4, 0x3D}, {0x01000030 + 5, 0x3E}, {0x01000030 + 6, 0x3F},
    {0x01000030 + 7, 0x40}, {0x01000030 + 8, 0x41}, {0x01000030 + 9, 0x42},
    {0x01000030 + 10, 0x43}, {0x01000030 + 11, 0x44}, {0x01000030 + 12, 0x45},

    // Navigation arrows: Left, Right, Up, Down
    {0x01000012, 0x50}, {0x01000014, 0x4F}, {0x01000013, 0x52}, {0x01000015, 0x51},

    // Navigation/editing: Insert, Home, End, PageUp, PageDown
    {0x01000006, 0x49}, {0x01000016, 0x4A}, {0x01000017, 0x4D}, {0x01000011, 0x4B}, {0x01000010, 0x4E},

    // Locks: CapsLock, NumLock, ScrollLock
    {0x01000024, 0x39}, {0x01000025, 0x53}, {0x01000026, 0x47},

    // Keypad digits and operators (expect Qt::KeypadModifier in UI layer)
    {UIBC_KP_0, 0x62}, {UIBC_KP_1, 0x59}, {UIBC_KP_2, 0x5A}, {UIBC_KP_3, 0x5B}, {UIBC_KP_4, 0x5C},
    {UIBC_KP_5, 0x5D}, {UIBC_KP_6, 0x5E}, {UIBC_KP_7, 0x5F}, {UIBC_KP_8, 0x60}, {UIBC_KP_9, 0x61},
    {UIBC_KP_PERIOD, 0x63}, {UIBC_KP_DIVIDE, 0x54}, {UIBC_KP_MULTIPLY, 0x55},
    {UIBC_KP_MINUS, 0x56}, {UIBC_KP_PLUS, 0x57}, {UIBC_KP_ENTER, 0x58},

    // Delete
    {0x01000003, 0x4C},

    // Symbols on the main block
    {0x2D, 0x2D}, {0x3D, 0x2E}, {0x5B, 0x2F}, {0x5D, 0x30}, {0x5C, 0x31},
    {0x3B, 0x33}, {0x27, 0x34}, {0x60, 0x35}, {0x2C, 0x36}, {0x2E, 0x37}, {0x2F, 0x38}
};

const std::vector<uint8_t> kMultiTouchDescriptor = {
    0x05, 0x0D,        // Usage Page (Digitizer)
    0x09, 0x04,        // Usage (Touch Screen)
    0xA1, 0x01,        // Collection (Application)
    0x85, 0x13,        //   Report ID (19)
    0x05, 0x0D,        //   Usage Page (Digitizer)
    0x09, 0x22,        //   Usage (Finger)
    0xA1, 0x02,        //   Collection (Logical)
    0x15, 0x00,        //     Logical Minimum (0)
    0x25, 0x01,        //     Logical Maximum (1)
    0x35, 0x00,        //     Physical Minimum (0)
    0x45, 0x00,        //     Physical Maximum (0)
    0x55, 0x00,        //     Unit Exponent (0)
    0x65, 0x00,        //     Unit (None)
    0x75, 0x01,        //     Report Size (1)
    0x95, 0x01,        //     Report Count (1)
    0x09, 0x42,        //     Usage (Tip Switch)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x95, 0x07,        //     Report Count (7)
    0x81, 0x03,        //     Input (Const,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x75, 0x08,        //     Report Size (8)
    0x95, 0x01,        //     Report Count (1)
    0x05, 0x0D,        //     Usage Page (Digitizer)
    0x09, 0x51,        //     Usage (0x51)
    0x26, 0x63, 0x00,  //     Logical Maximum (99)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x75, 0x10,        //     Report Size (16)
    0x55, 0x0E,        //     Unit Exponent (-2)
    0x65, 0x11,        //     Unit (System: SI Linear, Length: Centimeter)
    0x27, 0xFF, 0x7F, 0x00, 0x00,  //     Logical Maximum (32766)
    0x46, 0x40, 0x06,  //     Physical Maximum (1600)
    0x05, 0x01,        //     Usage Page (Generic Desktop Ctrls)
    0x09, 0x30,        //     Usage (X)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x46, 0x84, 0x03,  //     Physical Maximum (900)
    0x05, 0x01,        //     Usage Page (Generic Desktop Ctrls)
    0x09, 0x31,        //     Usage (Y)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0xC0,              //   End Collection
    0x05, 0x0D,        //   Usage Page (Digitizer)
    0x09, 0x22,        //   Usage (Finger)
    0xA1, 0x02,        //   Collection (Logical)
    0x15, 0x00,        //     Logical Minimum (0)
    0x25, 0x01,        //     Logical Maximum (1)
    0x35, 0x00,        //     Physical Minimum (0)
    0x45, 0x00,        //     Physical Maximum (0)
    0x55, 0x00,        //     Unit Exponent (0)
    0x65, 0x00,        //     Unit (None)
    0x75, 0x01,        //     Report Size (1)
    0x95, 0x01,        //     Report Count (1)
    0x09, 0x42,        //     Usage (Tip Switch)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x95, 0x07,        //     Report Count (7)
    0x81, 0x03,        //     Input (Const,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x75, 0x08,        //     Report Size (8)
    0x95, 0x01,        //     Report Count (1)
    0x05, 0x0D,        //     Usage Page (Digitizer)
    0x09, 0x51,        //     Usage (0x51)
    0x26, 0x63, 0x00,  //     Logical Maximum (99)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x75, 0x10,        //     Report Size (16)
    0x55, 0x0E,        //     Unit Exponent (-2)
    0x65, 0x11,        //     Unit (System: SI Linear, Length: Centimeter)
    0x27, 0xFF, 0x7F, 0x00, 0x00,  //     Logical Maximum (32766)
    0x46, 0x40, 0x06,  //     Physical Maximum (1600)
    0x05, 0x01,        //     Usage Page (Generic Desktop Ctrls)
    0x09, 0x30,        //     Usage (X)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x46, 0x84, 0x03,  //     Physical Maximum (900)
    0x05, 0x01,        //     Usage Page (Generic Desktop Ctrls)
    0x09, 0x31,        //     Usage (Y)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0xC0,              //   End Collection
    0x05, 0x0D,        //   Usage Page (Digitizer)
    0x09, 0x22,        //   Usage (Finger)
    0xA1, 0x02,        //   Collection (Logical)
    0x15, 0x00,        //     Logical Minimum (0)
    0x25, 0x01,        //     Logical Maximum (1)
    0x35, 0x00,        //     Physical Minimum (0)
    0x45, 0x00,        //     Physical Maximum (0)
    0x55, 0x00,        //     Unit Exponent (0)
    0x65, 0x00,        //     Unit (None)
    0x75, 0x01,        //     Report Size (1)
    0x95, 0x01,        //     Report Count (1)
    0x09, 0x42,        //     Usage (Tip Switch)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x95, 0x07,        //     Report Count (7)
    0x81, 0x03,        //     Input (Const,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x75, 0x08,        //     Report Size (8)
    0x95, 0x01,        //     Report Count (1)
    0x05, 0x0D,        //     Usage Page (Digitizer)
    0x09, 0x51,        //     Usage (0x51)
    0x26, 0x63, 0x00,  //     Logical Maximum (99)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x75, 0x10,        //     Report Size (16)
    0x55, 0x0E,        //     Unit Exponent (-2)
    0x65, 0x11,        //     Unit (System: SI Linear, Length: Centimeter)
    0x27, 0xFF, 0x7F, 0x00, 0x00,  //     Logical Maximum (32766)
    0x46, 0x40, 0x06,  //     Physical Maximum (1600)
    0x05, 0x01,        //     Usage Page (Generic Desktop Ctrls)
    0x09, 0x30,        //     Usage (X)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x46, 0x84, 0x03,  //     Physical Maximum (900)
    0x05, 0x01,        //     Usage Page (Generic Desktop Ctrls)
    0x09, 0x31,        //     Usage (Y)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0xC0,              //   End Collection
    0x05, 0x0D,        //   Usage Page (Digitizer)
    0x09, 0x22,        //   Usage (Finger)
    0xA1, 0x02,        //   Collection (Logical)
    0x15, 0x00,        //     Logical Minimum (0)
    0x25, 0x01,        //     Logical Maximum (1)
    0x35, 0x00,        //     Physical Minimum (0)
    0x45, 0x00,        //     Physical Maximum (0)
    0x55, 0x00,        //     Unit Exponent (0)
    0x65, 0x00,        //     Unit (None)
    0x75, 0x01,        //     Report Size (1)
    0x95, 0x01,        //     Report Count (1)
    0x09, 0x42,        //     Usage (Tip Switch)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x95, 0x07,        //     Report Count (7)
    0x81, 0x03,        //     Input (Const,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x75, 0x08,        //     Report Size (8)
    0x95, 0x01,        //     Report Count (1)
    0x05, 0x0D,        //     Usage Page (Digitizer)
    0x09, 0x51,        //     Usage (0x51)
    0x26, 0x63, 0x00,  //     Logical Maximum (99)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x75, 0x10,        //     Report Size (16)
    0x55, 0x0E,        //     Unit Exponent (-2)
    0x65, 0x11,        //     Unit (System: SI Linear, Length: Centimeter)
    0x27, 0xFF, 0x7F, 0x00, 0x00,  //     Logical Maximum (32766)
    0x46, 0x40, 0x06,  //     Physical Maximum (1600)
    0x05, 0x01,        //     Usage Page (Generic Desktop Ctrls)
    0x09, 0x30,        //     Usage (X)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x46, 0x84, 0x03,  //     Physical Maximum (900)
    0x05, 0x01,        //     Usage Page (Generic Desktop Ctrls)
    0x09, 0x31,        //     Usage (Y)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0xC0,              //   End Collection
    0x05, 0x0D,        //   Usage Page (Digitizer)
    0x09, 0x22,        //   Usage (Finger)
    0xA1, 0x02,        //   Collection (Logical)
    0x15, 0x00,        //     Logical Minimum (0)
    0x25, 0x01,        //     Logical Maximum (1)
    0x35, 0x00,        //     Physical Minimum (0)
    0x45, 0x00,        //     Physical Maximum (0)
    0x55, 0x00,        //     Unit Exponent (0)
    0x65, 0x00,        //     Unit (None)
    0x75, 0x01,        //     Report Size (1)
    0x95, 0x01,        //     Report Count (1)
    0x09, 0x42,        //     Usage (Tip Switch)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x95, 0x07,        //     Report Count (7)
    0x81, 0x03,        //     Input (Const,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x75, 0x08,        //     Report Size (8)
    0x95, 0x01,        //     Report Count (1)
    0x05, 0x0D,        //     Usage Page (Digitizer)
    0x09, 0x51,        //     Usage (0x51)
    0x26, 0x63, 0x00,  //     Logical Maximum (99)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x75, 0x10,        //     Report Size (16)
    0x55, 0x0E,        //     Unit Exponent (-2)
    0x65, 0x11,        //     Unit (System: SI Linear, Length: Centimeter)
    0x27, 0xFF, 0x7F, 0x00, 0x00,  //     Logical Maximum (32766)
    0x46, 0x40, 0x06,  //     Physical Maximum (1600)
    0x05, 0x01,        //     Usage Page (Generic Desktop Ctrls)
    0x09, 0x30,        //     Usage (X)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x46, 0x84, 0x03,  //     Physical Maximum (900)
    0x05, 0x01,        //     Usage Page (Generic Desktop Ctrls)
    0x09, 0x31,        //     Usage (Y)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0xC0,              //   End Collection
    0x05, 0x0D,        //   Usage Page (Digitizer)
    0x09, 0x22,        //   Usage (Finger)
    0xA1, 0x02,        //   Collection (Logical)
    0x15, 0x00,        //     Logical Minimum (0)
    0x25, 0x01,        //     Logical Maximum (1)
    0x35, 0x00,        //     Physical Minimum (0)
    0x45, 0x00,        //     Physical Maximum (0)
    0x55, 0x00,        //     Unit Exponent (0)
    0x65, 0x00,        //     Unit (None)
    0x75, 0x01,        //     Report Size (1)
    0x95, 0x01,        //     Report Count (1)
    0x09, 0x42,        //     Usage (Tip Switch)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x95, 0x07,        //     Report Count (7)
    0x81, 0x03,        //     Input (Const,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x75, 0x08,        //     Report Size (8)
    0x95, 0x01,        //     Report Count (1)
    0x05, 0x0D,        //     Usage Page (Digitizer)
    0x09, 0x51,        //     Usage (0x51)
    0x26, 0x63, 0x00,  //     Logical Maximum (99)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x75, 0x10,        //     Report Size (16)
    0x55, 0x0E,        //     Unit Exponent (-2)
    0x65, 0x11,        //     Unit (System: SI Linear, Length: Centimeter)
    0x27, 0xFF, 0x7F, 0x00, 0x00,  //     Logical Maximum (32766)
    0x46, 0x40, 0x06,  //     Physical Maximum (1600)
    0x05, 0x01,        //     Usage Page (Generic Desktop Ctrls)
    0x09, 0x30,        //     Usage (X)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x46, 0x84, 0x03,  //     Physical Maximum (900)
    0x05, 0x01,        //     Usage Page (Generic Desktop Ctrls)
    0x09, 0x31,        //     Usage (Y)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0xC0,              //   End Collection
    0x05, 0x0D,        //   Usage Page (Digitizer)
    0x09, 0x22,        //   Usage (Finger)
    0xA1, 0x02,        //   Collection (Logical)
    0x15, 0x00,        //     Logical Minimum (0)
    0x25, 0x01,        //     Logical Maximum (1)
    0x35, 0x00,        //     Physical Minimum (0)
    0x45, 0x00,        //     Physical Maximum (0)
    0x55, 0x00,        //     Unit Exponent (0)
    0x65, 0x00,        //     Unit (None)
    0x75, 0x01,        //     Report Size (1)
    0x95, 0x01,        //     Report Count (1)
    0x09, 0x42,        //     Usage (Tip Switch)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x95, 0x07,        //     Report Count (7)
    0x81, 0x03,        //     Input (Const,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x75, 0x08,        //     Report Size (8)
    0x95, 0x01,        //     Report Count (1)
    0x05, 0x0D,        //     Usage Page (Digitizer)
    0x09, 0x51,        //     Usage (0x51)
    0x26, 0x63, 0x00,  //     Logical Maximum (99)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x75, 0x10,        //     Report Size (16)
    0x55, 0x0E,        //     Unit Exponent (-2)
    0x65, 0x11,        //     Unit (System: SI Linear, Length: Centimeter)
    0x27, 0xFF, 0x7F, 0x00, 0x00,  //     Logical Maximum (32766)
    0x46, 0x40, 0x06,  //     Physical Maximum (1600)
    0x05, 0x01,        //     Usage Page (Generic Desktop Ctrls)
    0x09, 0x30,        //     Usage (X)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x46, 0x84, 0x03,  //     Physical Maximum (900)
    0x05, 0x01,        //     Usage Page (Generic Desktop Ctrls)
    0x09, 0x31,        //     Usage (Y)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0xC0,              //   End Collection
    0x05, 0x0D,        //   Usage Page (Digitizer)
    0x09, 0x22,        //   Usage (Finger)
    0xA1, 0x02,        //   Collection (Logical)
    0x15, 0x00,        //     Logical Minimum (0)
    0x25, 0x01,        //     Logical Maximum (1)
    0x35, 0x00,        //     Physical Minimum (0)
    0x45, 0x00,        //     Physical Maximum (0)
    0x55, 0x00,        //     Unit Exponent (0)
    0x65, 0x00,        //     Unit (None)
    0x75, 0x01,        //     Report Size (1)
    0x95, 0x01,        //     Report Count (1)
    0x09, 0x42,        //     Usage (Tip Switch)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x95, 0x07,        //     Report Count (7)
    0x81, 0x03,        //     Input (Const,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x75, 0x08,        //     Report Size (8)
    0x95, 0x01,        //     Report Count (1)
    0x05, 0x0D,        //     Usage Page (Digitizer)
    0x09, 0x51,        //     Usage (0x51)
    0x26, 0x63, 0x00,  //     Logical Maximum (99)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x75, 0x10,        //     Report Size (16)
    0x55, 0x0E,        //     Unit Exponent (-2)
    0x65, 0x11,        //     Unit (System: SI Linear, Length: Centimeter)
    0x27, 0xFF, 0x7F, 0x00, 0x00,  //     Logical Maximum (32766)
    0x46, 0x40, 0x06,  //     Physical Maximum (1600)
    0x05, 0x01,        //     Usage Page (Generic Desktop Ctrls)
    0x09, 0x30,        //     Usage (X)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x46, 0x84, 0x03,  //     Physical Maximum (900)
    0x05, 0x01,        //     Usage Page (Generic Desktop Ctrls)
    0x09, 0x31,        //     Usage (Y)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0xC0,              //   End Collection
    0x05, 0x0D,        //   Usage Page (Digitizer)
    0x09, 0x22,        //   Usage (Finger)
    0xA1, 0x02,        //   Collection (Logical)
    0x15, 0x00,        //     Logical Minimum (0)
    0x25, 0x01,        //     Logical Maximum (1)
    0x35, 0x00,        //     Physical Minimum (0)
    0x45, 0x00,        //     Physical Maximum (0)
    0x55, 0x00,        //     Unit Exponent (0)
    0x65, 0x00,        //     Unit (None)
    0x75, 0x01,        //     Report Size (1)
    0x95, 0x01,        //     Report Count (1)
    0x09, 0x42,        //     Usage (Tip Switch)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x95, 0x07,        //     Report Count (7)
    0x81, 0x03,        //     Input (Const,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x75, 0x08,        //     Report Size (8)
    0x95, 0x01,        //     Report Count (1)
    0x05, 0x0D,        //     Usage Page (Digitizer)
    0x09, 0x51,        //     Usage (0x51)
    0x26, 0x63, 0x00,  //     Logical Maximum (99)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x75, 0x10,        //     Report Size (16)
    0x55, 0x0E,        //     Unit Exponent (-2)
    0x65, 0x11,        //     Unit (System: SI Linear, Length: Centimeter)
    0x27, 0xFF, 0x7F, 0x00, 0x00,  //     Logical Maximum (32766)
    0x46, 0x40, 0x06,  //     Physical Maximum (1600)
    0x05, 0x01,        //     Usage Page (Generic Desktop Ctrls)
    0x09, 0x30,        //     Usage (X)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x46, 0x84, 0x03,  //     Physical Maximum (900)
    0x05, 0x01,        //     Usage Page (Generic Desktop Ctrls)
    0x09, 0x31,        //     Usage (Y)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0xC0,              //   End Collection
    0x05, 0x0D,        //   Usage Page (Digitizer)
    0x09, 0x22,        //   Usage (Finger)
    0xA1, 0x02,        //   Collection (Logical)
    0x15, 0x00,        //     Logical Minimum (0)
    0x25, 0x01,        //     Logical Maximum (1)
    0x35, 0x00,        //     Physical Minimum (0)
    0x45, 0x00,        //     Physical Maximum (0)
    0x55, 0x00,        //     Unit Exponent (0)
    0x65, 0x00,        //     Unit (None)
    0x75, 0x01,        //     Report Size (1)
    0x95, 0x01,        //     Report Count (1)
    0x09, 0x42,        //     Usage (Tip Switch)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x95, 0x07,        //     Report Count (7)
    0x81, 0x03,        //     Input (Const,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x75, 0x08,        //     Report Size (8)
    0x95, 0x01,        //     Report Count (1)
    0x05, 0x0D,        //     Usage Page (Digitizer)
    0x09, 0x51,        //     Usage (0x51)
    0x26, 0x63, 0x00,  //     Logical Maximum (99)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x75, 0x10,        //     Report Size (16)
    0x55, 0x0E,        //     Unit Exponent (-2)
    0x65, 0x11,        //     Unit (System: SI Linear, Length: Centimeter)
    0x27, 0xFF, 0x7F, 0x00, 0x00,  //     Logical Maximum (32766)
    0x46, 0x40, 0x06,  //     Physical Maximum (1600)
    0x05, 0x01,        //     Usage Page (Generic Desktop Ctrls)
    0x09, 0x30,        //     Usage (X)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x46, 0x84, 0x03,  //     Physical Maximum (900)
    0x05, 0x01,        //     Usage Page (Generic Desktop Ctrls)
    0x09, 0x31,        //     Usage (Y)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0xC0,              //   End Collection
    0x05, 0x0D,        //   Usage Page (Digitizer)
    0x09, 0x54,        //   Usage (0x54)
    0x95, 0x01,        //   Report Count (1)
    0x75, 0x08,        //   Report Size (8)
    0x15, 0x00,        //   Logical Minimum (0)
    0x25, 0x63,        //   Logical Maximum (99)
    0x81, 0x02,        //   Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x55, 0x0C,        //   Unit Exponent (-4)
    0x66, 0x01, 0x10,  //   Unit (System: SI Linear, Time: Seconds)
    0x47, 0xFF, 0xFF, 0x00, 0x00,  //   Physical Maximum (65534)
    0x27, 0xFF, 0xFF, 0x00, 0x00,  //   Logical Maximum (65534)
    0x75, 0x10,        //   Report Size (16)
    0x95, 0x01,        //   Report Count (1)
    0x09, 0x56,        //   Usage (0x56)
    0x81, 0x02,        //   Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x05, 0x0D,        //   Usage Page (Digitizer)
    0x85, 0x12,        //   Report ID (18)
    0x09, 0x55,        //   Usage (0x55)
    0x95, 0x01,        //   Report Count (1)
    0x75, 0x10,        //   Report Size (16)
    0x15, 0x00,        //   Logical Minimum (0)
    0x26, 0x64, 0x00,  //   Logical Maximum (100)
    0xB1, 0x02,        //   Feature (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)
    0xC0               // End Collection
};

const std::vector<uint8_t> kMouseDescriptor = {
    0x05, 0x01,        // Usage Page (Generic Desktop Ctrls)
    0x09, 0x02,        // Usage (Mouse)
    0xA1, 0x01,        // Collection (Application)
    0x85, 0x28,        //   Report ID (40)
    0x09, 0x01,        //   Usage (Pointer)
    0xA1, 0x00,        //   Collection (Physical)
    0x05, 0x09,        //     Usage Page (Button)
    0x19, 0x01,        //     Usage Minimum (Button 1)
    0x29, 0x08,        //     Usage Maximum (Button 8)
    0x15, 0x00,        //     Logical Minimum (0)
    0x25, 0x01,        //     Logical Maximum (1)
    0x95, 0x08,        //     Report Count (8)
    0x75, 0x01,        //     Report Size (1)
    0x81, 0x02,        //     Input (Data,Var,Abs)
    0x05, 0x01,        //     Usage Page (Generic Desktop Ctrls)
    0x09, 0x30,        //     Usage (X)
    0x09, 0x31,        //     Usage (Y)
    0x09, 0x38,        //     Usage (Wheel)
    0x0A, 0x38, 0x02,  //     Usage (AC Pan)
    0x15, 0x81,        //     Logical Minimum (-127)
    0x25, 0x7F,        //     Logical Maximum (127)
    0x75, 0x08,        //     Report Size (8)
    0x95, 0x04,        //     Report Count (4)
    0x81, 0x06,        //     Input (Data,Var,Rel)
    0xC0,              //   End Collection
    0xC0               // End Collection
};

const std::vector<uint8_t> kKeyboardDescriptor = {
    0x05, 0x01,        // Usage Page (Generic Desktop Ctrls)
    0x09, 0x06,        // Usage (Keyboard)
    0xA1, 0x01,        // Collection (Application)
    0x85, 0x29,        //   Report ID (41)
    0x05, 0x07,        //   Usage Page (Keyboard/Keypad)
    0x19, 0xE0,        //   Usage Minimum (0xE0)
    0x29, 0xE7,        //   Usage Maximum (0xE7)
    0x15, 0x00,        //   Logical Minimum (0)
    0x25, 0x01,        //   Logical Maximum (1)
    0x75, 0x01,        //   Report Size (1)
    0x95, 0x08,        //   Report Count (8)
    0x81, 0x02,        //   Input (Data,Var,Abs)
    0x95, 0x01,        //   Report Count (1)
    0x75, 0x08,        //   Report Size (8)
    0x81, 0x03,        //   Input (Cnst,Var,Abs)
    0x95, 0x05,        //   Report Count (5)
    0x75, 0x01,        //   Report Size (1)
    0x05, 0x08,        //   Usage Page (LEDs)
    0x19, 0x01,        //   Usage Minimum (1)
    0x29, 0x05,        //   Usage Maximum (5)
    0x91, 0x02,        //   Output (Data,Var,Abs)
    0x95, 0x01,        //   Report Count (1)
    0x75, 0x03,        //   Report Size (3)
    0x91, 0x03,        //   Output (Cnst,Var,Abs)
    0x95, 0x06,        //   Report Count (6)
    0x75, 0x08,        //   Report Size (8)
    0x15, 0x00,        //   Logical Minimum (0)
    0x25, 0x65,        //   Logical Maximum (101)
    0x05, 0x07,        //   Usage Page (Keyboard/Keypad)
    0x19, 0x00,        //   Usage Minimum (0)
    0x29, 0x65,        //   Usage Maximum (101)
    0x81, 0x00,        //   Input (Data,Ary,Abs)
    0xC0               // End Collection
};

uint8_t keyboard_value_to_hid(uint16_t keyboard_value) {
    auto it = kKeyboardToHidMap.find(keyboard_value);
    if (it != kKeyboardToHidMap.end()) {
        return it->second;
    }
    return 0;
}

} // namespace

namespace ISHARE_SDK {

IShareMiracastUibc::IShareMiracastUibc(std::shared_ptr<IShareNetTransport> transport)
    : _transport(std::move(transport)) {
    _pending_keys.fill(0);
}

void IShareMiracastUibc::set_transport(std::shared_ptr<IShareNetTransport> transport) {
    std::lock_guard<std::mutex> lk(_mtx);
    _transport = std::move(transport);
}

void IShareMiracastUibc::set_enable(bool enable) {
    std::lock_guard<std::mutex> lk(_mtx);
    _enable = enable;
}

bool IShareMiracastUibc::get_enable() const {
    std::lock_guard<std::mutex> lk(_mtx);
    return _enable;
}

void IShareMiracastUibc::set_category(ENUM_UIBC_CATEGORY category) {
    std::lock_guard<std::mutex> lk(_mtx);
    _category = category;
}

ENUM_UIBC_CATEGORY IShareMiracastUibc::get_category() const {
    std::lock_guard<std::mutex> lk(_mtx);
    return _category;
}

void IShareMiracastUibc::set_hid_type(uint8_t hid_type_flags) {
    std::lock_guard<std::mutex> lk(_mtx);
    _hid_type_flags = hid_type_flags;
}

uint8_t IShareMiracastUibc::get_hid_type() const {
    std::lock_guard<std::mutex> lk(_mtx);
    return _hid_type_flags;
}

void IShareMiracastUibc::send_hid_descriptors() {
    std::lock_guard<std::mutex> lk(_mtx);
    if (!_transport) {
        SPDWARN("Skip sending descriptors because transport is null");
        return;
    }

    if (_hid_type_flags & HID_TYPE_FLAG_KEYBOARD) {
        send_descriptor(HID_TYPE_KEYBOARD, kKeyboardDescriptor);
    }
    if (_hid_type_flags & HID_TYPE_FLAG_MOUSE) {
        send_descriptor(HID_TYPE_MOUSE, kMouseDescriptor);
    }
    if (_hid_type_flags & HID_TYPE_FLAG_MULTITOUCH) {
        // Reset flag for a fresh capability announce on each UIBC session.
        _multi_touch_feature_sent = false;
        send_descriptor(HID_TYPE_MULTITOUCH, kMultiTouchDescriptor);
        if (!_multi_touch_feature_sent) {
            send_hid_multi_touch_feature(HIDC_INPUT_MULTITOUCH_FINGERS);
            _multi_touch_feature_sent = true;
        }
    }
}

void IShareMiracastUibc::send_hid_mouse(ENUM_UIBC_MOUSE_EVENT_TYPE event_type, int8_t xdiff, int8_t ydiff, int8_t wheel) {
    std::lock_guard<std::mutex> lk(_mtx);
    if (!_enable) {
        SPDDEBUG("UIBC disabled, drop hid mouse");
        return;
    }
    if (!_transport) {
        SPDWARN("UIBC transport is not set");
        return;
    }

    std::vector<uint8_t> body(HIDC_INPUT_MOUSE_TOTAL, 0);
    if (event_type == ENUM_UIBC_MOUSE_EVENT_TYPE::LEFT_DOWN) {
        _last_buttons |= 0x01;
    } else if (event_type == ENUM_UIBC_MOUSE_EVENT_TYPE::MIDDLE_DOWN) {
        _last_buttons |= 0x04;
    } else if (event_type == ENUM_UIBC_MOUSE_EVENT_TYPE::RIGHT_DOWN) {
        _last_buttons |= 0x02;
    } else if (event_type == ENUM_UIBC_MOUSE_EVENT_TYPE::LEFT_UP ||
               event_type == ENUM_UIBC_MOUSE_EVENT_TYPE::MIDDLE_UP ||
               event_type == ENUM_UIBC_MOUSE_EVENT_TYPE::RIGHT_UP) {
        _last_buttons = 0;
    }

    body[0] = 1;
    body[1] = 1;
    body[2] = 0;
    append_be16(body, static_cast<uint16_t>(HIDC_INPUT_MOUSE_BODY_LENGTH));
    body[5] = 0x28;
    body[6] = _last_buttons;
    body[7] = static_cast<uint8_t>(xdiff);
    body[8] = static_cast<uint8_t>(ydiff);
    body[9] = static_cast<uint8_t>(wheel);

    SPDDEBUG("Send HID mouse diff ({},{},{})", xdiff, ydiff, wheel);
    send_uibc_event(INPUT_HIDC, body);
}

// keyboardValue is UTF-16 value, convert to HID usage and send HIDC keyboard report
void IShareMiracastUibc::send_hid_keyboard(ENUM_UIBC_KEY_EVENT_TYPE event_type, ENUM_UIBC_KEY_MODIFIER modifier, uint16_t key_value) {
    std::lock_guard<std::mutex> lk(_mtx);
    if (!_enable) {
        SPDDEBUG("UIBC disabled, drop hid keyboard");
        return;
    }
    if (!_transport) {
        SPDWARN("UIBC transport is not set");
        return;
    }

    if (modifier == ENUM_UIBC_KEY_MODIFIER::SHIFT) {
        _shift_down = event_type == ENUM_UIBC_KEY_EVENT_TYPE::DOWN;
    } else if (modifier == ENUM_UIBC_KEY_MODIFIER::CTRL) {
        _ctrl_down = event_type == ENUM_UIBC_KEY_EVENT_TYPE::DOWN;
    } else if (modifier == ENUM_UIBC_KEY_MODIFIER::ALT) {
        _alt_down = event_type == ENUM_UIBC_KEY_EVENT_TYPE::DOWN;
    }

    if (event_type == ENUM_UIBC_KEY_EVENT_TYPE::DOWN) {
        for (auto& key : _pending_keys) {
            if (key == 0) {
                key = key_value;
                break;
            }
        }
    } else {
        for (auto& key : _pending_keys) {
            if (key == key_value) {
                key = 0;
            }
        }
    }

    std::vector<uint8_t> body(HIDC_INPUT_KEYBOARD_TOTAL, 0);
    body[0] = 1;
    body[1] = 0;
    body[2] = 0;
    append_be16(body, static_cast<uint16_t>(HIDC_INPUT_KEYBOARD_BODY_LENGTH));
    body[5] = 0x29;
    body[6] = 0;
    if (_shift_down) {
        body[6] |= 0x02;
    }
    if (_alt_down) {
        body[6] |= 0x04;
    }
    if (_ctrl_down) {
        body[6] |= 0x01;
    }
    body[7] = 0;

    size_t index = 8;
    for (auto key : _pending_keys) {
        if (key != 0 && index < body.size()) {
            uint8_t hid_code = keyboard_value_to_hid(key);
            if (hid_code != 0) {
                body[index] = hid_code;
                ++index;
            }
        }
    }

    SPDDEBUG("Send HID keyboard value {}, modifier {}", key_value, static_cast<int>(modifier));
    send_uibc_event(INPUT_HIDC, body);
}

/*
*  multiTouchMessage json格式
*  {
*       "fingers": 2, //最多支持10指触控
*       "timestamp": 6000,//相对值
*       "width": 1920,
*       "height": 1080,
*       "touch_data":[
*                {
*                   "touch_id": 0,
*                   "touch_state": 1, //1表示touch down，0表示touch up
*                   "x": 100,
*                   "y": 200
*                },
*                {
*                   "touch_id": 1,
*                   "touch_state": 1,
*                   "x": 150,
*                   "y": 250
*                }
*         ]
*  }
*/
void IShareMiracastUibc::send_hid_multi_touch(uint16_t width, uint16_t height, uint16_t timestamp, const std::vector<IShareTouchContact>& contacts) {
    std::lock_guard<std::mutex> lk(_mtx);
    if (!_enable) {
        SPDDEBUG("UIBC disabled, drop hid multi touch");
        return;
    }
    if (!_transport) {
        SPDWARN("UIBC transport is not set");
        return;
    }

    if (width == 0 || height == 0) {
        SPDWARN("Multi touch ignored because width or height is zero");
        return;
    }

    std::vector<uint8_t> body(HIDC_INPUT_MULTITOUCH_TOTAL, 0);
    body[0] = 1;
    body[1] = 3;
    body[2] = 0;
    append_be16(body, static_cast<uint16_t>(HIDC_INPUT_MULTITOUCH_BODY_LENGTH));
    body[5] = 0x13;

    const size_t max_contacts = std::min(static_cast<size_t>(HIDC_INPUT_MULTITOUCH_FINGERS), contacts.size());
    for (size_t i = 0; i < max_contacts; ++i) {
        const auto& touch = contacts[i];
        body[6 + 6 * i] = touch.touch_state;
        body[6 + 1 + 6 * i] = touch.touch_id;

        uint16_t logic_x = static_cast<uint16_t>(LOGICAL_MAXIMUM * touch.point.get_x() / width);
        uint16_t logic_y = static_cast<uint16_t>(LOGICAL_MAXIMUM * touch.point.get_y() / height);

        body[6 + 2 + 6 * i] = static_cast<uint8_t>(logic_x & 0xFF);
        body[6 + 3 + 6 * i] = static_cast<uint8_t>((logic_x >> 8) & 0xFF);
        body[6 + 4 + 6 * i] = static_cast<uint8_t>(logic_y & 0xFF);
        body[6 + 5 + 6 * i] = static_cast<uint8_t>((logic_y >> 8) & 0xFF);
    }

    body[HIDC_INPUT_MULTITOUCH_TOTAL - 3] = static_cast<uint8_t>(max_contacts);
    body[HIDC_INPUT_MULTITOUCH_TOTAL - 2] = static_cast<uint8_t>(timestamp & 0xFF);
    body[HIDC_INPUT_MULTITOUCH_TOTAL - 1] = static_cast<uint8_t>((timestamp >> 8) & 0xFF);

    SPDDEBUG("Send HID multi touch contacts {}", max_contacts);
    send_uibc_event(INPUT_HIDC, body);
}

void IShareMiracastUibc::send_hid_multi_touch_feature(uint8_t max_contacts) {
    std::lock_guard<std::mutex> lk(_mtx);
    if (!_enable) {
        SPDDEBUG("UIBC disabled, drop multi touch feature");
        return;
    }
    if (!_transport) {
        SPDWARN("UIBC transport is not set");
        return;
    }

    std::vector<uint8_t> body(HIDC_INPUT_MULTITOUCH_FEATURE_TOTAL, 0);
    body[0] = 1;
    body[1] = 3;
    body[2] = 0;
    append_be16(body, 3);
    body[5] = 0x12;
    body[6] = max_contacts & 0xFF;
    body[7] = static_cast<uint8_t>((max_contacts >> 8) & 0xFF);

    SPDDEBUG("Send HID multi touch feature {}", max_contacts);
    send_uibc_event(INPUT_HIDC, body);
    _multi_touch_feature_sent = true;
}

/* Generic Category
*/
/*
*  {
*      "input_type": 0, //GENERIC_TOUCH_DOWN/GENERIC_TOUCH_UP/GENERIC_TOUCH_MOVE
*      "fingers": 1, //最多支持10指触控
*      "touch_data" : [
*          {
*             "touch_id": 0,
*             "x" : 100,
*             "y" : 200
*          }
*       ]
*   }
*/
void IShareMiracastUibc::send_generic_touch(ENUM_UIBC_TOUCH_EVENT_TYPE event_type, const std::vector<ISharePoint>& points) {
    std::lock_guard<std::mutex> lk(_mtx);
    if (!_enable) {
        SPDDEBUG("UIBC disabled, drop generic touch");
        return;
    }
    if (!_transport) {
        SPDWARN("UIBC transport is not set");
        return;
    }

    const int32_t number_of_pointers = static_cast<int32_t>(points.size());
    //input_type(1) + Length(2) + Number of Pointers(1) + number_of_pointers*(Pointer ID(1) + x(2) + y(2))
    const int32_t packet_len = 3 + 1 + number_of_pointers * 5;
    std::vector<uint8_t> body(packet_len, 0);

    uint8_t input_type = 0;
    if (event_type == ENUM_UIBC_TOUCH_EVENT_TYPE::UP) {
        input_type = 1;
    } else if (event_type == ENUM_UIBC_TOUCH_EVENT_TYPE::MOVE) {
        input_type = 2;
    }

    body[0] = input_type & 0xFF;
    body[1] = static_cast<uint8_t>((packet_len >> 8) & 0xFF);
    body[2] = static_cast<uint8_t>(packet_len & 0xFF);
    body[3] = static_cast<uint8_t>(number_of_pointers & 0xFF);

    for (int i = 0; i < number_of_pointers; ++i) {
        const auto& point = points[i];
        body[4 + 5 * i] = static_cast<uint8_t>(i);
        body[4 + 1 + 5 * i] = static_cast<uint8_t>((point.get_x() >> 8) & 0xFF);
        body[4 + 2 + 5 * i] = static_cast<uint8_t>(point.get_x() & 0xFF);
        body[4 + 3 + 5 * i] = static_cast<uint8_t>((point.get_y() >> 8) & 0xFF);
        body[4 + 4 + 5 * i] = static_cast<uint8_t>(point.get_y() & 0xFF);
    }

    SPDDEBUG("Send generic touch count {}", number_of_pointers);
    send_uibc_event(INPUT_GENERIC, body);
}

/*
*  {
*      "input_type": 3, //GENERIC_KEY_DOWN/GENERIC_KEY_UP
*      "key_one" : 111,
*      "key_two" : 222,
*   }
*/
void IShareMiracastUibc::send_generic_key(ENUM_UIBC_KEY_EVENT_TYPE event_type, uint16_t key_one, uint16_t key_two) {
    std::lock_guard<std::mutex> lk(_mtx);
    if (!_enable) {
        SPDDEBUG("UIBC disabled, drop generic key");
        return;
    }
    if (!_transport) {
        SPDWARN("UIBC transport is not set");
        return;
    }
    //input_type(1) + Length(2) + Resever(1) + key_one(2) + key_two(2)
    const int32_t packet_len = 3 + 5;
    std::vector<uint8_t> body(packet_len, 0);

    uint8_t input_type = event_type == ENUM_UIBC_KEY_EVENT_TYPE::DOWN ? 3 : 4;
    body[0] = input_type;
    body[1] = static_cast<uint8_t>((packet_len >> 8) & 0xFF);
    body[2] = static_cast<uint8_t>(packet_len & 0xFF);
    body[3] = 0;

    body[4] = static_cast<uint8_t>((key_one >> 8) & 0xFF);
    body[5] = static_cast<uint8_t>(key_one & 0xFF);
    body[6] = static_cast<uint8_t>((key_two >> 8) & 0xFF);
    body[7] = static_cast<uint8_t>(key_two & 0xFF);

    SPDDEBUG("Send generic key one={} two={}", key_one, key_two);
    send_uibc_event(INPUT_GENERIC, body);
}

/*
*  {
*      "input_type": 5, //GENERIC_ZOOM
*      "x" : 111,
*      "y" : 222,
*      "integer_part": 1,
*      "fraction_part": 256, //The unit of the fractional part shall be 1/256,
*                            //and the sign of the fractional part is always positive.
*   }
*/
void IShareMiracastUibc::send_generic_zoom(const ISharePoint& focus, int8_t integer_part, uint8_t fraction_part) {
    std::lock_guard<std::mutex> lk(_mtx);
    if (!_enable) {
        SPDDEBUG("UIBC disabled, drop generic zoom");
        return;
    }
    if (!_transport) {
        SPDWARN("UIBC transport is not set");
        return;
    }

    const int32_t packet_len = 3 + 6;
    std::vector<uint8_t> body(packet_len, 0);

    body[0] = 5;
    body[1] = static_cast<uint8_t>((packet_len >> 8) & 0xFF);
    body[2] = static_cast<uint8_t>(packet_len & 0xFF);

    body[3] = static_cast<uint8_t>((focus.get_x() >> 8) & 0xFF);
    body[4] = static_cast<uint8_t>(focus.get_x() & 0xFF);
    body[5] = static_cast<uint8_t>((focus.get_y() >> 8) & 0xFF);
    body[6] = static_cast<uint8_t>(focus.get_y() & 0xFF);
    body[7] = static_cast<uint8_t>(integer_part);
    body[8] = static_cast<uint8_t>(fraction_part);

    SPDDEBUG("Send generic zoom integer {} fraction {}", integer_part, fraction_part);
    send_uibc_event(INPUT_GENERIC, body);
}

/*
*  {
*      "input_type": 6, //GENERIC_VERTICAL_SCROLL/GENERIC_HORIZONTAL_SCROLL
*      "unit" : 0, //0000 0000 01 00 0000(64)/0000 0000 0000 0000(0)
*      "direction" : 0,//0000 0000 00 1 0 0000(32)/0000 0000 0000 0000(0)
*      "amount_to_scroll": 1, //000 1 1111 1111 1111
*   }
*/
void IShareMiracastUibc::send_generic_scroll(ENUM_UIBC_SCROLL_DIRECTION direction, uint8_t unit, int16_t amount) {
    std::lock_guard<std::mutex> lk(_mtx);
    if (!_enable) {
        SPDDEBUG("UIBC disabled, drop generic scroll");
        return;
    }
    if (!_transport) {
        SPDWARN("UIBC transport is not set");
        return;
    }

    const int32_t packet_len = 3 + 2;
    std::vector<uint8_t> body(packet_len, 0);

    body[0] = direction == ENUM_UIBC_SCROLL_DIRECTION::HORIZONTAL ? 7 : 6;
    body[1] = static_cast<uint8_t>((packet_len >> 8) & 0xFF);
    body[2] = static_cast<uint8_t>(packet_len & 0xFF);

    body[3] = 0x00;
    body[4] = 0x00;

    // Follow UIBCManager layout: byte3 packs unit, direction, amount high bits; byte4 packs amount low bits

    body[3] = unit & 0xFF;
    uint8_t u8_directtion = direction == ENUM_UIBC_SCROLL_DIRECTION::HORIZONTAL ? 1 : 0;
    body[3] |= (u8_directtion & 0xFF);
    body[3] |= static_cast<uint8_t>((amount >> 8) & 0xFF);
    body[4] = static_cast<uint8_t>(amount & 0xFF);

    SPDDEBUG("Send generic scroll amount {}", amount);
    send_uibc_event(INPUT_GENERIC, body);
}

/*
*  {
*      "input_type": 8, //GENERIC_ROTATE
*      "integer_part" : 1,  //The signed integer portion of the amount to rotate in units in radians. A negative
*                           //number indicates to rotate clockwise; a positive number indicates to rotate
*                           //counter-clockwise
*      "fraction_part" : 256, //The unit of the fractional part shall be 1/256, and the sign of the fractional part is
*                             //always positive.
*   }
*/
void IShareMiracastUibc::send_generic_rotate(int8_t integer_part, uint8_t fraction_part) {
    std::lock_guard<std::mutex> lk(_mtx);
    if (!_enable) {
        SPDDEBUG("UIBC disabled, drop generic rotate");
        return;
    }
    if (!_transport) {
        SPDWARN("UIBC transport is not set");
        return;
    }

    const int32_t packet_len = 3 + 2;
    std::vector<uint8_t> body(packet_len, 0);

    body[0] = 8;
    body[1] = static_cast<uint8_t>((packet_len >> 8) & 0xFF);
    body[2] = static_cast<uint8_t>(packet_len & 0xFF);
    body[3] = static_cast<uint8_t>(integer_part);
    body[4] = static_cast<uint8_t>(fraction_part);

    SPDDEBUG("Send generic rotate integer {} fraction {}", integer_part, fraction_part);
    send_uibc_event(INPUT_GENERIC, body);
}

void IShareMiracastUibc::send_descriptor(uint8_t hid_type, const std::vector<uint8_t>& descriptor) {
    const int entire_len = 4 + 5 + static_cast<int>(descriptor.size());
    std::vector<uint8_t> payload(entire_len, 0);

    uint16_t header_first = 0x0100;
    payload[0] = static_cast<uint8_t>(header_first & 0xFF);
    payload[1] = static_cast<uint8_t>((header_first >> 8) & 0xFF);
    uint16_t len_be = to_be16(static_cast<uint16_t>(entire_len));
    payload[2] = static_cast<uint8_t>(len_be & 0xFF);
    payload[3] = static_cast<uint8_t>((len_be >> 8) & 0xFF);

    payload[4] = 1;
    payload[5] = hid_type;
    payload[6] = 1;
    uint16_t body_len_be = to_be16(static_cast<uint16_t>(descriptor.size()));
    payload[7] = static_cast<uint8_t>(body_len_be & 0xFF);
    payload[8] = static_cast<uint8_t>((body_len_be >> 8) & 0xFF);

    std::copy(descriptor.begin(), descriptor.end(), payload.begin() + 9);
    _transport->send(std::string(reinterpret_cast<const char*>(payload.data()), payload.size()));
}

void IShareMiracastUibc::send_uibc_event(uint8_t category, const std::vector<uint8_t>& body) {
    uint16_t padded_len = static_cast<uint16_t>(body.size() + 4);
    if (padded_len & 0x0001) {
        ++padded_len;
    }
    std::vector<uint8_t> packet(padded_len, 0);

    uint16_t header_first = category == INPUT_HIDC ? 0x0100 : 0x0000;
    packet[0] = static_cast<uint8_t>(header_first & 0xFF);
    packet[1] = static_cast<uint8_t>((header_first >> 8) & 0xFF);

    uint16_t len_be = to_be16(padded_len);
    packet[2] = static_cast<uint8_t>(len_be & 0xFF);
    packet[3] = static_cast<uint8_t>((len_be >> 8) & 0xFF);

    std::copy(body.begin(), body.end(), packet.begin() + 4);
    _transport->send(std::string(reinterpret_cast<const char*>(packet.data()), packet.size()));
}

uint16_t IShareMiracastUibc::to_be16(uint16_t value) {
    return static_cast<uint16_t>((value >> 8) | (value << 8));
}

void IShareMiracastUibc::append_be16(std::vector<uint8_t>& buffer, uint16_t value) {
    buffer[3] = static_cast<uint8_t>((value >> 8) & 0xFF);
    buffer[4] = static_cast<uint8_t>(value & 0xFF);
}

} // namespace ISHARE_SDK


