#include "FakeSession.hpp"
#include "MainWindowFixture.hpp"

#include <zener/library/ComponentLibrary.hpp>
#include <zener/ui/ComponentLibraryPanel.hpp>
#include <zener/ui/ParameterDialog.hpp>
#include <zener/ui/UiIcons.hpp>

#include <QImage>
#include <QLabel>
#include <QLineEdit>
#include <QTreeWidget>
#include <QTreeWidgetItem>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <map>
#include <string>
#include <variant>
#include <vector>

namespace {

using ::testing::NiceMock;
using ::testing::UnorderedElementsAre;
using zener::contracts::Component;
using zener::contracts::PlaceComponent;
using zener::contracts::SimulationState;
using zener::ui::componentIcon;
using zener::ui::ComponentLibraryPanel;
using zener::ui::ParameterDialog;
using zener::ui::samples::at;
using zener::ui::samples::FakeSession;
using zener::ui::samples::MainWindowFixture;

constexpr int iconSampleSize = 24;

QImage renderIcon(const QIcon& icon)
{
    return icon.pixmap(iconSampleSize, iconSampleSize).toImage().convertToFormat(QImage::Format_ARGB32);
}

bool isBlank(const QImage& image)
{
    if (image.isNull()) {
        return true;
    }
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            if (qAlpha(image.pixel(x, y)) != 0) {
                return false;
            }
        }
    }
    return true;
}

class ComponentLibraryPanelTests : public MainWindowFixture {
protected:
    void SetUp() override { ASSERT_NO_FATAL_FAILURE(open(session)); }

    void TearDown() override { window.reset(); }

    ComponentLibraryPanel* libraryPanel() const { return window->findChild<ComponentLibraryPanel*>(); }

    QTreeWidget* componentTree() const
    {
        auto* panel = libraryPanel();
        return panel != nullptr ? panel->findChild<QTreeWidget*>() : nullptr;
    }

    QLineEdit* searchInput() const
    {
        auto* panel = libraryPanel();
        return panel != nullptr ? panel->findChild<QLineEdit*>() : nullptr;
    }

    QTreeWidgetItem* categoryNamed(const QString& title) const
    {
        auto* tree = componentTree();
        if (tree == nullptr) {
            return nullptr;
        }
        for (int index = 0; index < tree->topLevelItemCount(); ++index) {
            auto* item = tree->topLevelItem(index);
            if (item->text(0) == title) {
                return item;
            }
        }
        return nullptr;
    }

    std::vector<QTreeWidgetItem*> allComponentItems() const
    {
        std::vector<QTreeWidgetItem*> found;
        auto* tree = componentTree();
        if (tree == nullptr) {
            return found;
        }
        for (int top = 0; top < tree->topLevelItemCount(); ++top) {
            auto* category = tree->topLevelItem(top);
            for (int child = 0; child < category->childCount(); ++child) {
                found.push_back(category->child(child));
            }
        }
        return found;
    }

    QTreeWidgetItem* itemForLibraryId(const QString& libraryId) const
    {
        for (auto* item : allComponentItems()) {
            if (item->data(0, Qt::UserRole).toString() == libraryId) {
                return item;
            }
        }
        return nullptr;
    }

    NiceMock<FakeSession> session;
};

TEST_F(ComponentLibraryPanelTests, PanelIsDockedLeftAndMovableByDefault)
{
    auto* panel = libraryPanel();
    ASSERT_NE(panel, nullptr);
    window->show();

    const auto features = panel->features();
    EXPECT_TRUE(panel->isVisible());
    EXPECT_EQ(window->dockWidgetArea(panel), Qt::LeftDockWidgetArea);
    EXPECT_TRUE(features.testFlag(QDockWidget::DockWidgetClosable));
    EXPECT_TRUE(features.testFlag(QDockWidget::DockWidgetMovable));
    EXPECT_TRUE(features.testFlag(QDockWidget::DockWidgetFloatable));
}

TEST_F(ComponentLibraryPanelTests, PanelListsAllCategoriesAndShippedComponents)
{
    auto* tree = componentTree();
    ASSERT_NE(tree, nullptr);

    std::map<QString, std::vector<std::string>> offered;
    for (int top = 0; top < tree->topLevelItemCount(); ++top) {
        auto* category = tree->topLevelItem(top);
        for (int child = 0; child < category->childCount(); ++child) {
            offered[category->text(0)].push_back(category->child(child)->data(0, Qt::UserRole).toString().toStdString());
        }
    }

    EXPECT_THAT(offered["Sources"],
                UnorderedElementsAre("dc_source", "ac_source", "pulse_source", "dc_supply", "ac_supply", "ground"));
    EXPECT_THAT(offered["Passives"], UnorderedElementsAre("resistor", "capacitor", "inductor", "potentiometer"));
    EXPECT_THAT(offered["Switches"], UnorderedElementsAre("switch", "push_button"));
    EXPECT_THAT(offered["Semiconductors"],
                UnorderedElementsAre("diode", "led", "led_red", "led_yellow", "led_green", "led_blue", "led_white",
                                     "npn", "pnp", "nmos", "pmos", "op_amp", "instrumentation_amplifier"));
    EXPECT_THAT(offered["Instruments"], UnorderedElementsAre("oscilloscope", "multimeter"));
}

