#include "game.h"
#include "graphwidget.h"
#include "storage.h"
#include "loginpassword.h"
#include "report.h"
#include <QLineEdit>
#include <QFormLayout>
#include <QDialogButtonBox>
#include <QFontDatabase>
#include <QFileDialog>
#include <QJsonArray>
#include <QJsonObject>
#include <QPdfWriter>
#include <QSaveFile>
#include <QSettings>
#include <QTextDocument>
#include <QDateTime>
#include <QImage>
#include <QPainter>
#include <memory>
#include <numeric>
#include <QApplication>
#include <QMainWindow>
#include <QStackedWidget>
#include <QScrollArea>
#include <QButtonGroup>
#include <QFrame>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QHeaderView>
#include <QTableWidget>
#include <QPushButton>
#include <QTextEdit>
#include <QSpinBox>
#include <QLabel>
#include <QMessageBox>
#include <QSignalBlocker>
#include <algorithm>

int main(int argc, char **argv)
{ //QT переменные
    QApplication app(argc, argv); 
    QMainWindow window;
    QWidget *central = new QWidget;
    QHBoxLayout *layout = new QHBoxLayout(central);
    QFrame *sidebar = new QFrame;
    QVBoxLayout *menu = new QVBoxLayout(sidebar);
    QButtonGroup *navigation = new QButtonGroup(sidebar);
    QStackedWidget *pages = new QStackedWidget;
    QScrollArea *solverScroll = new QScrollArea;
    QWidget *solverPage = new QWidget;
    QVBoxLayout *solverLayout = new QVBoxLayout(solverPage);
    QHBoxLayout *sizes = new QHBoxLayout;
    QSpinBox *rows = new QSpinBox;
    QSpinBox *columns = new QSpinBox;
    QTableWidget *table = new QTableWidget(3, 3);
    QHBoxLayout *buttons = new QHBoxLayout;
    QPushButton *solve = new QPushButton("Решить игру");
    QPushButton *clear = new QPushButton("Очистить");
    QPushButton *example = new QPushButton("Заполнить пример");
    QPushButton *save = new QPushButton("Сохранить в историю");
    QPushButton *exportPdf = new QPushButton("Экспорт PDF");
    QPushButton *showTables = new QPushButton("Симплекс-таблицы");
    showTables->hide();
    QHBoxLayout *outputButtons = new QHBoxLayout;
    QWidget *historyPage = new QWidget;
    QWidget *settingsPage = new QWidget;
    QTableWidget *history = new QTableWidget;
    QLabel *databaseStatus = new QLabel("Нет подключения к базе данных.");
    QLineEdit *host = new QLineEdit("127.0.0.1");
    QSpinBox *port = new QSpinBox;
    QLineEdit *database = new QLineEdit("matrix_game");
    QLineEdit *user = new QLineEdit;
    QLineEdit *password = new QLineEdit;
    QPushButton *connectDatabase = new QPushButton("Подключиться");
    QPushButton *testDatabase = new QPushButton("Проверить подключение");
    QPushButton *disconnectDatabase = new QPushButton("Отключиться");
    QPushButton *refreshHistory = new QPushButton("Обновить");
    QPushButton *openHistory = new QPushButton("Открыть");
    QPushButton *deleteHistory = new QPushButton("Удалить");
    auto storage = std::make_shared<Storage>();
    auto alreadySaved = std::make_shared<bool>(false);
    auto snapshot = std::make_shared<QJsonObject>();
    QTextEdit *result = new QTextEdit;
    GraphWidget *graphWidget = new GraphWidget;
//визуал
    window.setWindowTitle("Matrix");
    window.resize(1100, 760);
    window.setMinimumSize(720, 520);
    central->setObjectName("central");
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(210);
    solve->setObjectName("primaryButton");
    solverPage->setObjectName("solverPage");
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    menu->setContentsMargins(18, 30, 18, 22);
    menu->setSpacing(7);
    solverLayout->setContentsMargins(32, 30, 32, 30);
    solverLayout->setSpacing(14);
    sizes->setSpacing(12);
    buttons->setSpacing(10);
    central->setStyleSheet(R"(
        QWidget { font-family: "Helvetica Neue"; font-size: 13px; color: #e8edf7; }
        QWidget#central, QWidget#solverPage { background: #101725; }
        QFrame#sidebar { background: #0b111c; border-right: 1px solid #26344a; }
        QLabel { color: #aab8cd; }
        QLabel#brand { color: #f0f5ff; font-size: 20px; font-weight: 700; }
        QLabel#brandCaption { color: #72839c; font-size: 11px; }
        QLabel#pageTitle { color: #f1f5fb; font-size: 25px; font-weight: 700; }
        QLabel#sectionTitle { color: #dce7f7; font-size: 14px; font-weight: 600; }
        QLabel#helper { color: #91a2ba; font-size: 12px; }
        QPushButton { background: #243248; color: #dfe9f8; border: 1px solid #334661;
                      border-radius: 7px; padding: 10px 15px; font-weight: 600; }
        QPushButton:hover { background: #30425d; }
        QPushButton:pressed { background: #1c2a3d; }
        QPushButton#primaryButton { background: #3478df; border: 1px solid #4688ed; color: white; }
        QPushButton#primaryButton:hover { background: #488aef; }
        QPushButton#navigationButton { background: transparent; border: none; color: #9babbe;
                                       text-align: left; padding: 11px 13px; }
        QPushButton#navigationButton:hover { background: #172338; color: #ffffff; }
        QPushButton#navigationButton:checked { background: #203d66; color: #eaf3ff; }
        QTableWidget, QTextEdit { background: #182334; color: #edf3fd; border: 1px solid #31425a;
                                  border-radius: 7px; padding: 6px; selection-background-color: #356caf; }
        QTableWidget { gridline-color: #34445a; }
        QHeaderView::section { background: #223149; color: #cbd9ed; border: none;
                               border-right: 1px solid #31425a; border-bottom: 1px solid #31425a;
                               padding: 8px; font-weight: 600; }
        QTableCornerButton::section { background: #223149; border: none; }
        QLineEdit { background: #182334; color: #edf3fd; border: 1px solid #354965; border-radius: 6px; padding: 8px; }
        QPushButton:disabled { background: #1b2535; color: #738198; border-color: #29374a; }
        QSpinBox { background: #182334; color: #edf3fd; border: 1px solid #354965;
                   border-radius: 6px; padding: 6px; min-width: 62px; }
        QScrollArea { border: none; background: #101725; }
        QScrollBar:vertical { background: #101725; width: 10px; margin: 2px; }
        QScrollBar::handle:vertical { background: #425675; min-height: 28px; border-radius: 4px; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0px; }
    )");
    QLabel *brand = new QLabel("MATRIX");
    QLabel *brandCaption = new QLabel("ТЕОРИЯ ИГР");
    brand->setObjectName("brand");
    brandCaption->setObjectName("brandCaption");
    menu->addWidget(brand);
    menu->addWidget(brandCaption);
    menu->addSpacing(26);
    rows->setRange(1, 50);
    columns->setRange(1, 50);
    rows->setValue(3);
    columns->setValue(3);
    sizes->addWidget(new QLabel("Строки:"));
    sizes->addWidget(rows);
    sizes->addWidget(new QLabel("Столбцы:"));
    sizes->addWidget(columns);
    sizes->addStretch();
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->verticalHeader()->setDefaultSectionSize(35);
    table->setMinimumHeight(220);
    result->setMinimumHeight(200);
    result->setReadOnly(true);
    buttons->addWidget(solve);
    buttons->addWidget(clear);
    buttons->addWidget(example);
    save->setEnabled(false);
    exportPdf->setEnabled(false);
    outputButtons->addWidget(save);
    outputButtons->addWidget(exportPdf);
    outputButtons->addWidget(showTables);
    outputButtons->addStretch();
    QLabel *pageTitle = new QLabel("Решение матричной игры");
    QLabel *pageHint = new QLabel("Введите платёжную матрицу, чтобы найти оптимальные стратегии.");
    QLabel *matrixTitle = new QLabel("Платёжная матрица");
    QLabel *resultTitle = new QLabel("Результат и ход решения");
    pageTitle->setObjectName("pageTitle");
    pageHint->setObjectName("helper");
    matrixTitle->setObjectName("sectionTitle");
    resultTitle->setObjectName("sectionTitle");
    result->setPlaceholderText("Здесь появятся вычисления и результат решения.");
    solverLayout->addWidget(pageTitle);
    solverLayout->addWidget(pageHint);
    solverLayout->addLayout(sizes);
    solverLayout->addWidget(matrixTitle);
    solverLayout->addWidget(table, 2);
    solverLayout->addLayout(buttons);
    solverLayout->addLayout(outputButtons);
    solverLayout->addWidget(resultTitle);
    solverLayout->addWidget(result, 2);
    solverLayout->addWidget(graphWidget, 3);
    solverScroll->setWidgetResizable(true);
    solverScroll->setWidget(solverPage);
    pages->addWidget(solverScroll);


    const QStringList names = {"Решение", "История", "Настройки", "О программе"};
    const QString about = "Учебная программа для решения матричных игр двух игроков с нулевой суммой. Игрок A выбирает строку и увеличивает выигрыш; игрок B выбирает столбец и уменьшает его.";
    for (int i = 0; i < names.size(); ++i) {
        QPushButton *button = new QPushButton(names[i]);
        button->setObjectName("navigationButton");
        button->setCheckable(true);
        navigation->addButton(button);
        button->setChecked(i == 0);
        menu->addWidget(button);
        QObject::connect(button, &QPushButton::clicked, pages, [pages, i]() { pages->setCurrentIndex(i); });
        if (i == 1) pages->addWidget(historyPage);
        if (i == 2) pages->addWidget(settingsPage);
        if (i == 3) {
            QWidget *page = new QWidget;
            QVBoxLayout *pageLayout = new QVBoxLayout(page);
            QLabel *label = new QLabel(about + "\n\nВерсия 0.1. Введите матрицу, нажмите «Решить игру». Результат можно экспортировать в PDF или сохранить в историю при подключении к MySQL.");
            label->setWordWrap(true);
            pageLayout->addWidget(label);
            pageLayout->addStretch();
            pages->addWidget(page);
        }
    }
    QSettings settings(QSettings::defaultFormat(), QSettings::UserScope, "MatrixGameSolver", "MatrixGameSolver");
    host->setText(settings.value("mysql/host", "127.0.0.1").toString());
    port->setRange(1, 65535);
    port->setValue(settings.value("mysql/port", 3306).toInt());
    database->setText(settings.value("mysql/database", "matrix_game").toString());
    user->setText(settings.value("mysql/user", "matrix_app").toString());
    password->setEchoMode(QLineEdit::Password);
    auto useSavedPassword = [=]() {
        return usesLocalKeychain(host->text().trimmed(), port->value(), database->text().trimmed(), user->text().trimmed());
    };
    auto updatePasswordHint = [=]() {
        password->setPlaceholderText(useSavedPassword() ? "Из Связки ключей macOS" : "Введите пароль");
    };
    for (QLineEdit *field : {host, database, user})
        QObject::connect(field, &QLineEdit::textChanged, password, updatePasswordHint);
    QObject::connect(port, &QSpinBox::valueChanged, password, updatePasswordHint);
    updatePasswordHint();
    QVBoxLayout *settingsLayout = new QVBoxLayout(settingsPage);
    settingsLayout->setContentsMargins(32, 30, 32, 30);
    QLabel *settingsTitle = new QLabel("Подключение к MySQL");
    settingsTitle->setObjectName("pageTitle");
    settingsLayout->addWidget(settingsTitle);
    QLabel *settingsHint = new QLabel("Введите пароль вручную или оставьте поле пустым, если в нём указана Связка ключей.");
    settingsHint->setWordWrap(true);
    settingsLayout->addWidget(settingsHint);
    QFormLayout *connectionForm = new QFormLayout;
    connectionForm->addRow("Хост", host);
    connectionForm->addRow("Порт", port);
    connectionForm->addRow("Имя базы", database);
    connectionForm->addRow("Пользователь", user);
    connectionForm->addRow("Пароль", password);
    settingsLayout->addLayout(connectionForm);
    QHBoxLayout *connectionButtons = new QHBoxLayout;
    connectionButtons->addWidget(testDatabase);
    connectionButtons->addWidget(connectDatabase);
    connectionButtons->addWidget(disconnectDatabase);
    settingsLayout->addLayout(connectionButtons);
    settingsLayout->addWidget(databaseStatus);
    settingsLayout->addStretch();
    QVBoxLayout *historyLayout = new QVBoxLayout(historyPage);
    historyLayout->setContentsMargins(32, 30, 32, 30);
    QLabel *historyTitle = new QLabel("История решений");
    historyTitle->setObjectName("pageTitle");
    historyLayout->addWidget(historyTitle);
    QLabel *historyStatus = new QLabel("Подключитесь к базе на странице «Настройки». Решения сохраняются кнопкой «Сохранить в историю» после расчёта.");
    historyStatus->setWordWrap(true);
    historyLayout->addWidget(historyStatus);
    history->setColumnCount(5);
    history->setHorizontalHeaderLabels({"Дата", "Строк", "Столбцов", "Метод", "Цена"});
    history->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    history->setSelectionBehavior(QAbstractItemView::SelectRows);
    history->setSelectionMode(QAbstractItemView::SingleSelection);
    history->setEditTriggers(QAbstractItemView::NoEditTriggers);
    historyLayout->addWidget(history);
    QHBoxLayout *historyButtons = new QHBoxLayout;
    historyButtons->addWidget(refreshHistory);
    historyButtons->addWidget(openHistory);
    historyButtons->addWidget(deleteHistory);
    historyButtons->addStretch();
    historyLayout->addLayout(historyButtons);
    refreshHistory->setEnabled(false);
    openHistory->setEnabled(false);
    deleteHistory->setEnabled(false);
    QPushButton *goSettings = new QPushButton("Перейти к настройкам");
    historyLayout->addWidget(goSettings);
    QObject::connect(goSettings, &QPushButton::clicked, pages, [=]() {
        pages->setCurrentIndex(2);
        if (navigation->buttons().size() > 2) navigation->buttons()[2]->setChecked(true);
    });
    menu->addStretch();
    layout->addWidget(sidebar);
    layout->addWidget(pages, 1);
    window.setCentralWidget(central);

    auto updateLabels = [table]() {
        for (int i = 0; i < table->rowCount(); ++i) table->setVerticalHeaderItem(i, new QTableWidgetItem(QString("A%1").arg(i + 1)));
        for (int j = 0; j < table->columnCount(); ++j) table->setHorizontalHeaderItem(j, new QTableWidgetItem(QString("B%1").arg(j + 1)));
    };
    updateLabels();
    auto clearHighlight = [=]() {
        QSignalBlocker blockFormatting(table);
        for (const auto &point : snapshot->value("saddles").toArray()) {
            auto pair = point.toArray();
            if (pair.size() == 2) {
                auto *cell = table->item(pair[0].toInt(-1), pair[1].toInt(-1));
                if (cell) cell->setBackground(QBrush());
            }
        }
    };
    auto resizeTable = [=, &window]() {
        int newRows = rows->value();
        int newColumns = columns->value();
        bool losesData = false;
        for (int i = 0; i < table->rowCount(); ++i) {
            for (int j = 0; j < table->columnCount(); ++j) {
                if ((i >= newRows || j >= newColumns) && table->item(i, j) && !table->item(i, j)->text().trimmed().isEmpty()) losesData = true;
            }
        }
        if (losesData && QMessageBox::question(&window, "Изменение размера", "Заполненные ячейки за новыми границами будут удалены, продолжить?") != QMessageBox::Yes) {
            QSignalBlocker blockRows(rows), blockColumns(columns);
            rows->setValue(table->rowCount());
            columns->setValue(table->columnCount());
            return;
        }
        clearHighlight();
        table->setRowCount(newRows);
        table->setColumnCount(newColumns);
        updateLabels();
        result->clear();
        graphWidget->clearGraph();
        *snapshot = QJsonObject(); showTables->hide();
        save->setEnabled(false);
        exportPdf->setEnabled(false);
    };
    QObject::connect(rows, &QSpinBox::valueChanged, &window, resizeTable);
    QObject::connect(columns, &QSpinBox::valueChanged, &window, resizeTable);
    QObject::connect(table, &QTableWidget::cellChanged, &window, [=]() {
        clearHighlight();
        result->setPlainText("Данные изменились, выполните расчёт заново"); graphWidget->clearGraph(); *snapshot = QJsonObject(); showTables->hide(); save->setEnabled(false); exportPdf->setEnabled(false); });
    QObject::connect(clear, &QPushButton::clicked, &window, [=]() { table->clearContents(); result->clear(); graphWidget->clearGraph(); *snapshot = QJsonObject(); showTables->hide(); save->setEnabled(false); exportPdf->setEnabled(false); });
    QObject::connect(example, &QPushButton::clicked, &window, [=]() {
        for (int i = 0; i < table->rowCount(); ++i)
            for (int j = 0; j < table->columnCount(); ++j)
                table->setItem(i, j, new QTableWidgetItem(QString::number((i + 1) * (j + 1))));
    });
    QObject::connect(solve, &QPushButton::clicked, &window, [=, &window]() {
        std::vector<std::vector<double>> matrix(table->rowCount(), std::vector<double>(table->columnCount()));
        double number = 0;
        QString output;
        graphWidget->clearGraph();
        *snapshot = QJsonObject(); showTables->hide();
        save->setEnabled(false);
        exportPdf->setEnabled(false);
        QSignalBlocker blockFormatting(table);
        QString method = "Чистые стратегии";
        QJsonArray saddles, pJson, qJson;
        QString simplexTables;
        double gameValue = 0;
        for (int i = 0; i < table->rowCount(); ++i) {
            for (int j = 0; j < table->columnCount(); ++j) {
                if (!table->item(i, j) || !parseNumber(table->item(i, j)->text(), number)) {
                    QMessageBox::warning(&window, "Ошибка ввода", QString("Введите конечное число в ячейке A%1, B%2.").arg(i + 1).arg(j + 1));
                    table->setCurrentCell(i, j);
                    return;
                }
                matrix[i][j] = number;
                table->item(i, j)->setBackground(QColor("#182334"));
            }
        }
        Result answer = solvePure(matrix);
        if (!answer.valid) { QMessageBox::warning(&window, "Ошибка", answer.error); return; }
        output += "Минимумы строк: ";
        for (double value : answer.rowMin) output += QString::number(value, 'g', 6) + "  ";
        output += "\nМаксимумы столбцов: ";
        for (double value : answer.colMax) output += QString::number(value, 'g', 6) + "  ";
        output += QString("\nα = max минимумов строк = %1\nβ = min максимумов столбцов = %2\n").arg(answer.alpha, 0, 'g', 6).arg(answer.beta, 0, 'g', 6);
        if (answer.saddles.empty()) {
            MixedResult mixed = solveMixed(matrix);
            if (!mixed.valid) {
                QMessageBox::warning(&window, "Ошибка расчёта", mixed.error);
                result->setPlainText(output + mixed.error);
                return;
            }
            for (double probability : mixed.p) pJson.append(probability);
            for (double probability : mixed.q) qJson.append(probability);
            simplexTables = mixed.tables;
            method = mixed.method;
            gameValue = mixed.value;
            output += "Седловых точек нет.\n";
            if (mixed.dominance.empty()) output += "Доминируемые стратегии не исключались.\n";
            for (const auto &step : mixed.dominance) {
                QString player = step.isRow ? "A" : "B";
                output += QString("Стратегия %1%2 исключена: её доминирует %1%3.\n")
                    .arg(player).arg(step.removed + 1).arg(step.dominating + 1);
                output += step.isRow ? "На оставшихся столбцах заменяющая строка даёт A не меньше при любом выборе B.\n"
                                     : "На оставшихся строках заменяющий столбец даёт A не больше при любом выборе A.\n";
            }
            output += "Метод: " + mixed.method + "\n";
            if (!mixed.calculation.isEmpty()) output += mixed.calculation + "\n";
            output += "P = (";
            for (int i = 0; i < int(mixed.p.size()); ++i) {
                if (i) output += "; ";
                output += QString::number(mixed.p[i], 'g', 6);
            }
            output += ")\nQ = (";
            for (int i = 0; i < int(mixed.q.size()); ++i) {
                if (i) output += "; ";
                output += QString::number(mixed.q[i], 'g', 6);
            }
            output += QString(")\nЦена игры V = %1\nРазрыв проверки = %2")
                .arg(mixed.value, 0, 'g', 6).arg(mixed.gap, 0, 'g', 6);
        }
        else {
            gameValue = std::midpoint(answer.alpha, answer.beta);
            output += answer.approximate ? "Седловые точки найдены приближённо:\n" : "Седловые точки:\n";
            for (auto [i, j] : answer.saddles) {
                saddles.append(QJsonArray{i, j});
                output += QString("A%1, B%2\n").arg(i + 1).arg(j + 1);
                table->item(i, j)->setBackground(QColor("#2563a8"));
            }
            output += QString("Цена игры V примерно равна %1. Можно выбрать первую из указанных пар стратегий.\n").arg(std::midpoint(answer.alpha, answer.beta), 0, 'g', 6);
            output += "P = (";
            for (int i = 0; i < int(matrix.size()); ++i) {
                if (i) output += "; ";
                pJson.append(i == answer.saddles[0].first ? 1 : 0);
                output += i == answer.saddles[0].first ? "1" : "0";
            }
            output += ")\nQ = (";
            for (int j = 0; j < int(matrix.front().size()); ++j) {
                if (j) output += "; ";
                qJson.append(j == answer.saddles[0].second ? 1 : 0);
                output += j == answer.saddles[0].second ? "1" : "0";
            }
            output += ")";
        }
        GraphResult graph = solveGraph(matrix);
        if (graph.valid) {
            graphWidget->setGraph(graph);
            if (graph.reduced) output += "\nГрафик построен по сокращённой матрице.\n";
            output += graph.rowsAreMixed
                ? QString("\nГрафик: максимум нижней огибающей по вероятности A%1.").arg(graph.firstStrategy + 1)
                : QString("\nГрафик: минимум верхней огибающей по вероятности B%1.").arg(graph.firstStrategy + 1);
            output += graph.rowsAreMixed ? "\nКаждая прямая соответствует столбцу. Нижняя линия показывает гарантированный выигрыш A."
                                        : "\nКаждая прямая соответствует строке. Верхняя линия показывает наибольший выигрыш A при данном выборе B.";
            output += QString("\nОптимальная вероятность по графику: %1; цена: %2")
                .arg(graph.probability, 0, 'g', 6).arg(graph.value, 0, 'g', 6);
        } else {
            output += "\n" + graph.error;
        }
        result->setPlainText(output);
        QJsonArray matrixJson;
        for (const auto &row : matrix) {
            QJsonArray values;
            for (double value : row) values.append(value);
            matrixJson.append(values);
        }
        QJsonObject graphJson;
        if (graph.valid) {
            graphJson["rowsAreMixed"] = graph.rowsAreMixed;
            graphJson["reduced"] = graph.reduced;
            graphJson["firstStrategy"] = graph.firstStrategy;
            graphJson["scale"] = graph.scale;
            graphJson["probability"] = graph.probability;
            graphJson["value"] = graph.value;
            QJsonArray lines, points;
            for (const GraphLine &line : graph.lines) lines.append(QJsonObject{{"strategy", line.strategy}, {"start", line.start}, {"end", line.end}});
            for (double point : graph.points) points.append(point);
            graphJson["lines"] = lines;
            graphJson["points"] = points;
        }
        *snapshot = QJsonObject{{"rows", int(matrix.size())}, {"columns", int(matrix.front().size())},
                                {"matrix", matrixJson}, {"method", method}, {"value", gameValue},
                                {"alpha", answer.alpha}, {"beta", answer.beta}, {"explanation", output},
                                {"graph", graphJson}, {"saddles", saddles}, {"p", pJson}, {"q", qJson}, {"tables", simplexTables}};
        showTables->setVisible(!simplexTables.isEmpty());
        *alreadySaved = false;
        exportPdf->setEnabled(true);
        save->setEnabled(storage->isConnected());
    });
    QObject::connect(showTables, &QPushButton::clicked, &window, [=, &window]() {
        QDialog dialog(&window);
        dialog.setWindowTitle("Таблицы симплекс-метода");
        QVBoxLayout layout(&dialog);
        QTextEdit text;
        text.setReadOnly(true);
        text.setLineWrapMode(QTextEdit::NoWrap);
        text.setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
        text.setPlainText(snapshot->value("tables").toString());
        layout.addWidget(&text);
        QDialogButtonBox buttons(QDialogButtonBox::Close);
        QObject::connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
        layout.addWidget(&buttons);
        dialog.resize(780, 480);
        dialog.exec();
    });
    auto refresh = [=]() {
        bool connected = storage->isConnected();
        refreshHistory->setEnabled(connected);
        openHistory->setEnabled(connected);
        deleteHistory->setEnabled(connected);
        history->setRowCount(0);
        QString error;
        QVariantList records = storage->list(error);
        if (!error.isEmpty()) { historyStatus->setText("История недоступна: " + error); return; }
        historyStatus->setText(records.isEmpty()
            ? "История пуста. Решите игру и нажмите «Сохранить в историю»."
            : QString("Записей: %1").arg(records.size()));
        for (const QVariant &entry : records) {
            QVariantList record = entry.toList();
            if (record.size() != 6) continue;
            int row = history->rowCount();
            history->insertRow(row);
            for (int column = 0; column < 5; ++column) {
                QTableWidgetItem *item = new QTableWidgetItem(record[column + 1].toString());
                item->setData(Qt::UserRole, record[0]);
                history->setItem(row, column, item);
            }
        }
    };
    auto openConnection = [=](Storage &target, QString &error) {
        QString loginPassword = password->text();
        if (loginPassword.isEmpty() && useSavedPassword() && !readLocalPassword(loginPassword, error))
            return false;
        return target.connectToDatabase(host->text().trimmed(), port->value(), database->text().trimmed(),
                                        user->text().trimmed(), loginPassword, error);
    };
    QObject::connect(testDatabase, &QPushButton::clicked, &window, [=, &window]() {
        Storage probe;
        QString error;
        if (openConnection(probe, error))
            QMessageBox::information(&window, "Проверка подключения", "Соединение с базой установлено.");
        else QMessageBox::warning(&window, "Ошибка подключения", error);
    });
    QObject::connect(connectDatabase, &QPushButton::clicked, &window, [=, &window]() {
        if (host->text().trimmed().isEmpty() || database->text().trimmed().isEmpty() || user->text().trimmed().isEmpty()) {
            QMessageBox::warning(&window, "Настройки", "Заполните хост, имя базы и имя пользователя."); return;
        }
        QString error;
        if (!openConnection(*storage, error)) {
            databaseStatus->setText("Нет подключения: " + error);
            save->setEnabled(false);
            refresh();
            QMessageBox::warning(&window, "Ошибка подключения", error);
            return;
        }
        QSettings settings(QSettings::defaultFormat(), QSettings::UserScope, "MatrixGameSolver", "MatrixGameSolver");
        settings.setValue("mysql/host", host->text().trimmed());
        settings.setValue("mysql/port", port->value());
        settings.setValue("mysql/database", database->text().trimmed());
        settings.setValue("mysql/user", user->text().trimmed());
        databaseStatus->setText("Подключено к базе «" + database->text().trimmed() + "».");
        save->setEnabled(!snapshot->isEmpty() && !*alreadySaved);
        refresh();
    });
    QObject::connect(disconnectDatabase, &QPushButton::clicked, &window, [=]() {
        storage->disconnect();
        databaseStatus->setText("Нет подключения к базе данных.");
        save->setEnabled(false);
        refresh();
    });
    QObject::connect(refreshHistory, &QPushButton::clicked, &window, refresh);
    QObject::connect(save, &QPushButton::clicked, &window, [=, &window]() {
        QString error;
        save->setEnabled(false);
        bool saved = storage->save(*snapshot, error);
        if (!saved) {
            save->setEnabled(storage->isConnected() && !snapshot->isEmpty());
            QMessageBox::warning(&window, "Ошибка сохранения", error);
        } else {
            *alreadySaved = true;
            refresh();
            QMessageBox::information(&window, "История", "Решение сохранено. Чтобы сохранить ещё раз, выполните расчёт заново.");
        }
    });
    QObject::connect(exportPdf, &QPushButton::clicked, &window, [=, &window]() {
        QFileDialog dialog(&window, "Сохранить отчёт");
        dialog.setAcceptMode(QFileDialog::AcceptSave);
        dialog.setNameFilter("PDF (*.pdf)");
        dialog.setDefaultSuffix("pdf");
        dialog.selectFile("MatrixGameSolver.pdf");
        if (dialog.exec() != QDialog::Accepted || dialog.selectedFiles().isEmpty()) return;
        QString path = dialog.selectedFiles().first();
        QString error;
        if (!exportReport(path, *snapshot, error)) QMessageBox::warning(&window, "Ошибка экспорта", error);
        else QMessageBox::information(&window, "Экспорт PDF", "Отчёт сохранён.");
    });
    QObject::connect(openHistory, &QPushButton::clicked, &window, [=, &window]() {
        int row = history->currentRow();
        if (row < 0 || !history->item(row, 0)) { QMessageBox::warning(&window, "История", "Выберите запись."); return; }
        QString error;
        QJsonObject saved = storage->load(history->item(row, 0)->data(Qt::UserRole).toLongLong(), error);
        std::vector<std::vector<double>> savedMatrix;
        GraphResult savedGraph;
        if (!error.isEmpty() || !readSnapshot(saved, savedMatrix, savedGraph, error)) {
            QMessageBox::warning(&window, "Ошибка открытия", error); return;
        }
        QSignalBlocker blockRows(rows), blockColumns(columns), blockTable(table);
        rows->setValue(int(savedMatrix.size()));
        columns->setValue(int(savedMatrix.front().size()));
        table->setRowCount(rows->value());
        table->setColumnCount(columns->value());
        updateLabels();
        for (int i = 0; i < int(savedMatrix.size()); ++i)
            for (int j = 0; j < int(savedMatrix[i].size()); ++j)
                table->setItem(i, j, new QTableWidgetItem(QString::number(savedMatrix[i][j], 'g', 17)));
        for (const auto &point : saved.value("saddles").toArray()) {
            auto pair = point.toArray();
            if (pair.size() == 2) {
                auto *cell = table->item(pair[0].toInt(-1), pair[1].toInt(-1));
                if (cell) cell->setBackground(QColor("#2563a8"));
            }
        }
        *snapshot = saved;
        showTables->setVisible(!saved.value("tables").toString().isEmpty());
        result->setPlainText(saved.value("explanation").toString());
        if (savedGraph.valid) graphWidget->setGraph(savedGraph); else graphWidget->clearGraph();
        exportPdf->setEnabled(true);
        *alreadySaved = true;
        save->setEnabled(false);
        pages->setCurrentIndex(0);
        if (!navigation->buttons().isEmpty()) navigation->buttons()[0]->setChecked(true);
    });
    QObject::connect(deleteHistory, &QPushButton::clicked, &window, [=, &window]() {
        int row = history->currentRow();
        if (row < 0 || !history->item(row, 0)) { QMessageBox::warning(&window, "История", "Выберите запись."); return; }
        if (QMessageBox::question(&window, "Удаление", "Удалить выбранное решение из истории?") != QMessageBox::Yes) return;
        QString error;
        if (!storage->remove(history->item(row, 0)->data(Qt::UserRole).toLongLong(), error)) QMessageBox::warning(&window, "Ошибка удаления", error);
        else refresh();
    });
    window.show();
    return app.exec();
}
