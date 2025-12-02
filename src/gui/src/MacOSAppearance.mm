#include "MacOSAppearance.h"

#ifdef Q_OS_MAC
#include <Foundation/Foundation.h>
#endif

bool macOSIsDarkMode() {
#ifdef Q_OS_MAC
    // 使用 Objective-C 检查 macOS 系统外观设置
    NSAppearance *appearance = [NSAppearance currentAppearance];

    // 检查是否支持新的外观 API（macOS 10.14+）
    if ([appearance respondsToSelector:@selector(name)]) {
        // macOS 10.14+ (Mojave+)
        NSAppearanceName appearanceName = [appearance name];

        if ([appearanceName isEqualToString:NSAppearanceNameDarkAqua] ||
            [appearanceName isEqualToString:NSAppearanceNameAccessibilityDarkAqua]) {
            return true;
        }

        if ([appearanceName isEqualToString:NSAppearanceNameLightContent]) {
            return true;  // Light is considered dark in reverse
        }

        return false;  // Light mode
    }

    // 后备方案：使用默认光外观
    return false;
#else
    // Non-macOS systems
    return false;
#endif
}
