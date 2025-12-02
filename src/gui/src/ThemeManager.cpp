#include "ThemeManager.h"

#include <QApplication>
#include <QGuiApplication>
#include <QPalette>
#include <QStyleFactory>

ThemeManager::Theme ThemeManager::currentTheme() {
    // macOS 系统检测
#ifdef Q_OS_MAC
    // 获取系统外观
    return isDarkMode() ? Theme::Dark : Theme::Light;
#else
    // 其他系统使用应用调色板
    auto palette = QApplication::palette();
    auto bgColor = palette.color(QPalette::Window);
    return bgColor.lightness() < 128 ? Theme::Dark : Theme::Light;
#endif
}

bool ThemeManager::isDarkMode() {
#ifdef Q_OS_MAC
    // macOS 特定的深色模式检测
    // 通过 AppleScript 检查系统外观设置
    extern bool macOSIsDarkMode();
    return macOSIsDarkMode();
#else
    auto palette = QApplication::palette();
    auto bgColor = palette.color(QPalette::Window);
    return bgColor.lightness() < 128;
#endif
}

QString ThemeManager::getStylesheet(Theme theme) {
    return theme == Theme::Light ? buildLightTheme() : buildDarkTheme();
}

QString ThemeManager::getTableStylesheet(Theme theme) {
    if (theme == Theme::Light) {
        return buildTableStyle("#FFFFFF", "#24292f", "#f6f8fa", "#e8ebf0", "#f6f8fa");
    } else {
        return buildTableStyle("#0d1117", "#c9d1d9", "#161b22", "#30363d", "#30363d");
    }
}

QString ThemeManager::getButtonStylesheet(Theme theme) {
    if (theme == Theme::Light) {
        return R"(
QPushButton {
    background-color: #238636;
    color: white;
    border: none;
    border-radius: 6px;
    padding: 8px 16px;
    font-weight: 500;
    font-size: 13px;
}
QPushButton:hover {
    background-color: #2ea043;
}
QPushButton:pressed {
    background-color: #1f6feb;
}
QPushButton:disabled {
    background-color: #CCCCCC;
    color: #999999;
}
)";
    } else {
        return R"(
QPushButton {
    background-color: #238636;
    color: white;
    border: none;
    border-radius: 6px;
    padding: 8px 16px;
    font-weight: 500;
    font-size: 13px;
}
QPushButton:hover {
    background-color: #2ea043;
}
QPushButton:pressed {
    background-color: #1f6feb;
}
QPushButton:disabled {
    background-color: #424245;
    color: #686869;
}
)";
    }
}

QString ThemeManager::getDialogStylesheet(Theme theme) {
    if (theme == Theme::Light) {
        return R"(
QDialog {
    background-color: #ffffff;
}
QLabel {
    color: #24292f;
}
QLineEdit, QTextEdit, QSpinBox, QDateTimeEdit {
    background-color: #f6f8fa;
    color: #24292f;
    border: 1px solid #d0d7de;
    border-radius: 4px;
    padding: 6px;
    selection-background-color: #1f6feb;
    selection-color: white;
}
QLineEdit:focus, QTextEdit:focus, QSpinBox:focus, QDateTimeEdit:focus {
    border: 2px solid #238636;
}
QCheckBox {
    color: #24292f;
}
)";
    } else {
        return R"(
QDialog {
    background-color: #0d1117;
}
QLabel {
    color: #c9d1d9;
}
QLineEdit, QTextEdit, QSpinBox, QDateTimeEdit {
    background-color: #161b22;
    color: #c9d1d9;
    border: 1px solid #30363d;
    border-radius: 4px;
    padding: 6px;
    selection-background-color: #1f6feb;
    selection-color: white;
}
QLineEdit:focus, QTextEdit:focus, QSpinBox:focus, QDateTimeEdit:focus {
    border: 2px solid #238636;
}
QCheckBox {
    color: #c9d1d9;
}
)";
    }
}

