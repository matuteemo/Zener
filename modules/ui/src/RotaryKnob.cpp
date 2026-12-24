#include <zener/ui/RotaryKnob.hpp>

#include "EngineeringText.hpp"

#include <QEvent>
#include <QFontDatabase>
#include <QKeyEvent>
#include <QLineEdit>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QPen>
#include <QRadialGradient>
#include <QResizeEvent>
#include <QWheelEvent>

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <utility>

namespace zener::ui {

namespace {

constexpr double startAngleDeg = 225.0;
constexpr double sweepAngleDeg = 270.0;
constexpr double pixelsPerLinearStep = 12.0;
constexpr double pixelsPerDecadeStep = 18.0;
constexpr double fineMultiplier = 0.1;
constexpr double fineDecadeDragRate = 0.002;
constexpr double fineDecadeWheelRate = 0.025;
constexpr double labelHeight = 16.0;
constexpr double valueHeight = 20.0;
constexpr double verticalGap = 4.0;
constexpr double zeroTolerance = 1e-12;
constexpr std::array<double, 3> decadeMantissas{1.0, 2.0, 5.0};

constexpr QColor labelInk(0x9a, 0xa6, 0xb2);
constexpr QColor valueBg(0x18, 0x1d, 0x22);
constexpr QColor valueBorder(0x34, 0x3d, 0x47);
constexpr QColor valueInk(0xd8, 0xe0, 0xe8);
constexpr QColor trackBg(0x16, 0x1a, 0x1f);
constexpr QColor bevelLight(0x42, 0x4b, 0x56);
constexpr QColor bevelDark(0x12, 0x15, 0x19);
constexpr QColor capTop(0x3f, 0x47, 0x52);
constexpr QColor capBottom(0x25, 0x2a, 0x30);
constexpr QColor pointerInk(0xe2, 0xe8, 0xee);

double clampValue(double value, const RotaryKnob::Config& config)
{
    if (!std::isfinite(value)) {
        return config.defaultValue;
    }
    return std::clamp(value, config.minimum, config.maximum);
}

int decadeIndexOf(double value)
{
    const double safe = std::max(value, 1e-12);
    const double exponent = std::floor(std::log10(safe));
    const double decade = std::pow(10.0, exponent);
    const double mantissa = safe / decade;
    int closest = 0;
    double bestError = std::abs(std::log(mantissa / decadeMantissas[0]));
    for (int index = 1; index < static_cast<int>(decadeMantissas.size()); ++index) {
        const double error = std::abs(std::log(mantissa / decadeMantissas[static_cast<std::size_t>(index)]));
        if (error < bestError) {
            bestError = error;
            closest = index;
        }
    }
    if (std::abs(std::log(mantissa / 10.0)) < bestError) {
        return static_cast<int>(exponent + 1.0) * 3;
    }
    return static_cast<int>(exponent) * 3 + closest;
}

double valueAtDecadeIndex(int index)
{
    int exponent = index / 3;
    int slot = index % 3;
    if (slot < 0) {
        slot += 3;
        --exponent;
    }
    return decadeMantissas[static_cast<std::size_t>(slot)] * std::pow(10.0, static_cast<double>(exponent));
}

double stepDecade125(double current, int steps)
{
    return valueAtDecadeIndex(decadeIndexOf(current) + steps);
}

bool usesPlainUnit(const QString& unit)
{
    return unit.isEmpty() || unit == "div";
}

double suffixMultiplier(QChar suffix, bool& matched)
{
    matched = true;
    switch (suffix.unicode()) {
    case 'n':
        return 1e-9;
    case 'u':
    case 0x00B5:
        return 1e-6;
    case 'm':
        return 1e-3;
    case 'k':
    case 'K':
        return 1e3;
    case 'M':
        return 1e6;
    case 'G':
        return 1e9;
    default:
        matched = false;
        return 1.0;
    }
}

double parseEngineeringInput(const QString& raw, const QString& unit, bool& ok)
{
    ok = false;
    auto text = raw.trimmed();
    if (text.isEmpty()) {
        return 0.0;
    }
    if (!unit.isEmpty() && text.endsWith(unit)) {
        text.chop(unit.size());
        text = text.trimmed();
    }
    if (text.isEmpty()) {
        return 0.0;
    }
    double factor = 1.0;
    bool matchedSuffix = false;
    if (text.size() > 1) {
        factor = suffixMultiplier(text.back(), matchedSuffix);
        if (matchedSuffix) {
            text.chop(1);
            text = text.trimmed();
        }
    }
    bool parsedOk = false;
    const double number = text.toDouble(&parsedOk);
    if (!parsedOk || !std::isfinite(number)) {
        return 0.0;
    }
    ok = true;
    return number * factor;
}

}

RotaryKnob::RotaryKnob(Config config, QWidget* parent)
    : QWidget(parent)
    , knobConfig(std::move(config))
    , currentValue(clampValue(knobConfig.defaultValue, knobConfig))
    , editor(new QLineEdit(this))
{
    setMinimumSize(74, 86);
    setCursor(Qt::OpenHandCursor);
    auto monoFont = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    monoFont.setPointSizeF(std::max(8.5, monoFont.pointSizeF() - 1.0));
    editor->setFont(monoFont);
    editor->setAlignment(Qt::AlignCenter);
    editor->setStyleSheet("QLineEdit { background: #14191e; color: #e2e8ee; border: 1px solid #5b9bd5; "
                          "border-radius: 3px; padding: 0px 2px; }");
    editor->hide();
    editor->installEventFilter(this);
}

double RotaryKnob::value() const
{
    return currentValue;
}

void RotaryKnob::setValue(double newValue)
{
    const double clamped = clampValue(newValue, knobConfig);
    if (clamped != currentValue) {
        currentValue = clamped;
        update();
    }
}

void RotaryKnob::setStep(double newStep)
{
    if (std::isfinite(newStep) && newStep > 0.0) {
        knobConfig.step = newStep;
    }
}

void RotaryKnob::setUnit(const QString& newUnit)
{
    if (knobConfig.unit != newUnit) {
        knobConfig.unit = newUnit;
        update();
    }
}

QString RotaryKnob::formattedValue() const
{
    const double shown = std::abs(currentValue) < zeroTolerance ? 0.0 : currentValue;
    if (usesPlainUnit(knobConfig.unit)) {
        const auto text = QString::number(shown, 'g', 4);
        return knobConfig.unit.isEmpty() ? text : text + " " + knobConfig.unit;
    }
    return engineeringText(shown, knobConfig.unit);
}

QRectF RotaryKnob::dialRect() const
{
    const double availableHeight = std::max(16.0, static_cast<double>(height()) - labelHeight - valueHeight - 2.0 * verticalGap);
    const double diameter = std::min(static_cast<double>(width()) - 8.0, availableHeight);
    const double safeDiameter = std::max(16.0, diameter);
    const double left = (static_cast<double>(width()) - safeDiameter) / 2.0;
    const double top = labelHeight + verticalGap + (availableHeight - safeDiameter) / 2.0;
    return QRectF(left, top, safeDiameter, safeDiameter);
}

QRectF RotaryKnob::valueRect() const
{
    const double margin = 3.0;
    return QRectF(margin, static_cast<double>(height()) - valueHeight,
                  std::max(10.0, static_cast<double>(width()) - 2.0 * margin), valueHeight);
}

bool RotaryKnob::isEditing() const
{
    return editing;
}

void RotaryKnob::draw(QPainter& painter) const
{
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);

