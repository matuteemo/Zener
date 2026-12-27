#include "GestureFixture.hpp"

#include <zener/library/ComponentLibrary.hpp>
#include <zener/schematic/Connectivity.hpp>
#include <zener/schematic/Schematic.hpp>

#include <QPaintDevice>
#include <QPaintEngine>
#include <QPainter>
#include <QRectF>
#include <QString>
#include <QTextItem>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace {

using zener::contracts::Circuit;
using zener::schematic::Schematic;
using zener::ui::samples::GestureFixture;

struct DrawnText {
    QString text;
    QRectF bounds;
    bool upright{};
};

class RecordingPaintEngine : public QPaintEngine {
public:
    RecordingPaintEngine()
        : QPaintEngine(PaintEngineFeatures())
    {
    }

    bool begin(QPaintDevice*) override { return true; }
    bool end() override { return true; }
    void updateState(const QPaintEngineState&) override {}
    void drawPixmap(const QRectF&, const QPixmap&, const QRectF&) override {}
    Type type() const override { return User; }

    void drawTextItem(const QPointF& origin, const QTextItem& item) override
    {
        const auto transform = painter()->combinedTransform();
        const QRectF local(origin.x(), origin.y() - item.ascent(), item.width(), item.ascent() + item.descent());
        const bool isUpright = transform.m11() > 0 && transform.m22() > 0 && std::abs(transform.m12()) < 1e-6 &&
                               std::abs(transform.m21()) < 1e-6;
        texts.push_back({item.text(), transform.mapRect(local), isUpright});
    }

    std::vector<DrawnText> texts;
};

class RecordingPaintDevice : public QPaintDevice {
public:
    explicit RecordingPaintDevice(QSize canvasSize)
        : dimensions(canvasSize)
    {
    }

    QPaintEngine* paintEngine() const override { return &engine; }

    const std::vector<DrawnText>& recordedTexts() const { return engine.texts; }

protected:
    int metric(PaintDeviceMetric metric) const override
    {
        switch (metric) {
        case PdmWidth:
            return dimensions.width();
        case PdmHeight:
            return dimensions.height();
        case PdmDpiX:
        case PdmDpiY:
            return 96;
        case PdmDevicePixelRatio:
        case PdmDevicePixelRatioScaled:
            return 1;
        default:
            return 1;
        }
    }

private:
    QSize dimensions;
    mutable RecordingPaintEngine engine;
};

class SupplyCanvasTests : public GestureFixture {
protected:
    Circuit supplyCircuit(const std::string& libraryId, std::map<std::string, double> parameters,
                          std::int64_t rotation = 0) const
    {
        Schematic schematic{library};
        schematic.place({.id = "5b0c7f0e-3a52-4c55-9a0e-0d5a3f1f6a01",
                         .reference = "V1",
                         .library_id = libraryId,
                         .rotation = rotation,
                         .parameters = std::move(parameters)});
        return schematic.circuit();
    }

    std::vector<DrawnText> drawTextsOf(const Circuit& circuit)
    {
        canvas.setCircuit(circuit, zener::schematic::findNets(circuit));
        RecordingPaintDevice device(canvas.size());
        QPainter painter(&device);
        canvas.draw(painter);
        painter.end();
        return device.recordedTexts();
    }

    static std::optional<DrawnText> findText(const std::vector<DrawnText>& texts, const QString& expected)
    {
        const auto found = std::ranges::find(texts, expected, &DrawnText::text);
        return found == texts.end() ? std::nullopt : std::optional(*found);
    }

    const zener::library::ComponentLibrary library{ZENER_LIBRARY_DIR};
};

struct DcValueCase {
    double voltage;
    const char* expectedText;
    const char* name;
};

class DcSupplyValueTextTests : public SupplyCanvasTests, public ::testing::WithParamInterface<DcValueCase> {};

TEST_P(DcSupplyValueTextTests, CanvasShowsSignedVoltage)
{
    const auto circuit = supplyCircuit("dc_supply", {{"voltage", GetParam().voltage}});

    const auto texts = drawTextsOf(circuit);

    EXPECT_TRUE(findText(texts, GetParam().expectedText).has_value());
}

INSTANTIATE_TEST_SUITE_P(PolaritiesAndZero, DcSupplyValueTextTests,
                         ::testing::Values(DcValueCase{12.0, "+12 V", "Positive"},
                                           DcValueCase{-12.0, "-12 V", "Negative"}, DcValueCase{0.0, "0 V", "Zero"}),
                         [](const auto& tested) { return tested.param.name; });

TEST_F(SupplyCanvasTests, AcSupplyShowsAmplitudeAndFrequencyWithoutOffset)
{
    const auto circuit = supplyCircuit("ac_supply", {{"amplitude", 1.0}, {"frequency", 100.0}, {"offset", 2.5}});

    const auto texts = drawTextsOf(circuit);

    EXPECT_TRUE(findText(texts, "1 V 100 Hz").has_value());
}

class RotatedSupplyValueTests : public SupplyCanvasTests, public ::testing::WithParamInterface<std::int64_t> {};

TEST_P(RotatedSupplyValueTests, ValueIsUprightOutsideSymbolAndSeparateFromReference)
{
    const auto circuit = supplyCircuit("dc_supply", {{"voltage", 12.0}}, GetParam());
    const auto center = canvas.toView(circuit.components.front().position);
    const auto pin = canvas.toView(circuit.components.front().pins.front().position);
    const auto symbolAndLead = QRectF(center.x() - 20.0, center.y() - 20.0, 40.0, 40.0).united(QRectF(pin, QSizeF(1, 1)));

    const auto texts = drawTextsOf(circuit);

    const auto value = findText(texts, "+12 V");
    const auto reference = findText(texts, "V1");
    ASSERT_TRUE(value.has_value());
    ASSERT_TRUE(reference.has_value());
    EXPECT_TRUE(value->upright);
    EXPECT_FALSE(value->bounds.intersects(symbolAndLead));
    EXPECT_FALSE(value->bounds.intersects(reference->bounds));
}

INSTANTIATE_TEST_SUITE_P(FourRotations, RotatedSupplyValueTests, ::testing::Values(0, 90, 180, 270),
                         [](const auto& tested) { return "Rotation" + std::to_string(tested.param); });

struct UprightSupplyCase {
    std::string libraryId;
    std::int64_t rotation;
    const char* name;
};

class UprightSupplyMarkTests : public SupplyCanvasTests, public ::testing::WithParamInterface<UprightSupplyCase> {};

TEST_P(UprightSupplyMarkTests, MarkInsideCircleStaysUprightWhenRotated)
{
    const auto& [libraryId, rotation, name] = GetParam();
    const auto upright = supplyCircuit(libraryId, {}, 0);
    const auto rotated = supplyCircuit(libraryId, {}, rotation);
    const auto center = canvas.toView(upright.components.front().position).toPoint();
    const QRect interior(center.x() - 13, center.y() - 13, 27, 27);
    canvas.setCircuit(upright, zener::schematic::findNets(upright));
    const auto expected = image().copy(interior);

    canvas.setCircuit(rotated, zener::schematic::findNets(rotated));

    EXPECT_EQ(image().copy(interior), expected);
}

INSTANTIATE_TEST_SUITE_P(BothSupplies, UprightSupplyMarkTests,
                         ::testing::Values(UprightSupplyCase{"dc_supply", 180, "DcSupply"},
                                           UprightSupplyCase{"ac_supply", 90, "AcSupply"}),
                         [](const auto& tested) { return tested.param.name; });

}
