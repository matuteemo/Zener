#include <zener/contracts/Formats.hpp>
#include <zener/library/ComponentLibrary.hpp>
#include <zener/session/FileProjectStore.hpp>
#include <zener/session/Session.hpp>
#include <zener/sim/SpiceSimulator.hpp>
#include <zener/ui/MainWindow.hpp>

#include <QApplication>
#include <QCommandLineParser>
#include <QSettings>
#include <QTimer>

#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {

using zener::contracts::IComponentResolver;

class EmptyLibrary : public IComponentResolver {
public:
    std::optional<zener::contracts::ComponentDescriptor> resolve(std::string_view) const override { return {}; }
};

void loadCircuit(const std::string& path, zener::session::ISession& session)
{
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("cannot open the file");
    }
    const std::string text{std::istreambuf_iterator<char>(file), {}};
    for (const auto& command : zener::contracts::readCommands(text)) {
        if (const auto result = session.execute(command); !result.ok()) {
            throw std::runtime_error(result.message);
        }
    }
}

void allowMovingModalDialogs()
{
    constexpr auto disabledInterfaces = "QT_WAYLAND_DISABLED_INTERFACES";
    if (!qEnvironmentVariableIsSet(disabledInterfaces)) {
        qputenv(disabledInterfaces, "xdg_wm_dialog_v1");
    }
}

}

int main(int argumentCount, char** arguments)
{
    allowMovingModalDialogs();
    QApplication application(argumentCount, arguments);
    application.setOrganizationName("Zener");
    application.setApplicationName("Zener");
    QCommandLineParser options;
    options.addHelpOption();
    options.addOptions({{"library", "Directory of the components.", "directory", ZENER_LIBRARY_DIR},
                        {"circuit", "Circuit shown at startup.", "file", ZENER_SAMPLE_CIRCUIT_PATH},
                        {"worker", "Program that runs the simulation.", "file", ZENER_SPICE_WORKER_PATH},
                        {"quit-after-startup", "Check the startup files and quit."}});
    options.process(application);
    const auto libraryPath = options.value("library").toStdString();
    const auto circuitPath = options.value("circuit").toStdString();
    const auto workerPath = options.value("worker").toStdString();

    std::string error;
    const auto attempt = [&error](const std::string& failure, const auto& action) {
        try {
            action();
        } catch (const std::exception& exception) {
            error += (error.empty() ? "" : "; ") + failure + ": " + exception.what();
        }
    };

    std::unique_ptr<IComponentResolver> library = std::make_unique<EmptyLibrary>();
    attempt("cannot load the library " + libraryPath,
            [&] { library = std::make_unique<zener::library::ComponentLibrary>(libraryPath); });
    const bool hasLibrary = error.empty();
    zener::sim::SpiceSimulator simulator(workerPath);
    zener::session::FileProjectStore store;
    zener::session::Session session(*library, simulator, store);
    if (hasLibrary) {
        attempt("cannot load the circuit " + circuitPath, [&] {
            loadCircuit(circuitPath, session);
            session.takeAsInitialState();
        });
    }
    attempt("cannot run the simulator " + workerPath, [&] {
        if (!std::filesystem::is_regular_file(workerPath)) {
            throw std::runtime_error("the file does not exist");
        }
    });

    zener::ui::MainWindow window(session, *library);
    window.resize(1200, 800);
    QSettings settings;
    window.restoreLayoutState(settings);
    window.useSettings(settings);
    QObject::connect(&application, &QCoreApplication::aboutToQuit, &window,
                     [&] { window.saveLayoutState(settings); });
    window.show();
    if (!error.empty()) {
        std::cerr << "zener: " << error << '\n';
        window.reportError(QString::fromStdString(error));
    }
    if (options.isSet("quit-after-startup")) {
        QTimer::singleShot(0, &application,
                           [&] { QApplication::exit(error.empty() && window.isVisible() ? 0 : 1); });
    }
    return QApplication::exec();
}