    auto titleFont = font();
    titleFont.setPointSizeF(std::max(8.0, titleFont.pointSizeF() - 1.5));
    titleFont.setWeight(QFont::Medium);
    painter.setFont(titleFont);
    painter.setPen(labelInk);
    painter.drawText(QRectF(0.0, 0.0, static_cast<double>(width()), labelHeight), Qt::AlignCenter, knobConfig.label);

    const auto dial = dialRect();
    const double radius = dial.width() / 2.0;
    const auto center = dial.center();
    const double trackInset = 3.0;
    const auto arcRect = dial.adjusted(trackInset, trackInset, -trackInset, -trackInset);

    painter.setPen(QPen(trackBg, 3.0, Qt::SolidLine, Qt::RoundCap));
    painter.drawArc(arcRect, static_cast<int>(startAngleDeg * 16.0), static_cast<int>(-sweepAngleDeg * 16.0));

    const double fraction = normalizedPosition();
    if (fraction > 0.001) {
        painter.setPen(QPen(knobConfig.accentColor, 3.0, Qt::SolidLine, Qt::RoundCap));
        painter.drawArc(arcRect, static_cast<int>(startAngleDeg * 16.0),
                        static_cast<int>(-sweepAngleDeg * fraction * 16.0));
    }

    const double capInset = 7.0;
    const auto capRect = dial.adjusted(capInset, capInset, -capInset, -capInset);
    QLinearGradient bezelGrad(capRect.topLeft(), capRect.bottomRight());
    bezelGrad.setColorAt(0.0, bevelLight);
    bezelGrad.setColorAt(1.0, bevelDark);
    painter.setPen(Qt::NoPen);
    painter.setBrush(bezelGrad);
    painter.drawEllipse(capRect.adjusted(-1.5, -1.5, 1.5, 1.5));

