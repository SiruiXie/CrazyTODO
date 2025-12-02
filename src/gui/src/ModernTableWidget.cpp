#include "ModernTableWidget.h"

#include <QApplication>
#include <QGraphicsDropShadowEffect>
#include <QHeaderView>
#include <QPalette>
#include <QPropertyAnimation>
#include <QScrollBar>

ModernTableWidget::ModernTableWidget(QWidget *parent) : QTableWidget(parent), rowSpacing(8) {
    setupShadowEffect();

    // 样式交由 ThemeManager 统一控制；此处不覆盖 selection 相关样式
    // 保留影子、间距、滚动条等行为设置

    // 隐藏网格线以获得更清晰的外观
    setShowGrid(false);
    setGridStyle(Qt::NoPen);

    // 设置选择行为
    setSelectionBehavior(QAbstractItemView::SelectRows);
    setSelectionMode(QAbstractItemView::SingleSelection);

    // 设置替代行颜色以增加可读性
    setAlternatingRowColors(true);

    // 设置默认行高以获得更好的间隔与可编辑区域
    verticalHeader()->setDefaultSectionSize(48);
    verticalHeader()->setVisible(false);

    // 水平滚动条样式
    horizontalScrollBar()->setStyleSheet(R"(
QScrollBar:horizontal {
    height: 6px;
    background: transparent;
}
QScrollBar::handle:horizontal {
    background: rgba(0, 0, 0, 0.3);
    border-radius: 3px;
    min-width: 20px;
}
QScrollBar::handle:horizontal:hover {
    background: rgba(0, 0, 0, 0.5);
}
)");

    // 垂直滚动条样式
    verticalScrollBar()->setStyleSheet(R"(
QScrollBar:vertical {
    width: 6px;
    background: transparent;
}
QScrollBar::handle:vertical {
    background: rgba(0, 0, 0, 0.3);
    border-radius: 3px;
    min-height: 20px;
}
QScrollBar::handle:vertical:hover {
    background: rgba(0, 0, 0, 0.5);
}
)");
}

void ModernTableWidget::setupShadowEffect() {
    shadowEffect = new QGraphicsDropShadowEffect(this);
    shadowEffect->setBlurRadius(10);
    shadowEffect->setOffset(0, 4);
    shadowEffect->setColor(QColor(0, 0, 0, 76));  // 30% opacity
    setGraphicsEffect(shadowEffect);
}

void ModernTableWidget::setGlassEffect(int strength) {
    // 范围：0-100
    int alpha = (strength * 255) / 100;
    alpha = 200 + (alpha / 5);  // 200-255 范围以保持可读性

    // 在现有样式基础上叠加玻璃效果，不覆盖 selection 规则
    QString base = styleSheet();
    QString glass = QString(R"(
QTableWidget {
    border-radius: 8px;
    background-color: rgba(255, 255, 255, %1);
}
QTableWidget::item {
    padding: 10px;
    border-radius: 6px;
    background-color: rgba(255, 255, 255, %2);
}
)")
                        .arg(alpha)
                        .arg(alpha - 20);
    setStyleSheet(base + "\n" + glass);
}

void ModernTableWidget::setShadowEffect(bool enabled, int blur, int offset, int opacity) {
    if (!shadowEffect) {
        setupShadowEffect();
    }

    if (enabled) {
        shadowEffect->setBlurRadius(blur);
        shadowEffect->setOffset(0, offset);
        shadowEffect->setColor(QColor(0, 0, 0, opacity * 255 / 100));
    } else {
        setGraphicsEffect(nullptr);
    }
}

void ModernTableWidget::setRowSpacing(int spacing) {
    rowSpacing = spacing;
    // 通过调整行高来实现间隔
    verticalHeader()->setDefaultSectionSize(48 + spacing);
}

void ModernTableWidget::animateRowInsertion(int row, int duration) {
    // 创建淡入动画
    auto *animation = new QPropertyAnimation(this, "windowOpacity");
    animation->setDuration(duration);
    animation->setStartValue(0.3);
    animation->setEndValue(1.0);
    animation->start(QAbstractAnimation::DeleteWhenStopped);

    // 创建滑入动画
    auto *slideAnim = new QPropertyAnimation(this, "geometry");
    auto currentGeom = geometry();
    slideAnim->setDuration(duration);
    slideAnim->setStartValue(currentGeom.adjusted(20, 0, 20, 0));
    slideAnim->setEndValue(currentGeom);
    slideAnim->setEasingCurve(QEasingCurve::OutCubic);
    slideAnim->start(QAbstractAnimation::DeleteWhenStopped);
}

void ModernTableWidget::animateRowDeletion(int row, int duration) {
    // 创建淡出动画
    auto *animation = new QPropertyAnimation(this, "windowOpacity");
    animation->setDuration(duration);
    animation->setStartValue(1.0);
    animation->setEndValue(0.0);
    animation->start(QAbstractAnimation::DeleteWhenStopped);

    // 创建滑出动画
    auto *slideAnim = new QPropertyAnimation(this, "geometry");
    auto currentGeom = geometry();
    slideAnim->setDuration(duration);
    slideAnim->setStartValue(currentGeom);
    slideAnim->setEndValue(currentGeom.adjusted(-20, 0, -20, 0));
    slideAnim->setEasingCurve(QEasingCurve::InCubic);
    slideAnim->start(QAbstractAnimation::DeleteWhenStopped);
}
