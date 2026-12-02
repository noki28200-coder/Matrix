#include "game.h"
#include <QApplication>
#include <QMainWindow>
#include <QStackedWidget>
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
{
    QApplication app(argc, argv);
    QMainWindow window;
    QWidget *central = new QWidget;
    QHBoxLayout *layout = new QHBoxLayout(central);
    QVBoxLayout *menu = new QVBoxLayout;
    QStackedWidget *pages = new QStackedWidget;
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
    QTextEdit *result = new QTextEdit;

    window.setWindowTitle("Matrix");
    window.resize(1000, 700);
    central->setStyleSheet("QPushButton { padding: 8px; background: #000000; white: balck; border-radius: 5px; } QTableWidget, QTextEdit { background: black; } QLabel { color: #4c6d9b; }");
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
    result->setReadOnly(true);
    buttons->addWidget(solve);
    buttons->addWidget(clear);
    buttons->addWidget(example);
    solverLayout->addWidget(new QLabel("<h2>Решение матричной игры</h2>"));
    solverLayout->addLayout(sizes);
    solverLayout->addWidget(table, 2);
    solverLayout->addLayout(buttons);
    solverLayout->addWidget(result, 2);
    pages->addWidget(solverPage);


    const QStringList names = {"Решение", "История", "Настройки", "О программе"};
    const QStringList placeholders = {"", "История будет доступна после подключения MySQL (то есть когда нибудь потом).", "Подключение MySQL появится (честно) ;) ", "Учебная программа для решения матричных игр двух игроков с нулевой суммой. Игрок A выбирает строку и увеличивает выигрыш; игрок B выбирает столбец и уменьшает его."};
    for (int i = 0; i < names.size(); ++i) {
        QPushButton *button = new QPushButton(names[i]);
        menu->addWidget(button);
        QObject::connect(button, &QPushButton::clicked, pages, [pages, i]() { pages->setCurrentIndex(i); });
        if (i > 0) {
            QWidget *page = new QWidget;
            QVBoxLayout *pageLayout = new QVBoxLayout(page);
            QLabel *label = new QLabel(placeholders[i]);
            label->setWordWrap(true);
            pageLayout->addWidget(label);
            pageLayout->addStretch();
            pages->addWidget(page);
        }
    }
    menu->addStretch();
    layout->addLayout(menu, 1);
    layout->addWidget(pages, 5);
    window.setCentralWidget(central);

    auto updateLabels = [table]() {
        for (int i = 0; i < table->rowCount(); ++i) table->setVerticalHeaderItem(i, new QTableWidgetItem(QString("A%1").arg(i + 1)));
        for (int j = 0; j < table->columnCount(); ++j) table->setHorizontalHeaderItem(j, new QTableWidgetItem(QString("B%1").arg(j + 1)));
    };
    updateLabels();
    auto resizeTable = [=, &window]() {
        int newRows = rows->value();
        int newColumns = columns->value();
        bool losesData = false;
        for (int i = 0; i < table->rowCount(); ++i) {
            for (int j = 0; j < table->columnCount(); ++j) {
                if ((i >= newRows || j >= newColumns) && table->item(i, j) && !table->item(i, j)->text().trimmed().isEmpty()) losesData = true;
            }
        }
        if (losesData && QMessageBox::question(&window, "Изменение размера", "Заполненные ячейки за новыми границами будут удалены. Продолжить?") != QMessageBox::Yes) {
            QSignalBlocker blockRows(rows), blockColumns(columns);
            rows->setValue(table->rowCount());
            columns->setValue(table->columnCount());
            return;
        }
        table->setRowCount(newRows);
        table->setColumnCount(newColumns);
        updateLabels();
        result->clear();
    };
    QObject::connect(rows, &QSpinBox::valueChanged, &window, resizeTable);
    QObject::connect(columns, &QSpinBox::valueChanged, &window, resizeTable);
    QObject::connect(table, &QTableWidget::cellChanged, &window, [=]() { result->setPlainText("Данные изменились. Выполните расчёт заново."); });
    QObject::connect(clear, &QPushButton::clicked, &window, [=]() { table->clearContents(); result->clear(); });
    QObject::connect(example, &QPushButton::clicked, &window, [=]() {
        for (int i = 0; i < table->rowCount(); ++i)
            for (int j = 0; j < table->columnCount(); ++j)
                table->setItem(i, j, new QTableWidgetItem(QString::number((i + 1) * (j + 1))));
    });
    QObject::connect(solve, &QPushButton::clicked, &window, [=, &window]() {
        std::vector<std::vector<double>> matrix(table->rowCount(), std::vector<double>(table->columnCount()));
        double number = 0;
        QString output;
        for (int i = 0; i < table->rowCount(); ++i) {
            for (int j = 0; j < table->columnCount(); ++j) {
                if (!table->item(i, j) || !parseNumber(table->item(i, j)->text(), number)) {
                    QMessageBox::warning(&window, "Ошибка ввода", QString("Введите конечное число в ячейке A%1, B%2.").arg(i + 1).arg(j + 1));
                    table->setCurrentCell(i, j);
                    return;
                }
                matrix[i][j] = number;
                table->item(i, j)->setBackground(Qt::black);
            }
        }
        Result answer = solvePure(matrix);
        if (!answer.valid) { QMessageBox::warning(&window, "Ошибка", answer.error); return; }
        output += "Минимумы строк: ";
        for (double value : answer.rowMin) output += QString::number(value, 'g', 6) + "  ";
        output += "\nМаксимумы столбцов: ";
        for (double value : answer.colMax) output += QString::number(value, 'g', 6) + "  ";
        output += QString("\nalfa = max минимумов строк = %1\nbeta = min максимумов столбцов = %2\n").arg(answer.alpha, 0, 'g', 6).arg(answer.beta, 0, 'g', 6);
        if (answer.saddles.empty()) output += "Седловых точек нет. Метод смешанных стратегий ещё не реализован.";
        else {
            output += answer.approximate ? "Седловые точки найдены приближённо:\n" : "Седловые точки:\n";
            for (auto [i, j] : answer.saddles) {
                output += QString("A%1, B%2\n").arg(i + 1).arg(j + 1);
                table->item(i, j)->setBackground(QColor("#000000"));
            }
            output += QString("Цена игры V примерно равна %1. Можно выбрать первую из указанных пар стратегий.").arg(answer.alpha / 2 + answer.beta / 2, 0, 'g', 6);
        }
        result->setPlainText(output);
    });
    window.show();
    return app.exec();
}