    QRadialGradient capGrad(center - QPointF(radius * 0.2, radius * 0.25), capRect.width() * 0.75);
    capGrad.setColorAt(0.0, capTop);
    capGrad.setColorAt(1.0, capBottom);
    painter.setBrush(capGrad);
    painter.drawEllipse(capRect);

    const double angleDeg = startAngleDeg - sweepAngleDeg * fraction;
    const double angleRad = angleDeg * std::numbers::pi / 180.0;
    const double capRadius = capRect.width() / 2.0;
    const QPointF inner(center.x() + std::cos(angleRad) * (capRadius * 0.30),
                        center.y() - std::sin(angleRad) * (capRadius * 0.30));
    const QPointF outer(center.x() + std::cos(angleRad) * (capRadius * 0.82),
                        center.y() - std::sin(angleRad) * (capRadius * 0.82));
    painter.setPen(QPen(pointerInk, 2.0, Qt::SolidLine, Qt::RoundCap));
    painter.drawLine(inner, outer);

    const auto pill = valueRect();
    painter.setPen(QPen(dragging ? knobConfig.accentColor : valueBorder, 1.0));
    painter.setBrush(valueBg);
    painter.drawRoundedRect(pill.adjusted(0.5, 0.5, -0.5, -0.5), 3.0, 3.0);

    if (!editing) {
        auto monoFont = QFontDatabase::systemFont(QFontDatabase::FixedFont);
        monoFont.setPointSizeF(std::max(8.5, monoFont.pointSizeF() - 1.0));
        painter.setFont(monoFont);
        painter.setPen(valueInk);
        painter.drawText(pill, Qt::AlignCenter, formattedValue());
    }

    painter.restore();
}

void RotaryKnob::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    draw(painter);
}

void RotaryKnob::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    layoutEditor();
}

void RotaryKnob::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }
    if (valueRect().contains(event->position())) {
        beginEdit();
        event->accept();
        return;
    }
    if (dialRect().contains(event->position())) {
        if (editing) {
            finishEdit(true);
        }
        dragging = true;
        dragChanged = false;
        dragLastY = event->position().y();
        dragPixelAccumulator = 0.0;
        setCursor(Qt::ClosedHandCursor);
        update();
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void RotaryKnob::mouseMoveEvent(QMouseEvent* event)
{
    if (!dragging) {
        QWidget::mouseMoveEvent(event);
        return;
    }
    const double deltaY = dragLastY - event->position().y();
    dragLastY = event->position().y();
    const bool fine = (event->modifiers() & Qt::ShiftModifier) != 0;
    double candidate = currentValue;
    if (knobConfig.scale == Scale::Linear) {
        const double factor = fine ? fineMultiplier : 1.0;
        candidate = currentValue + (deltaY / pixelsPerLinearStep) * knobConfig.step * factor;
    } else if (fine) {
        candidate = currentValue * std::pow(10.0, deltaY * fineDecadeDragRate);
    } else {
        dragPixelAccumulator += deltaY;
        const int steps = static_cast<int>(dragPixelAccumulator / pixelsPerDecadeStep);
        if (steps != 0) {
            dragPixelAccumulator -= static_cast<double>(steps) * pixelsPerDecadeStep;
            candidate = stepDecade125(currentValue, steps);
        }
    }
    const double previous = currentValue;
    applyValue(candidate, true, false);
    dragChanged = dragChanged || (currentValue != previous);
    event->accept();
}

void RotaryKnob::mouseReleaseEvent(QMouseEvent* event)
{
    if (dragging && event->button() == Qt::LeftButton) {
        const bool shouldCommit = dragChanged;
        dragging = false;
        dragChanged = false;
        setCursor(Qt::OpenHandCursor);
        update();
        if (shouldCommit) {
            emit valueCommitted(currentValue);
        }
        event->accept();
        return;
    }
    QWidget::mouseReleaseEvent(event);
}

void RotaryKnob::mouseDoubleClickEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && dialRect().contains(event->position())) {
        dragging = false;
        dragChanged = false;
        setCursor(Qt::OpenHandCursor);
        applyValue(knobConfig.defaultValue, true, true);
        event->accept();
        return;
    }
    QWidget::mouseDoubleClickEvent(event);
}

