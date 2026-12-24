#include "CanvasFixture.hpp"

#include <zener/ui/ComponentLibraryPanel.hpp>

#include <QCoreApplication>
#include <QDragEnterEvent>
#include <QDragLeaveEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QImage>
#include <QMimeData>
#include <QPainter>

#include <gtest/gtest.h>

#include <memory>
#include <string>

namespace {

using zener::contracts::PlaceComponent;
using zener::contracts::SimulationState;
using zener::ui::componentMimeType;
using zener::ui::samples::CanvasFixture;
using zener::ui::samples::gridPoint;

std::unique_ptr<QMimeData> componentPayload(const QByteArray& libraryId)
{
    auto mime = std::make_unique<QMimeData>();
    mime->setData(componentMimeType, libraryId);
    return mime;
}

class WiringCanvasDragDropTests : public CanvasFixture {
protected:
    QImage image() const
    {
        QImage drawn(canvas.size(), QImage::Format_RGB32);
        drawn.fill(Qt::black);
        QPainter painter(&drawn);
        canvas.draw(painter);
        return drawn;
    }

    bool sendDragEnter(QPointF position, QMimeData& mime)
    {
        QDragEnterEvent event(position.toPoint(), Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&canvas, &event);
        return event.isAccepted();
    }

    bool sendDragMove(QPointF position, QMimeData& mime)
    {
        QDragMoveEvent event(position.toPoint(), Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&canvas, &event);
        return event.isAccepted();
    }

    bool sendDrop(QPointF position, QMimeData& mime)
    {
        QDropEvent event(position, Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&canvas, &event);
        return event.isAccepted();
    }
};

TEST_F(WiringCanvasDragDropTests, DragEnterAndMoveAcceptComponentPayloadAndShowPreview)
{
    const auto empty = image();
    const auto mime = componentPayload("resistor");
    const auto target = canvas.toView(gridPoint(2, -1));

    const auto entered = sendDragEnter(target, *mime);
    const auto moved = sendDragMove(target, *mime);

    EXPECT_TRUE(entered);
    EXPECT_TRUE(moved);
    EXPECT_TRUE(commands.empty());
    EXPECT_NE(image(), empty);
}

TEST_F(WiringCanvasDragDropTests, DragLeaveClearsPreview)
{
    const auto empty = image();
    const auto mime = componentPayload("resistor");
    const auto target = canvas.toView(gridPoint(1, 2));
    sendDragEnter(target, *mime);
    sendDragMove(target, *mime);

    QDragLeaveEvent leave;
    QCoreApplication::sendEvent(&canvas, &leave);

    EXPECT_EQ(image(), empty);
    EXPECT_TRUE(commands.empty());
}

TEST_F(WiringCanvasDragDropTests, DropEmitsPlaceComponentSnappedToGrid)
{
    const auto mime = componentPayload("resistor");
    const auto nearGrid = canvas.toView(gridPoint(2, -1)) + QPointF(3, -4);
    sendDragEnter(nearGrid, *mime);

    const auto dropped = sendDrop(nearGrid, *mime);

    EXPECT_TRUE(dropped);
    const auto placed = emitted<PlaceComponent>();
    ASSERT_EQ(placed.size(), 1U);
    EXPECT_EQ(placed.front().library_id, "resistor");
    EXPECT_EQ(placed.front().position, gridPoint(2, -1));
    EXPECT_EQ(placed.front().rotation, 0);
}

TEST_F(WiringCanvasDragDropTests, DropRejectsEmptyPayload)
{
    const auto mime = componentPayload("");
    const auto target = canvas.toView(gridPoint(0, 0));

    const auto entered = sendDragEnter(target, *mime);
    const auto dropped = sendDrop(target, *mime);

    EXPECT_FALSE(entered);
    EXPECT_FALSE(dropped);
    EXPECT_TRUE(commands.empty());
}

class WiringCanvasDragDropStateTests : public WiringCanvasDragDropTests,
                                       public ::testing::WithParamInterface<SimulationState> {};

TEST_P(WiringCanvasDragDropStateTests, DropIsRejectedWhileSimulating)
{
    canvas.setSimulation({.state = GetParam()});
    const auto mime = componentPayload("resistor");
    const auto target = canvas.toView(gridPoint(0, 0));

    const auto entered = sendDragEnter(target, *mime);
    const auto dropped = sendDrop(target, *mime);

    EXPECT_FALSE(entered);
    EXPECT_FALSE(dropped);
    EXPECT_TRUE(commands.empty());
}

INSTANTIATE_TEST_SUITE_P(ActiveStates, WiringCanvasDragDropStateTests,
                         ::testing::Values(SimulationState::Running, SimulationState::Paused));

}
