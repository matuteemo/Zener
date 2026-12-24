#include <zener/ui/RotaryKnob.hpp>

#include <QApplication>
#include <QCoreApplication>
#include <QImage>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QWheelEvent>

#include <gtest/gtest.h>

#include <array>
#include <memory>
#include <string>
#include <vector>

namespace {

using zener::ui::RotaryKnob;

class RotaryKnobTests : public ::testing::Test {
private:
    int argumentCount = 1;
    std::string program = "rotary_knob";
    std::array<char*, 1> arguments{program.data()};
    QApplication application{argumentCount, arguments.data()};

protected:
    std::unique_ptr<RotaryKnob> makeKnob(RotaryKnob::Config config)
    {
        auto knob = std::make_unique<RotaryKnob>(std::move(config));
        knob->resize(88, 96);
        return knob;
    }

    static void dragDial(RotaryKnob& knob, double deltaY, Qt::KeyboardModifiers modifiers = Qt::NoModifier)
    {
        const auto start = knob.dialRect().center();
        const auto end = start + QPointF(0.0, deltaY);
        QMouseEvent press(QEvent::MouseButtonPress, start, knob.mapToGlobal(start), Qt::LeftButton, Qt::LeftButton,
                          modifiers);
        QMouseEvent move(QEvent::MouseMove, end, knob.mapToGlobal(end), Qt::NoButton, Qt::LeftButton, modifiers);
        QMouseEvent release(QEvent::MouseButtonRelease, end, knob.mapToGlobal(end), Qt::LeftButton, Qt::NoButton,
                            modifiers);
        QCoreApplication::sendEvent(&knob, &press);
        QCoreApplication::sendEvent(&knob, &move);
        QCoreApplication::sendEvent(&knob, &release);
    }

    static void scrollWheel(RotaryKnob& knob, int steps, Qt::KeyboardModifiers modifiers = Qt::NoModifier)
    {
        const auto center = knob.dialRect().center();
        QWheelEvent wheel(center, knob.mapToGlobal(center), QPoint(0, 0), QPoint(0, steps * 120), Qt::NoButton,
                          modifiers, Qt::NoScrollPhase, false);
        QCoreApplication::sendEvent(&knob, &wheel);
    }

    static void clickPoint(RotaryKnob& knob, QPointF position)
    {
        QMouseEvent press(QEvent::MouseButtonPress, position, knob.mapToGlobal(position), Qt::LeftButton,
                          Qt::LeftButton, Qt::NoModifier);
        QMouseEvent release(QEvent::MouseButtonRelease, position, knob.mapToGlobal(position), Qt::LeftButton,
                            Qt::NoButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&knob, &press);
        QCoreApplication::sendEvent(&knob, &release);
    }

