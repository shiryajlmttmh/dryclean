#include <QApplication>
#include <QStringList>
#include <string_view>

#include "gui/control_style.h"

int run_shop_tests(const QStringList& arguments);
int run_widget_tests(const QStringList& arguments);

int main(int argc, char* argv[]) {
    const auto suite = argc > 1 ? std::string_view(argv[1]) : std::string_view{};
    QStringList arguments{QStringLiteral("dryclean_tests")};
    for (int index = 2; index < argc; ++index) arguments.append(QString::fromLocal8Bit(argv[index]));
    if (suite == "shop") {
        QCoreApplication app(argc, argv);
        return run_shop_tests(arguments);
    }

    ControlStyleOwner style;
    QApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(false);
    style.install(app);
    return run_widget_tests(arguments);
}
