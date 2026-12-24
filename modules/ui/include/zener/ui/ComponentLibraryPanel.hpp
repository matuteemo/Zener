#pragma once

#include <QDockWidget>

#include <string>

namespace zener::ui {

inline constexpr auto componentMimeType = "application/x-zener-component";

class ComponentLibraryPanel : public QDockWidget {
    Q_OBJECT

public:
    explicit ComponentLibraryPanel(QWidget* parent = nullptr);

    void setPlacementEnabled(bool enabled);

signals:
    void componentChosen(const std::string& libraryId);
};

}
