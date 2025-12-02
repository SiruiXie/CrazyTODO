#ifndef THEME_MANAGER_H
#define THEME_MANAGER_H

#include <QString>

/**
 * Theme management for the application.
 * Supports light and dark themes that follow system appearance.
 */
class ThemeManager {
  public:
    enum class Theme { Light, Dark };

    /**
     * Get the current theme (auto-detects from system)
     */
    static Theme currentTheme();

    /**
     * Check if system is in dark mode
     */
    static bool isDarkMode();

    /**
     * Get the stylesheet for the current theme
     */
    static QString getStylesheet(Theme theme);

    /**
     * Get stylesheet for specific component
     */
    static QString getTableStylesheet(Theme theme);
    static QString getButtonStylesheet(Theme theme);
    static QString getDialogStylesheet(Theme theme);

    /**
     * Apply theme to entire application
     */
    static void applyTheme(Theme theme);

  private:
    ThemeManager() = default;
    static QString buildLightTheme();
    static QString buildDarkTheme();
    static QString buildTableStyle(const QString &bgColor, const QString &textColor, const QString &alternateColor,
                                   const QString &headerColor, const QString &selectionBg);
};

#endif  // THEME_MANAGER_H