    static void doubleClickDial(RotaryKnob& knob)
    {
        const auto center = knob.dialRect().center();
        QMouseEvent dbl(QEvent::MouseButtonDblClick, center, knob.mapToGlobal(center), Qt::LeftButton, Qt::LeftButton,
                        Qt::NoModifier);
        QMouseEvent release(QEvent::MouseButtonRelease, center, knob.mapToGlobal(center), Qt::LeftButton, Qt::NoButton,
                            Qt::NoModifier);
        QCoreApplication::sendEvent(&knob, &dbl);
        QCoreApplication::sendEvent(&knob, &release);
    }
};

TEST_F(RotaryKnobTests, InitialValueUsesDefaultAndFormatsEngineeringUnit)
{
    auto knob = makeKnob({.label = "Time/div",
                          .unit = "s",
                          .scale = RotaryKnob::Scale::Decade125,
                          .minimum = 1e-6,
                          .maximum = 0.5,
                          .defaultValue = 1e-3});

    EXPECT_DOUBLE_EQ(knob->value(), 1e-3);
    EXPECT_EQ(knob->formattedValue(), "1 ms");
}

TEST_F(RotaryKnobTests, VerticalDragUpIncreasesLinearValueAndEmitsSignals)
{
    auto knob = makeKnob({.label = "Position",
                          .unit = "div",
                          .scale = RotaryKnob::Scale::Linear,
                          .minimum = -8.0,
                          .maximum = 8.0,
                          .defaultValue = 0.0,
                          .step = 0.25});
    std::vector<double> liveValues;
    std::vector<double> committedValues;
    QObject::connect(knob.get(), &RotaryKnob::valueChanged, [&](double value) { liveValues.push_back(value); });
    QObject::connect(knob.get(), &RotaryKnob::valueCommitted, [&](double value) { committedValues.push_back(value); });

    dragDial(*knob, -40.0);

    EXPECT_GT(knob->value(), 0.0);
    EXPECT_FALSE(liveValues.empty());
    ASSERT_EQ(committedValues.size(), 1U);
    EXPECT_DOUBLE_EQ(committedValues.front(), knob->value());
}

TEST_F(RotaryKnobTests, VerticalDragWithShiftProducesSmallerChangeThanNormalDrag)
{
    auto normalKnob = makeKnob({.label = "Trigger",
                                .unit = "V",
                                .scale = RotaryKnob::Scale::Linear,
                                .minimum = -20.0,
                                .maximum = 20.0,
                                .defaultValue = 0.0,
                                .step = 0.5});
    auto fineKnob = makeKnob({.label = "Trigger",
                              .unit = "V",
                              .scale = RotaryKnob::Scale::Linear,
                              .minimum = -20.0,
                              .maximum = 20.0,
                              .defaultValue = 0.0,
                              .step = 0.5});

    dragDial(*normalKnob, -40.0, Qt::NoModifier);
    dragDial(*fineKnob, -40.0, Qt::ShiftModifier);

    EXPECT_GT(fineKnob->value(), 0.0);
    EXPECT_LT(fineKnob->value(), normalKnob->value());
}

TEST_F(RotaryKnobTests, ScrollWheelFollowsOneTwoFiveDecadeSequence)
{
    auto knob = makeKnob({.label = "V/div",
                          .unit = "V",
                          .scale = RotaryKnob::Scale::Decade125,
                          .minimum = 1e-3,
                          .maximum = 100.0,
                          .defaultValue = 1.0});
    int commitCount = 0;
    QObject::connect(knob.get(), &RotaryKnob::valueCommitted, [&] { ++commitCount; });

    scrollWheel(*knob, 1);
    const double afterFirst = knob->value();
    scrollWheel(*knob, 1);
    const double afterSecond = knob->value();
    scrollWheel(*knob, 1);
    const double afterThird = knob->value();
    scrollWheel(*knob, -1);
    const double afterBack = knob->value();

    EXPECT_DOUBLE_EQ(afterFirst, 2.0);
    EXPECT_DOUBLE_EQ(afterSecond, 5.0);
    EXPECT_DOUBLE_EQ(afterThird, 10.0);
    EXPECT_DOUBLE_EQ(afterBack, 5.0);
    EXPECT_EQ(commitCount, 4);
}

TEST_F(RotaryKnobTests, ScrollWheelWithShiftAdjustsFinelyOnLinearKnob)
{
    auto normalKnob = makeKnob({.label = "Position",
                                .unit = "div",
                                .scale = RotaryKnob::Scale::Linear,
                                .minimum = -8.0,
                                .maximum = 8.0,
                                .defaultValue = 0.0,
                                .step = 0.5});
    auto fineKnob = makeKnob({.label = "Position",
                              .unit = "div",
                              .scale = RotaryKnob::Scale::Linear,
                              .minimum = -8.0,
                              .maximum = 8.0,
                              .defaultValue = 0.0,
                              .step = 0.5});

    scrollWheel(*normalKnob, 1, Qt::NoModifier);
    scrollWheel(*fineKnob, 1, Qt::ShiftModifier);

    EXPECT_DOUBLE_EQ(normalKnob->value(), 0.5);
    EXPECT_GT(fineKnob->value(), 0.0);
    EXPECT_LT(fineKnob->value(), normalKnob->value());
}

TEST_F(RotaryKnobTests, DoubleClickOnDialResetsToDefaultAndCommits)
{
    auto knob = makeKnob({.label = "Position",
                          .unit = "div",
                          .scale = RotaryKnob::Scale::Linear,
                          .minimum = -8.0,
                          .maximum = 8.0,
                          .defaultValue = 0.0,
                          .step = 0.5});
    knob->setValue(1.5);
    std::vector<double> committed;
    QObject::connect(knob.get(), &RotaryKnob::valueCommitted, [&](double value) { committed.push_back(value); });

    doubleClickDial(*knob);

    EXPECT_DOUBLE_EQ(knob->value(), 0.0);
    ASSERT_EQ(committed.size(), 1U);
    EXPECT_DOUBLE_EQ(committed.front(), 0.0);
}

struct InlineEditCase {
    const char* input;
    double expected;
};

class RotaryKnobInlineEditTests : public RotaryKnobTests,
                                  public ::testing::WithParamInterface<InlineEditCase> {};

TEST_P(RotaryKnobInlineEditTests, ClickOnValueReadoutCommitsExactNumericInput)
{
    auto knob = makeKnob({.label = "V/div",
                          .unit = "V",
                          .scale = RotaryKnob::Scale::Decade125,
                          .minimum = 1e-6,
                          .maximum = 1e6,
                          .defaultValue = 1.0});
    std::vector<double> committed;
    QObject::connect(knob.get(), &RotaryKnob::valueCommitted, [&](double value) { committed.push_back(value); });

    clickPoint(*knob, knob->valueRect().center());
    ASSERT_TRUE(knob->isEditing());
    auto* editor = knob->findChild<QLineEdit*>();
    ASSERT_NE(editor, nullptr);
    editor->setText(GetParam().input);
    QKeyEvent confirm(QEvent::KeyPress, Qt::Key_Return, Qt::NoModifier);
    QCoreApplication::sendEvent(editor, &confirm);

    EXPECT_FALSE(knob->isEditing());
    EXPECT_NEAR(knob->value(), GetParam().expected, GetParam().expected * 1e-9);
    ASSERT_EQ(committed.size(), 1U);
    EXPECT_NEAR(committed.front(), GetParam().expected, GetParam().expected * 1e-9);
}

INSTANTIATE_TEST_SUITE_P(ExactNumericInputs, RotaryKnobInlineEditTests,
                         ::testing::Values(InlineEditCase{"2.5", 2.5}, InlineEditCase{"500m", 0.5},
                                           InlineEditCase{"250u", 250e-6}, InlineEditCase{"2k", 2000.0}));

TEST_F(RotaryKnobTests, InvalidInlineInputRestoresPreviousValueAndNotifies)
{
    auto knob = makeKnob({.label = "V/div",
                          .unit = "V",
                          .scale = RotaryKnob::Scale::Decade125,
                          .minimum = 1e-3,
                          .maximum = 100.0,
                          .defaultValue = 2.0});
    QString rejected;
    int commits = 0;
    QObject::connect(knob.get(), &RotaryKnob::invalidInput, [&](const QString& text) { rejected = text; });
    QObject::connect(knob.get(), &RotaryKnob::valueCommitted, [&] { ++commits; });

    clickPoint(*knob, knob->valueRect().center());
    auto* editor = knob->findChild<QLineEdit*>();
    ASSERT_NE(editor, nullptr);
    editor->setText("abc");
    QKeyEvent confirm(QEvent::KeyPress, Qt::Key_Return, Qt::NoModifier);
    QCoreApplication::sendEvent(editor, &confirm);

    EXPECT_FALSE(knob->isEditing());
    EXPECT_DOUBLE_EQ(knob->value(), 2.0);
    EXPECT_EQ(rejected, "abc");
    EXPECT_EQ(commits, 0);
}

TEST_F(RotaryKnobTests, EscapeInInlineEditorCancelsWithoutChangingValue)
{
    auto knob = makeKnob({.label = "Position",
                          .unit = "div",
                          .scale = RotaryKnob::Scale::Linear,
                          .minimum = -8.0,
                          .maximum = 8.0,
                          .defaultValue = 1.0});
    int commits = 0;
    QObject::connect(knob.get(), &RotaryKnob::valueCommitted, [&] { ++commits; });

    clickPoint(*knob, knob->valueRect().center());
    auto* editor = knob->findChild<QLineEdit*>();
    ASSERT_NE(editor, nullptr);
    editor->setText("4.5");
    QKeyEvent cancel(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
    QCoreApplication::sendEvent(editor, &cancel);

    EXPECT_FALSE(knob->isEditing());
    EXPECT_DOUBLE_EQ(knob->value(), 1.0);
    EXPECT_EQ(commits, 0);
}

TEST_F(RotaryKnobTests, SetValueClampsToConfiguredBounds)
{
    auto knob = makeKnob({.label = "Time/div",
                          .unit = "s",
                          .scale = RotaryKnob::Scale::Decade125,
                          .minimum = 1e-6,
                          .maximum = 0.5,
                          .defaultValue = 1e-3});

    knob->setValue(5.0);
    const double clampedHigh = knob->value();
    knob->setValue(1e-9);
    const double clampedLow = knob->value();

    EXPECT_DOUBLE_EQ(clampedHigh, 0.5);
    EXPECT_DOUBLE_EQ(clampedLow, 1e-6);
}

TEST_F(RotaryKnobTests, DrawRendersVisibleDialWithinGeometry)
{
    auto knob = makeKnob({.label = "V/div",
                          .unit = "V",
                          .scale = RotaryKnob::Scale::Decade125,
                          .minimum = 1e-3,
                          .maximum = 100.0,
                          .defaultValue = 1.0});
    QImage image(knob->size(), QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);

    QPainter painter(&image);
    knob->draw(painter);

    EXPECT_FALSE(knob->dialRect().isEmpty());
    EXPECT_FALSE(knob->valueRect().isEmpty());
    const auto centerColor = image.pixelColor(knob->dialRect().center().toPoint());
    EXPECT_GT(centerColor.alpha(), 0);
}

}
