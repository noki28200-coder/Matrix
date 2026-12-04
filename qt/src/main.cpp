#include "game.h"
#include "graphwidget.h"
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
    solverLayout->addWidget(resultTitle);
    solverLayout->addWidget(result, 2);
    solverLayout->addWidget(graphWidget, 3);
    solverScroll->setWidgetResizable(true);
    solverScroll->setWidget(solverPage);
    pages->addWidget(solverScroll);


    const QStringList names = {"Решение", "История", "Настройки", "О программе"};
    const QStringList placeholders = {"", "История будет доступна после подключения MySQL (то есть когда нибудь потом).", "Подключение MySQL появится (честно) ;) ", "Учебная программа для решения матричных игр двух игроков с нулевой суммой. Игрок A выбирает строку и увеличивает выигрыш; игрок B выбирает столбец и уменьшает его."};
    for (int i = 0; i < names.size(); ++i) {
        QPushButton *button = new QPushButton(names[i]);
        button->setObjectName("navigationButton");
        button->setCheckable(true);
        navigation->addButton(button);
        button->setChecked(i == 0);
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
    layout->addWidget(sidebar);
    layout->addWidget(pages, 1);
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
        if (losesData && QMessageBox::question(&window, "Изменение размера", "Заполненные ячейки за новыми границами будут удалены, продолжить?") != QMessageBox::Yes) {
            QSignalBlocker blockRows(rows), blockColumns(columns);
            rows->setValue(table->rowCount());
            columns->setValue(table->columnCount());
            return;
        }
        table->setRowCount(newRows);
        table->setColumnCount(newColumns);
        updateLabels();
        result->clear();
        graphWidget->clearGraph();
    };
    QObject::connect(rows, &QSpinBox::valueChanged, &window, resizeTable);
    QObject::connect(columns, &QSpinBox::valueChanged, &window, resizeTable);
    QObject::connect(table, &QTableWidget::cellChanged, &window, [=]() { result->setPlainText("Данные изменились, выполните расчёт заново"); graphWidget->clearGraph(); });
    QObject::connect(clear, &QPushButton::clicked, &window, [=]() { table->clearContents(); result->clear(); graphWidget->clearGraph(); });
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
        output += QString("\nalfa = max минимумов строк = %1\nbeta = min максимумов столбцов = %2\n").arg(answer.alpha, 0, 'g', 6).arg(answer.beta, 0, 'g', 6);
        if (answer.saddles.empty()) {
            MixedResult mixed = solveMixed(matrix);
            if (!mixed.valid) {
                QMessageBox::warning(&window, "Ошибка расчёта", mixed.error);
                result->setPlainText(output + mixed.error);
                return;
            }
            output += "Седловых точек нет.\n";
            if (mixed.dominance.empty()) output += "Доминируемые стратегии не исключались.\n";
            for (const auto &step : mixed.dominance) {
                QString player = step.isRow ? "A" : "B";
                output += QString("Стратегия %1%2 исключена: её доминирует %1%3.\n")
                    .arg(player).arg(step.removed + 1).arg(step.dominating + 1);
            }
            output += "Метод: " + mixed.method + "\nP = (";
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
            output += answer.approximate ? "Седловые точки найдены приближённо:\n" : "Седловые точки:\n";
            for (auto [i, j] : answer.saddles) {
                output += QString("A%1, B%2\n").arg(i + 1).arg(j + 1);
                table->item(i, j)->setBackground(QColor("#2563a8"));
            }
            output += QString("Цена игры V примерно равна %1. Можно выбрать первую из указанных пар стратегий.").arg(answer.alpha / 2 + answer.beta / 2, 0, 'g', 6);
        }
        GraphResult graph = solveGraph(matrix);
        if (graph.valid) {
            graphWidget->setGraph(graph);
            if (graph.reduced) output += "\nГрафик построен по сокращённой матрице.\n";
            output += graph.rowsAreMixed
                ? QString("\nГрафик: максимум нижней огибающей по вероятности A%1.").arg(graph.firstStrategy + 1)
                : QString("\nГрафик: минимум верхней огибающей по вероятности B%1.").arg(graph.firstStrategy + 1);
            output += QString("\nОптимальная вероятность по графику: %1; цена: %2")
                .arg(graph.probability, 0, 'g', 6).arg(graph.value, 0, 'g', 6);
        } else {
            output += "\n" + graph.error;
        }
        result->setPlainText(output);
    });
    window.show();
    return app.exec();
}