QString ThemeManager::buildTableStyle(const QString &bgColor, const QString &textColor, const QString &alternateColor,
                                      const QString &headerColor, const QString &selectionBg) {
    return QString(R"(
QAbstractItemView {
    selection-background-color: %6;
    selection-color: %2;
}
QTableWidget {
    background-color: %1;
    color: %2;
    border: 1px solid %3;
    border-radius: 10px;
    gridline-color: %3;
    selection-background-color: %6;
    selection-color: %2;
}
QTableWidget::item {
    padding: 8px;
    border-bottom: 1px solid %3;
    background-color: %1;
    color: %2;
}
QTableWidget::item:alternate {
    background-color: %4;
}
QTableWidget::item:selected {
    background-color: %6 !important;
    color: %2 !important;
}
QTableWidget::item:focus {
    background-color: %6 !important;
    color: %2 !important;
}
QTableWidget::item:selected:alternate {
    background-color: %6 !important;
    color: %2 !important;
}
QHeaderView::section {
    background-color: %5;
    color: %2;
    padding: 6px;
    border: none;
    border-bottom: 1px solid %3;
    font-weight: bold;
}
)")
        .arg(bgColor, textColor, alternateColor, alternateColor, headerColor, selectionBg);
}

QString ThemeManager::buildLightTheme() {
    return R"(
QMainWindow {
    background-color: #ffffff;
}
QWidget {
    background-color: #ffffff;
    color: #24292f;
}
QLabel {
    color: #24292f;
}
)" + getTableStylesheet(Theme::Light)
           + getButtonStylesheet(Theme::Light) + getDialogStylesheet(Theme::Light);
}

QString ThemeManager::buildDarkTheme() {
    return R"(
QMainWindow {
    background-color: #0d1117;
}
QWidget {
    background-color: #0d1117;
    color: #c9d1d9;
}
QLabel {
    color: #c9d1d9;
}
)" + getTableStylesheet(Theme::Dark)
           + getButtonStylesheet(Theme::Dark) + getDialogStylesheet(Theme::Dark);
}

void ThemeManager::applyTheme(Theme theme) {
    QApplication *app = qobject_cast<QApplication *>(QApplication::instance());
    if (!app) {
        return;
    }

    app->setStyle(QStyleFactory::create("Fusion"));
    app->setStyleSheet(getStylesheet(theme));

    // 更新调色板以匹配主题
    QPalette palette;
    if (theme == Theme::Light) {
        palette.setColor(QPalette::Window, QColor("#ffffff"));
        palette.setColor(QPalette::WindowText, QColor("#24292f"));
        palette.setColor(QPalette::Base, QColor("#ffffff"));
        palette.setColor(QPalette::Text, QColor("#24292f"));
        palette.setColor(QPalette::AlternateBase, QColor("#f6f8fa"));
        palette.setColor(QPalette::Highlight, QColor("#f6f8fa"));
        palette.setColor(QPalette::HighlightedText, QColor("#24292f"));
        palette.setColor(QPalette::Button, QColor("#238636"));
        palette.setColor(QPalette::ButtonText, QColor("white"));
    } else {
        palette.setColor(QPalette::Window, QColor("#0d1117"));
        palette.setColor(QPalette::WindowText, QColor("#c9d1d9"));
        palette.setColor(QPalette::Base, QColor("#0d1117"));
        palette.setColor(QPalette::Text, QColor("#c9d1d9"));
        palette.setColor(QPalette::AlternateBase, QColor("#161b22"));
        palette.setColor(QPalette::Highlight, QColor("#30363d"));
        palette.setColor(QPalette::HighlightedText, QColor("#c9d1d9"));
        palette.setColor(QPalette::Button, QColor("#238636"));
        palette.setColor(QPalette::ButtonText, QColor("white"));
    }
    app->setPalette(palette);
}
