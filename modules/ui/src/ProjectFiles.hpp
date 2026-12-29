#pragma once

#include <zener/session/ISession.hpp>

#include <QString>
#include <QStringList>

#include <optional>

class QSettings;
class QWidget;

namespace zener::ui {

enum class UnsavedChoice { Save, Discard, Cancel };
enum class OutsideChoice { Load, Replace, Cancel };

QString formatWindowTitle(const session::ProjectView& project);
QString ensureZenerExtension(const QString& path);
QStringList loadRecentProjects(const QSettings& settings);
QStringList recordRecentProject(QStringList current, const QString& path);
void saveRecentProjects(QSettings& settings, const QStringList& paths);
UnsavedChoice askUnsavedChanges(QWidget* parent);
OutsideChoice askOutsideChanges(QWidget* parent, bool canLoad);
std::optional<QString> chooseProjectToOpen(QWidget* parent, const QString& startDirectory);
std::optional<QString> chooseProjectToSaveAs(QWidget* parent, const QString& startDirectory);

}