TEST_F(ComponentLibraryPanelTests, ComponentIconsAreDistinctAndMatchSymbolIcons)
{
    const auto items = allComponentItems();
    ASSERT_EQ(items.size(), 27U);

    std::vector<QImage> rendered;
    for (auto* item : items) {
        const auto libraryId = item->data(0, Qt::UserRole).toString().toStdString();
        const auto itemImage = renderIcon(item->icon(0));
        const auto symbolImage = renderIcon(componentIcon(libraryId));
        EXPECT_FALSE(isBlank(itemImage)) << libraryId;
        EXPECT_EQ(itemImage, symbolImage) << libraryId;
        for (const auto& previous : rendered) {
            EXPECT_NE(itemImage, previous) << libraryId;
        }
        rendered.push_back(itemImage);
    }
}

TEST_F(ComponentLibraryPanelTests, ClickingEntryStartsPlacement)
{
    auto* tree = componentTree();
    ASSERT_NE(tree, nullptr);
    auto* resistor = itemForLibraryId("resistor");
    ASSERT_NE(resistor, nullptr);

    emit tree->itemClicked(resistor, 0);
    click(at(0, 10));

    ASSERT_EQ(session.executed.size(), 1U);
    ASSERT_TRUE(std::holds_alternative<PlaceComponent>(session.executed.front()));
    EXPECT_EQ(std::get<PlaceComponent>(session.executed.front()).library_id, "resistor");
}

TEST_F(ComponentLibraryPanelTests, SearchFiltersCaseInsensitivelyAndHidesEmptyCategories)
{
    auto* search = searchInput();
    ASSERT_NE(search, nullptr);
    auto* passives = categoryNamed("Passives");
    auto* sources = categoryNamed("Sources");
    ASSERT_NE(passives, nullptr);
    ASSERT_NE(sources, nullptr);

    search->setText("RES");

    EXPECT_FALSE(passives->isHidden());
    EXPECT_TRUE(sources->isHidden());
    auto* resistor = itemForLibraryId("resistor");
    auto* capacitor = itemForLibraryId("capacitor");
    ASSERT_NE(resistor, nullptr);
    ASSERT_NE(capacitor, nullptr);
    EXPECT_FALSE(resistor->isHidden());
    EXPECT_TRUE(capacitor->isHidden());
}

TEST_F(ComponentLibraryPanelTests, SearchWithNoMatchHidesAllCategories)
{
    auto* search = searchInput();
    auto* tree = componentTree();
    ASSERT_NE(search, nullptr);
    ASSERT_NE(tree, nullptr);

    search->setText("zzznomatch");

    for (int top = 0; top < tree->topLevelItemCount(); ++top) {
        EXPECT_TRUE(tree->topLevelItem(top)->isHidden());
    }
}

TEST_F(ComponentLibraryPanelTests, ClearingSearchRestoresEveryCategoryAndComponent)
{
    auto* search = searchInput();
    auto* tree = componentTree();
    ASSERT_NE(search, nullptr);
    ASSERT_NE(tree, nullptr);

    search->setText("led");
    search->clear();

    EXPECT_EQ(tree->topLevelItemCount(), 5);
    for (int top = 0; top < tree->topLevelItemCount(); ++top) {
        EXPECT_FALSE(tree->topLevelItem(top)->isHidden());
    }
    const auto items = allComponentItems();
    ASSERT_EQ(items.size(), 27U);
    for (auto* item : items) {
        EXPECT_FALSE(item->isHidden()) << item->text(0).toStdString();
    }
}

class ComponentLibraryStateTests : public ComponentLibraryPanelTests,
                                   public ::testing::WithParamInterface<SimulationState> {};

TEST_P(ComponentLibraryStateTests, ActiveSimulationDisablesEveryComponent)
{
    const auto items = allComponentItems();
    ASSERT_EQ(items.size(), 27U);

    session.changeTo(GetParam());

    for (auto* item : items) {
        EXPECT_FALSE(item->flags().testFlag(Qt::ItemIsEnabled)) << item->text(0).toStdString();
    }
}

INSTANTIATE_TEST_SUITE_P(ActiveStates, ComponentLibraryStateTests,
                         ::testing::Values(SimulationState::Running, SimulationState::Paused));

class ParameterLabelTests : public ComponentLibraryPanelTests, public ::testing::WithParamInterface<std::string> {};

TEST_P(ParameterLabelTests, EveryParameterHasAReadableName)
{
    const zener::library::ComponentLibrary library{ZENER_LIBRARY_DIR};
    const auto descriptor = library.resolve(GetParam());
    ASSERT_TRUE(descriptor.has_value());
    const Component component{.library_id = GetParam(), .reference = "X1", .parameters = descriptor->parameters};

    const ParameterDialog dialog(component);

    const auto labels = dialog.findChildren<QLabel*>();
    EXPECT_EQ(labels.size(), static_cast<qsizetype>(descriptor->parameters.size() + 1));
    for (const auto* label : labels) {
        EXPECT_FALSE(descriptor->parameters.contains(label->text().toStdString())) << label->text().toStdString();
    }
}

INSTANTIATE_TEST_SUITE_P(EveryComponentWithParameters, ParameterLabelTests,
                         ::testing::Values("dc_source", "ac_source", "pulse_source", "resistor", "capacitor",
                                           "inductor", "potentiometer", "switch", "push_button", "diode", "led",
                                           "led_red", "led_yellow", "led_green", "led_blue", "led_white", "npn", "pnp",
                                           "nmos", "pmos", "op_amp", "instrumentation_amplifier", "oscilloscope",
                                           "multimeter"),
                         [](const auto& tested) {
                             std::string name = tested.param;
                             std::erase(name, '_');
                             return name;
                         });

}
