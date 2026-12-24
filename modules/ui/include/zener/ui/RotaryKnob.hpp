#pragma once

#include <QColor>
#include <QRectF>
#include <QString>
#include <QWidget>

class QLineEdit;
class QPainter;

namespace zener::ui {

class RotaryKnob : public QWidget {
    Q_OBJECT

public:
    enum class Scale { Decade125, Linear };

    struct Config {
        QString label{};
        QString unit{};
        Scale scale{Scale::Linear};
        double minimum{-10.0};
        double maximum{10.0};
        double defaultValue{0.0};
        double step{0.1};
        QColor accentColor{0x5b, 0x9b, 0xd5};
    };

    explicit RotaryKnob(Config config, QWidget* parent = nullptr);

    double value() const;
    void setValue(double newValue);
    void setStep(double newStep);
    void setUnit(const QString& newUnit);
    QString formattedValue() const;
    QRectF dialRect() const;
    QRectF valueRect() const;
    bool isEditing() const;
    void draw(QPainter& painter) const;

signals:
    void valueChanged(double value);
    void valueCommitted(double value);
    void invalidInput(const QString& text);

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void beginEdit();
    void finishEdit(bool commit);
    void applyValue(double candidate, bool emitLive, bool emitCommit);
    double normalizedPosition() const;
    void layoutEditor();

    Config knobConfig;
    double currentValue{};
    QLineEdit* editor{};
    bool editing{false};
    bool dragging{false};
    bool dragChanged{false};
    double dragLastY{};
    double dragPixelAccumulator{};
};

}