void RotaryKnob::wheelEvent(QWheelEvent* event)
{
    const int delta = event->angleDelta().y();
    if (delta == 0) {
        QWidget::wheelEvent(event);
        return;
    }
    const int steps = std::abs(delta) >= 120 ? delta / 120 : (delta > 0 ? 1 : -1);
    const bool fine = (event->modifiers() & Qt::ShiftModifier) != 0;
    double candidate = currentValue;
    if (knobConfig.scale == Scale::Linear) {
        const double factor = fine ? fineMultiplier : 1.0;
        candidate = currentValue + static_cast<double>(steps) * knobConfig.step * factor;
    } else if (fine) {
        candidate = currentValue * std::pow(10.0, static_cast<double>(steps) * fineDecadeWheelRate);
    } else {
        candidate = stepDecade125(currentValue, steps);
    }
    applyValue(candidate, true, true);
    event->accept();
}

bool RotaryKnob::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == editor && editing) {
        if (event->type() == QEvent::KeyPress) {
            const auto* keyEvent = static_cast<QKeyEvent*>(event);
            if (keyEvent->key() == Qt::Key_Escape) {
                finishEdit(false);
                return true;
            }
            if (keyEvent->key() == Qt::Key_Return || keyEvent->key() == Qt::Key_Enter) {
                finishEdit(true);
                return true;
            }
        } else if (event->type() == QEvent::FocusOut) {
            finishEdit(true);
            return false;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void RotaryKnob::beginEdit()
{
    editing = true;
    layoutEditor();
    editor->setText(QString::number(currentValue, 'g', 6));
    editor->show();
    editor->selectAll();
    editor->setFocus();
    update();
}

void RotaryKnob::finishEdit(bool commit)
{
    if (!editing) {
        return;
    }
    const auto text = editor->text();
    editing = false;
    editor->hide();
    update();
    if (!commit) {
        return;
    }
    bool ok = false;
    const double parsed = parseEngineeringInput(text, knobConfig.unit, ok);
    if (!ok || (knobConfig.scale == Scale::Decade125 && parsed <= 0.0)) {
        emit invalidInput(text);
        return;
    }
    applyValue(parsed, true, true);
}

void RotaryKnob::applyValue(double candidate, bool emitLive, bool emitCommit)
{
    const double clamped = clampValue(candidate, knobConfig);
    const bool changed = clamped != currentValue;
    currentValue = clamped;
    if (changed) {
        update();
        if (emitLive) {
            emit valueChanged(currentValue);
        }
    }
    if (emitCommit) {
        emit valueCommitted(currentValue);
    }
}

double RotaryKnob::normalizedPosition() const
{
    if (knobConfig.maximum <= knobConfig.minimum) {
        return 0.5;
    }
    if (knobConfig.scale == Scale::Decade125 && knobConfig.minimum > 0.0) {
        const double low = std::log10(knobConfig.minimum);
        const double high = std::log10(knobConfig.maximum);
        const double current = std::log10(std::max(currentValue, knobConfig.minimum));
        return std::clamp((current - low) / (high - low), 0.0, 1.0);
    }
    return std::clamp((currentValue - knobConfig.minimum) / (knobConfig.maximum - knobConfig.minimum), 0.0, 1.0);
}

void RotaryKnob::layoutEditor()
{
    editor->setGeometry(valueRect().toAlignedRect());
}

}
