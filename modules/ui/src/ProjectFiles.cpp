#include "ProjectFiles.hpp"

#include <QAbstractButton>
#include <QFileDialog>
#include <QFileInfo>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>

namespace zener::ui {

namespace {

constexpr int maxRecentProjects = 10;
constexpr auto recentProjectsKey = "projects/recent";
constexpr auto projectExtension = ".zener";

QStringList deduplicateAndTrim(const QStringList& input)
{
    QStringList result;
    for (const auto& entry : input) {
        if (!entry.isEmpty() && !result.contains(entry)) {
            result.append(entry);
            if (result.size() == maxRecentProjects) {
                break;
            }
        }
    }
    return result;
}

}

QString formatWindowTitle(const session::ProjectView& project)
{
    QString name = "Untitled";
    if (project.path && !project.path->empty()) {
        name = QFileInfo(QString::fromStdString(*project.path)).fileName();
        if (name.endsWith(projectExtension)) {
            name.chop(static_cast<qsizetype>(std::char_traits<char>::length(projectExtension)));
        }
        if (name.isEmpty()) {
            name = "Untitled";
        }
    }
    if (project.modified) {
        name += '*';
    }
    return name + " — Zener";
}

QString ensureZenerExtension(const QString& path)
{
    if (path.endsWith(projectExtension)) {
        return path;
    }
    return path + projectExtension;
}

QStringList loadRecentProjects(const QSettings& settings)
{
    return deduplicateAndTrim(settings.value(recentProjectsKey).toStringList());
}

QStringList recordRecentProject(QStringList current, const QString& path)
{
    if (path.isEmpty()) {
        return deduplicateAndTrim(current);
    }
    current.removeAll(path);
    current.prepend(path);
    return deduplicateAndTrim(current);
}

void saveRecentProjects(QSettings& settings, const QStringList& paths)
{
    settings.setValue(recentProjectsKey, deduplicateAndTrim(paths));
    settings.sync();
}

UnsavedChoice askUnsavedChanges(QWidget* parent)
{
    QMessageBox box(parent);
    box.setWindowTitle("Unsaved changes");
    box.setIcon(QMessageBox::Question);
    box.setText("This project has unsaved changes.");
    box.setInformativeText("Do you want to save them before continuing?");
    box.setStandardButtons(QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
    box.setDefaultButton(QMessageBox::Save);
    switch (box.exec()) {
    case QMessageBox::Save:
        return UnsavedChoice::Save;
    case QMessageBox::Discard:
        return UnsavedChoice::Discard;
    default:
        return UnsavedChoice::Cancel;
    }
}

OutsideChoice askOutsideChanges(QWidget* parent, bool canLoad)
{
    QMessageBox box(parent);
    box.setWindowTitle("Project changed outside Zener");
    box.setIcon(QMessageBox::Warning);
    box.setText("The project files changed outside Zener since they were last read or saved.");
    box.setInformativeText("Loading the files from disk will discard your unsaved changes.");
    auto* loadButton = box.addButton("Load", QMessageBox::ActionRole);
    loadButton->setEnabled(canLoad);
    auto* replaceButton = box.addButton("Replace", QMessageBox::DestructiveRole);
    box.setStandardButtons(QMessageBox::Cancel);
    box.setDefaultButton(QMessageBox::Cancel);
    box.exec();
    const auto* clicked = box.clickedButton();
    if (clicked == loadButton) {
        return OutsideChoice::Load;
    }
    if (clicked == replaceButton) {
        return OutsideChoice::Replace;
    }
    return OutsideChoice::Cancel;
}

std::optional<QString> chooseProjectToOpen(QWidget* parent, const QString& startDirectory)
{
    QFileDialog dialog(parent, "Open project", startDirectory);
    dialog.setFileMode(QFileDialog::Directory);
    dialog.setOption(QFileDialog::ShowDirsOnly, true);
    if (dialog.exec() != QDialog::Accepted || dialog.selectedFiles().isEmpty()) {
        return std::nullopt;
    }
    return dialog.selectedFiles().front();
}

std::optional<QString> chooseProjectToSaveAs(QWidget* parent, const QString& startDirectory)
{
    QFileDialog dialog(parent, "Save project as", startDirectory);
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    dialog.setFileMode(QFileDialog::AnyFile);
    dialog.setOption(QFileDialog::DontConfirmOverwrite, true);
    dialog.setDefaultSuffix("zener");
    if (dialog.exec() != QDialog::Accepted || dialog.selectedFiles().isEmpty()) {
        return std::nullopt;
    }
    return ensureZenerExtension(dialog.selectedFiles().front());
}

}
