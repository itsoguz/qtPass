#include <QApplication>
#include <QMainWindow>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTableWidget>
#include <QHeaderView>
#include <QPushButton>
#include <QMap>
#include <QPair>
#include <QInputDialog>
#include <QMessageBox>
#include <QClipboard>
#include <QCryptographicHash>
#include <QFile>
#include <QDataStream>

QMap<QString, QPair<QString, QString>> passwords;       // QMap <Service, QPair<Username, Password>>

QMainWindow* mainWindow;
QTableWidget* passwordTable;

QPushButton* addButton;
QPushButton* copyButton;
QPushButton* removeButton;

bool verifyMasterPassword();

void addPassword();
void copyPassword();
void removePassword();
void savePasswords();
void loadPasswords();
void setupUI();

int main(int argc, char* argv[]) {

    QApplication app(argc, argv);
    setupUI();

    if (verifyMasterPassword()) {
        loadPasswords();
        mainWindow->show();
    }
    else {
        QMessageBox::critical(nullptr, "Error!", "Wrong master password!");
    }

    return app.exec();

}

void setupUI() {

    mainWindow = new QMainWindow;
    mainWindow->setWindowTitle("qtPass: Password Manager");
    mainWindow->setMinimumSize(600, 400);

    QWidget* centralWidget = new QWidget;
    QVBoxLayout* mainLayout = new QVBoxLayout(centralWidget);

    passwordTable = new QTableWidget(0, 3);
    passwordTable->setHorizontalHeaderLabels({"Service", "Username", "Password"});
    passwordTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    passwordTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    passwordTable->setSelectionBehavior(QAbstractItemView::SelectRows);

    mainLayout->addWidget(passwordTable);

    QHBoxLayout* buttonLayout = new QHBoxLayout;

    addButton = new QPushButton("Add Password");
    copyButton = new QPushButton("Copy Password");
    removeButton = new QPushButton("Remove Password");

    QObject::connect(addButton, &QPushButton::clicked, addPassword);
    QObject::connect(copyButton, &QPushButton::clicked, copyPassword);
    QObject::connect(removeButton, &QPushButton::clicked, removePassword);
    QObject::connect(QApplication::instance(), &QCoreApplication::aboutToQuit, savePasswords);

    buttonLayout->addWidget(addButton);
    buttonLayout->addWidget(copyButton);
    buttonLayout->addWidget(removeButton);

    mainLayout->addLayout(buttonLayout);


    mainWindow->setCentralWidget(centralWidget);

}

void addPassword() {
    QString service = QInputDialog::getText(nullptr, "Add Password", "Service");

    if (service.isEmpty())
        return;

    QString username = QInputDialog::getText(nullptr, "Add Password", "Username");
    QString password = QInputDialog::getText(nullptr, "Add Password", "Password");

    passwords[service] = qMakePair(username, password);

    int row = passwordTable->rowCount();
    passwordTable->insertRow(row);
    passwordTable->setItem(row, 0, new QTableWidgetItem(service));
    passwordTable->setItem(row, 1, new QTableWidgetItem(username));
    passwordTable->setItem(row, 2, new QTableWidgetItem("********"));   // Mask the password

}

void copyPassword() {
    int row = passwordTable->currentRow();
    if (row >= 0) {
        QString service = passwordTable->item(row, 0)->text();      // service is the Key for the Map data structure
        QApplication::clipboard()->setText(passwords[service].second);
        QMessageBox::information(nullptr, "Copied", "Password has been copied to clipboard.");
    }

}

void removePassword() {
    int row = passwordTable->currentRow();
    if (row >= 0) {
        QString service = passwordTable->item(row, 0)->text();
        passwords.remove(service);
        passwordTable->removeRow(row);
    }

}

bool verifyMasterPassword() {
    QString input = QInputDialog::getText(nullptr, "Master Password", "Enter Master Password", QLineEdit::Password);
    if (input.isEmpty())
        return false;

    QString storedHash = QCryptographicHash::hash(
        QString("1234").toUtf8(),
        QCryptographicHash::Sha256
                            ).toHex();

    QString inputHash = QCryptographicHash::hash(
        input.toUtf8(),
        QCryptographicHash::Sha256
                            ).toHex();

    return storedHash == inputHash;
}

void savePasswords() {
    // Gmail|oguz@gmail.com|123456\n
    QString data;

    for (const auto& [key, value] : passwords.asKeyValueRange()) {
        data += key + "|" + value.first + "|" + value.second + "\n";
    }

    QFile file("passwords.dat");
    if (file.open(QIODevice::WriteOnly)) {
        QDataStream out(&file);
        out << data;
        file.close();
    }

}

void loadPasswords() {
    QFile file("passwords.dat");

    if (file.open(QIODevice::ReadOnly)) {
        QDataStream in(&file);
        QString data;
        in >> data;

        QStringList entries = data.split("\n");

        for (const QString& entry : entries) {
            QStringList parts = entry.split('|');
            if (parts.size() == 3) {
                passwords[parts[0]] = qMakePair(parts[1], parts[2]);

                int row = passwordTable->rowCount();
                passwordTable->insertRow(row);
                passwordTable->setItem(row, 0, new QTableWidgetItem(parts[0]));
                passwordTable->setItem(row, 1, new QTableWidgetItem(parts[1]));
                passwordTable->setItem(row, 2, new QTableWidgetItem("********"));
            }
        }
        file.close();
    }
}
