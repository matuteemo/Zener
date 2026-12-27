#include <zener/ui/ComponentLibraryPanel.hpp>

#include <zener/ui/UiIcons.hpp>

#include <QAction>
#include <QDrag>
#include <QLineEdit>
#include <QMimeData>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QVBoxLayout>

#include <vector>

namespace zener::ui {

namespace {

constexpr int itemIconSize = 24;

struct ComponentEntry {
    const char* label;
    const char* libraryId;
};

struct ComponentCategory {
    const char* title;
    std::vector<ComponentEntry> entries;
};

const std::vector<ComponentCategory>& componentCategories()
{
    static const std::vector<ComponentCategory> categories{
        {"Sources",
         {{"DC source", "dc_source"},
          {"AC source", "ac_source"},
          {"Pulse source", "pulse_source"},
          {"DC supply", "dc_supply"},
          {"AC supply", "ac_supply"},
          {"Ground", "ground"}}},
        {"Passives",
         {{"Resistor", "resistor"},
          {"Capacitor", "capacitor"},
          {"Inductor", "inductor"},
          {"Potentiometer", "potentiometer"}}},
        {"Switches", {{"Switch", "switch"}, {"Push button", "push_button"}}},
        {"Semiconductors",
         {{"Diode", "diode"},
          {"LED", "led"},
          {"Red LED", "led_red"},
          {"Yellow LED", "led_yellow"},
          {"Green LED", "led_green"},
          {"Blue LED", "led_blue"},
          {"White LED", "led_white"},
          {"NPN transistor", "npn"},
          {"PNP transistor", "pnp"},
          {"N-channel MOSFET", "nmos"},
          {"P-channel MOSFET", "pmos"},
          {"Operational amplifier", "op_amp"},
          {"Instrumentation amplifier", "instrumentation_amplifier"}}},
        {"Instruments", {{"Oscilloscope", "oscilloscope"}, {"Multimeter", "multimeter"}}}};
    return categories;
}

class ComponentTreeWidget : public QTreeWidget {
public:
    explicit ComponentTreeWidget(QWidget* parent = nullptr)
        : QTreeWidget(parent)
    {
        setHeaderHidden(true);
        setDragEnabled(true);
        setDragDropMode(QAbstractItemView::DragOnly);
        setIconSize(QSize(itemIconSize, itemIconSize));
    }

protected:
    void startDrag(Qt::DropActions) override
    {
        auto* item = currentItem();
        if (item == nullptr || !item->flags().testFlag(Qt::ItemIsDragEnabled)) {
            return;
        }
        const auto libraryId = item->data(0, Qt::UserRole).toString();
        if (libraryId.isEmpty()) {
            return;
        }
        auto* mime = new QMimeData;
        mime->setData(componentMimeType, libraryId.toUtf8());
        auto* drag = new QDrag(this);
        drag->setMimeData(mime);
        drag->setPixmap(item->icon(0).pixmap(itemIconSize, itemIconSize));
        drag->exec(Qt::CopyAction);
    }
};

void applyFilter(QTreeWidget& tree, const QString& rawQuery)
{
    const auto query = rawQuery.trimmed();
    for (int top = 0; top < tree.topLevelItemCount(); ++top) {
        auto* category = tree.topLevelItem(top);
        int visibleChildren = 0;
        for (int child = 0; child < category->childCount(); ++child) {
            auto* item = category->child(child);
            const bool matches = query.isEmpty() || item->text(0).contains(query, Qt::CaseInsensitive);
            item->setHidden(!matches);
            if (matches) {
                ++visibleChildren;
            }
        }
        category->setHidden(visibleChildren == 0);
        if (visibleChildren > 0 && !query.isEmpty()) {
            category->setExpanded(true);
        }
    }
}

}

ComponentLibraryPanel::ComponentLibraryPanel(QWidget* parent)
    : QDockWidget("Components", parent)
{
    setObjectName("componentLibraryDock");
    setFeatures(DockWidgetClosable | DockWidgetMovable | DockWidgetFloatable);
    setAllowedAreas(Qt::AllDockWidgetAreas);

    auto* toggle = toggleViewAction();
    toggle->setText("Components");
    toggle->setIcon(toolbarIcon(ToolbarIcon::Library));
    toggle->setToolTip("Components");

    auto* content = new QWidget(this);
    auto* layout = new QVBoxLayout(content);
    layout->setContentsMargins(6, 6, 6, 6);
    layout->setSpacing(6);

    auto* search = new QLineEdit(content);
    search->setPlaceholderText("Search components...");
    search->setClearButtonEnabled(true);

    auto* tree = new ComponentTreeWidget(content);
    tree->setObjectName("componentTree");
    for (const auto& [title, entries] : componentCategories()) {
        auto* category = new QTreeWidgetItem(tree, {title});
        category->setFlags(Qt::ItemIsEnabled);
        for (const auto& [label, libraryId] : entries) {
            const auto icon = componentIcon(libraryId);
            auto* item = new QTreeWidgetItem(category, {label});
            item->setIcon(0, icon);
            item->setData(0, Qt::UserRole, QString::fromUtf8(libraryId));
            item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsDragEnabled);
            auto* action = new QAction(icon, label, this);
            action->setToolTip(label);
            connect(action, &QAction::triggered, this, [this, id = std::string(libraryId)] { emit componentChosen(id); });
        }
        category->setExpanded(true);
    }

    connect(search, &QLineEdit::textChanged, this, [tree](const QString& text) { applyFilter(*tree, text); });
    connect(tree, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem* item, int) {
        if (item == nullptr || !item->flags().testFlag(Qt::ItemIsEnabled)) {
            return;
        }
        const auto libraryId = item->data(0, Qt::UserRole).toString().toStdString();
        if (!libraryId.empty()) {
            emit componentChosen(libraryId);
        }
    });

    layout->addWidget(search);
    layout->addWidget(tree, 1);
    setWidget(content);
}

void ComponentLibraryPanel::setPlacementEnabled(bool enabled)
{
    if (auto* tree = findChild<QTreeWidget*>("componentTree")) {
        tree->setDragEnabled(enabled);
        for (int top = 0; top < tree->topLevelItemCount(); ++top) {
            auto* category = tree->topLevelItem(top);
            for (int child = 0; child < category->childCount(); ++child) {
                auto* item = category->child(child);
                item->setFlags(enabled ? (Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsDragEnabled)
                                       : Qt::NoItemFlags);
            }
        }
    }
    auto* toggle = toggleViewAction();
    for (auto* action : findChildren<QAction*>()) {
        if (action != toggle) {
            action->setEnabled(enabled);
        }
    }
}

}
