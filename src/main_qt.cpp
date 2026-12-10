#include "config/AppConfig.h"
#include "core/PhoneBook.h"
#include "storage/FileStorage.h"
#include "storage/PostgresStorage.h"
#include "ui/MainWindow.h"

#include <QApplication>
#include <QMessageBox>

#include <memory>

namespace {

std::unique_ptr<IContactStorage> createStorage(const AppConfig& config) {
    if (config.storageType == StorageType::Postgres) {
        return std::make_unique<PostgresStorage>(config.pgConnInfo);
    }
    return std::make_unique<FileStorage>(config.filePath);
}

} // namespace

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    try {
        AppConfig config = loadAppConfig("config.txt", argc, argv);
        auto storage = createStorage(config);
        PhoneBook phoneBook(std::move(storage));

        MainWindow window(phoneBook);
        window.show();
        return app.exec();
    } catch (const std::exception& ex) {
        QMessageBox::critical(
            nullptr,
            "Ошибка запуска",
            QString("Не удалось инициализировать приложение:\n%1").arg(QString::fromStdString(ex.what()))
        );
        return 1;
    }
}
