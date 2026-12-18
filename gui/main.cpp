#include "main_window.hpp"
#include "phonebook/config.hpp"
#ifdef PHONEBOOK_WITH_POSTGRES
#include "phonebook/postgres_repository.hpp"
#endif
#include <QApplication>
#include <QCommandLineParser>
#include <QMessageBox>
#include <QStyleFactory>

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("PhoneBook"); QApplication::setApplicationVersion("1.0");
    app.setStyle(QStyleFactory::create("Fusion"));
    QCommandLineParser parser; parser.setApplicationDescription("Телефонный справочник — Qt Widgets");
    parser.addHelpOption(); parser.addVersionOption();
    parser.addOption({{"c", "config"}, "Путь к конфигурации", "file", "config/file.conf"});
    parser.process(app);
    try {
        const auto config = phonebook::AppConfig::load(std::filesystem::u8path(parser.value("config").toUtf8().toStdString()));
        std::unique_ptr<phonebook::IContactRepository> repository;
        QString label;
        if (config.storage == "file") {
            repository = std::make_unique<phonebook::FileContactRepository>(config.filePath);
            label = "файл " + QString::fromUtf8(config.filePath.u8string().c_str());
        } else {
#ifdef PHONEBOOK_WITH_POSTGRES
            repository = std::make_unique<phonebook::PostgresContactRepository>(config.postgresDsn);
            label = "PostgreSQL";
#else
            throw std::runtime_error("Эта сборка не содержит PostgreSQL. Соберите с PHONEBOOK_WITH_POSTGRES=ON");
#endif
        }
        phonebook::PhoneBookService service(std::move(repository));
        MainWindow window(service, label); window.show();
        return app.exec();
    } catch (const std::exception& e) {
        QMessageBox::critical(nullptr, "Не удалось открыть справочник", QString::fromUtf8(e.what()));
        return 1;
    }
}
