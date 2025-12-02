#ifndef MODERN_TABLE_WIDGET_H
#define MODERN_TABLE_WIDGET_H

#include <QGraphicsDropShadowEffect>
#include <QPropertyAnimation>
#include <QTableWidget>

/**
 * Modern table widget with glass morphism, shadows, and animations.
 */
class ModernTableWidget : public QTableWidget {
    Q_OBJECT

  public:
    explicit ModernTableWidget(QWidget *parent = nullptr);

    /**
     * Set the glass morphism effect strength (0-100)
     */
    void setGlassEffect(int strength);

    /**
     * Set shadow properties
     */
    void setShadowEffect(bool enabled, int blur = 10, int offset = 4, int opacity = 30);

    /**
     * Animate row insertion
     */
    void animateRowInsertion(int row, int duration = 300);

    /**
     * Animate row deletion
     */
    void animateRowDeletion(int row, int duration = 300);

    /**
     * Set row spacing/padding
     */
    void setRowSpacing(int spacing);

  private:
    void setupGlassEffect();
    void setupShadowEffect();

    QGraphicsDropShadowEffect *shadowEffect;
    int rowSpacing;
};

#endif  // MODERN_TABLE_WIDGET_H
