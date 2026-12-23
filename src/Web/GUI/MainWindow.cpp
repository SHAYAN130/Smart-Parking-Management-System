#include "GUI/MainWindow.h"

#include "Database/ParkingDatabase.h"
#include "ParkingSystem.h"

#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QPieSeries>
#include <QtCharts/QPieSlice>

#include <QBrush>
#include <QColor>
#include <QComboBox>
#include <QDate>
#include <QDateTime>
#include <QFrame>
#include <QGridLayout>
#include <QHeaderView>
#include <QAbstractItemView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QPainter>
#include <QScrollArea>
#include <QSpinBox>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTime>
#include <QVBoxLayout>
#include <QWidget>

#include <map>
#include <string>

namespace
{
    const QColor NAVY("#152238");
    const QColor GREEN("#18a572");
    const QColor RED("#e65a5a");
    const QColor AMBER("#e3a72f");
    const QColor MUTED("#75839a");

    QFrame *metricCard(const QString &title, QLabel **valueLabel)
    {
        QFrame *frame = new QFrame;
        frame->setObjectName(QStringLiteral("metricCard"));
        QVBoxLayout *layout = new QVBoxLayout(frame);
        QLabel *caption = new QLabel(title);
        caption->setObjectName(QStringLiteral("mutedLabel"));
        QLabel *value = new QLabel(QStringLiteral("0"));
        value->setObjectName(QStringLiteral("metricValue"));
        layout->addWidget(caption);
        layout->addWidget(value);
        layout->addStretch();
        *valueLabel = value;
        return frame;
    }

    QTableWidget *makeTable(const QStringList &headers)
    {
        QTableWidget *table = new QTableWidget;
        table->setColumnCount(headers.size());
        table->setHorizontalHeaderLabels(headers);
        table->setAlternatingRowColors(true);
        table->setSelectionBehavior(QAbstractItemView::SelectRows);
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table->verticalHeader()->setVisible(false);
        table->horizontalHeader()->setStretchLastSection(true);
        table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
        table->setSortingEnabled(true);
        return table;
    }

    void putCell(QTableWidget *table, int row, int column, const QString &text)
    {
        QTableWidgetItem *item = new QTableWidgetItem(text);
        item->setData(Qt::UserRole, text);
        table->setItem(row, column, item);
    }
}

MainWindow::MainWindow(ParkingSystem &parkingSystem, ParkingDatabase &parkingDatabase)
    : parking(parkingSystem),
      database(parkingDatabase),
      pageStack(nullptr),
      parkedMetric(nullptr),
      availableMetric(nullptr),
      waitingMetric(nullptr),
      revenueMetric(nullptr),
      recentActivity(nullptr),
      nearestZone(nullptr),
      occupancyChart(nullptr),
      registrationInput(nullptr),
      ownerInput(nullptr),
      typeInput(nullptr),
      slotFilter(nullptr),
      historyFilter(nullptr),
      vehicleTable(nullptr),
      queueTable(nullptr),
      historyTable(nullptr),
      reportTable(nullptr),
      reportGranularity(nullptr),
      slotGridLayout(nullptr),
      capacityInput(nullptr),
      firstRateInput(nullptr),
      extraRateInput(nullptr)
{
    setWindowTitle(QStringLiteral("Smart Parking | Intelligent Allocation"));
    resize(1280, 820);
    setMinimumSize(980, 680);
    setStyleSheet(QStringLiteral(
        "QMainWindow, QWidget { background: #f3f6fa; color: #17243a; font-family: 'Segoe UI'; }"
        "QFrame#sidebar { background: #152238; border: 0; }"
        "QLabel#brand { color: white; font-size: 19px; font-weight: 700; padding: 18px 8px; }"
        "QPushButton#navButton { background: transparent; color: #d3ddeb; text-align: left; "
        "padding: 12px 14px; border: 0; border-radius: 7px; font-size: 14px; }"
        "QPushButton#navButton:hover, QPushButton#navButton:checked { background: #263b59; color: white; }"
        "QFrame#metricCard, QFrame#panel { background: white; border: 1px solid #e3e9f1; "
        "border-radius: 10px; }"
        "QLabel#metricValue { font-size: 28px; font-weight: 700; color: #152238; }"
        "QLabel#mutedLabel { color: #75839a; font-size: 12px; }"
        "QLabel#pageTitle { font-size: 25px; font-weight: 700; color: #152238; }"
        "QLineEdit, QComboBox, QSpinBox { background: white; border: 1px solid #d5deea; "
        "border-radius: 6px; padding: 8px; min-height: 20px; }"
        "QPushButton { background: #177e89; color: white; border: 0; border-radius: 6px; "
        "padding: 9px 14px; font-weight: 600; }"
        "QPushButton:hover { background: #126a73; }"
        "QPushButton#secondaryButton { background: #e8eef5; color: #24354d; }"
        "QTableWidget { background: white; border: 1px solid #e3e9f1; border-radius: 8px; "
        "gridline-color: #edf1f6; alternate-background-color: #f7f9fc; }"
        "QHeaderView::section { background: #eaf0f6; padding: 9px; border: 0; font-weight: 600; }"
        "QStatusBar { background: white; color: #52627a; }"));

    QWidget *root = new QWidget;
    QHBoxLayout *rootLayout = new QHBoxLayout(root);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    QFrame *sidebar = new QFrame;
    sidebar->setObjectName(QStringLiteral("sidebar"));
    sidebar->setFixedWidth(220);
    QVBoxLayout *sidebarLayout = new QVBoxLayout(sidebar);
    sidebarLayout->setContentsMargins(12, 12, 12, 16);
    QLabel *brand = new QLabel(QStringLiteral("SMART PARKING\nMANAGEMENT"));
    brand->setObjectName(QStringLiteral("brand"));
    sidebarLayout->addWidget(brand);

    pageStack = new QStackedWidget;
    const QString pageNames[] = {
        QStringLiteral("Dashboard"),
        QStringLiteral("Parking slots"),
        QStringLiteral("Vehicles"),
        QStringLiteral("Waiting queue"),
        QStringLiteral("Parking history"),
        QStringLiteral("Reports"),
        QStringLiteral("Settings")};
    QWidget *pages[] = {
        buildDashboardPage(),
        buildSlotsPage(),
        buildVehiclesPage(),
        buildQueuePage(),
        buildHistoryPage(),
        buildReportsPage(),
        buildSettingsPage()};

    for (int i = 0; i < 7; ++i)
    {
        QPushButton *button = new QPushButton(pageNames[i]);
        button->setObjectName(QStringLiteral("navButton"));
        button->setCheckable(true);
        button->setChecked(i == 0);
        sidebarLayout->addWidget(button);
        pageStack->addWidget(pages[i]);
        connect(button, &QPushButton::clicked, this, [this, i, button, sidebar]() {
            pageStack->setCurrentIndex(i);
            const QList<QPushButton *> buttons =
                sidebar->findChildren<QPushButton *>(QStringLiteral("navButton"));
            for (QPushButton *nav : buttons)
                nav->setChecked(nav == button);
        });
    }
    sidebarLayout->addStretch();
    QLabel *footer = new QLabel(QStringLiteral("DSA • SQLite • Qt 6"));
    footer->setStyleSheet(QStringLiteral("color:#8fa1ba; padding:8px;"));
    sidebarLayout->addWidget(footer);

    QScrollArea *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidget(pageStack);
    rootLayout->addWidget(sidebar);
    rootLayout->addWidget(scroll, 1);
    setCentralWidget(root);
    statusBar()->showMessage(QStringLiteral("Ready"));
    refreshAll();
}

QWidget *MainWindow::buildDashboardPage()
{
    QWidget *page = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setContentsMargins(28, 24, 28, 28);
    QLabel *title = new QLabel(QStringLiteral("Parking overview"));
    title->setObjectName(QStringLiteral("pageTitle"));
    QLabel *subtitle = new QLabel(QStringLiteral("Live status of your parking facility"));
    subtitle->setObjectName(QStringLiteral("mutedLabel"));
    layout->addWidget(title);
    layout->addWidget(subtitle);

    QGridLayout *metrics = new QGridLayout;
    metrics->addWidget(metricCard(QStringLiteral("TOTAL PARKED"), &parkedMetric), 0, 0);
    metrics->addWidget(metricCard(QStringLiteral("AVAILABLE SLOTS"), &availableMetric), 0, 1);
    metrics->addWidget(metricCard(QStringLiteral("WAITING VEHICLES"), &waitingMetric), 0, 2);
    metrics->addWidget(metricCard(QStringLiteral("TOTAL REVENUE"), &revenueMetric), 0, 3);
    layout->addLayout(metrics);

    QHBoxLayout *content = new QHBoxLayout;
    QFrame *chartPanel = new QFrame;
    chartPanel->setObjectName(QStringLiteral("panel"));
    QVBoxLayout *chartLayout = new QVBoxLayout(chartPanel);
    QLabel *chartTitle = new QLabel(QStringLiteral("Occupancy"));
    chartTitle->setStyleSheet(QStringLiteral("font-size:16px;font-weight:700;"));
    occupancyChart = new QChartView;
    occupancyChart->setRenderHint(QPainter::Antialiasing);
    occupancyChart->setMinimumHeight(300);
    chartLayout->addWidget(chartTitle);
    chartLayout->addWidget(occupancyChart);

    QFrame *activityPanel = new QFrame;
    activityPanel->setObjectName(QStringLiteral("panel"));
    QVBoxLayout *activityLayout = new QVBoxLayout(activityPanel);
    QLabel *activityTitle = new QLabel(QStringLiteral("Recent activity"));
    activityTitle->setStyleSheet(QStringLiteral("font-size:16px;font-weight:700;"));
    recentActivity = new QLabel;
    recentActivity->setWordWrap(true);
    recentActivity->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    nearestZone = new QLabel;
    nearestZone->setObjectName(QStringLiteral("mutedLabel"));
    nearestZone->setWordWrap(true);
    activityLayout->addWidget(activityTitle);
    activityLayout->addWidget(recentActivity, 1);
    activityLayout->addWidget(nearestZone);
    content->addWidget(chartPanel, 3);
    content->addWidget(activityPanel, 2);
    layout->addLayout(content, 1);
    return page;
}

QWidget *MainWindow::buildSlotsPage()
{
    QWidget *page = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setContentsMargins(28, 24, 28, 28);
    QLabel *title = new QLabel(QStringLiteral("Parking slot management"));
    title->setObjectName(QStringLiteral("pageTitle"));
    QLabel *legend = new QLabel(QStringLiteral("Green: available    Red: occupied    Amber: waiting queue"));
    legend->setObjectName(QStringLiteral("mutedLabel"));
    slotFilter = new QLineEdit;
    slotFilter->setPlaceholderText(QStringLiteral("Filter by slot number or registration"));
    connect(slotFilter, &QLineEdit::textChanged, this, [this]() { refreshSlots(); });
    QScrollArea *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    QWidget *gridHolder = new QWidget;
    slotGridLayout = new QGridLayout(gridHolder);
    slotGridLayout->setAlignment(Qt::AlignTop);
    scroll->setWidget(gridHolder);
    layout->addWidget(title);
    layout->addWidget(legend);
    layout->addWidget(slotFilter);
    layout->addWidget(scroll, 1);
    return page;
}

QWidget *MainWindow::buildVehiclesPage()
{
    QWidget *page = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setContentsMargins(28, 24, 28, 28);
    QLabel *title = new QLabel(QStringLiteral("Vehicle management"));
    title->setObjectName(QStringLiteral("pageTitle"));
    QGridLayout *form = new QGridLayout;
    registrationInput = new QLineEdit;
    registrationInput->setPlaceholderText(QStringLiteral("e.g. ABC-1234"));
    ownerInput = new QLineEdit;
    ownerInput->setPlaceholderText(QStringLiteral("Owner name"));
    typeInput = new QComboBox;
    typeInput->addItems(QStringList() << QStringLiteral("Car") << QStringLiteral("Motorcycle"));
    QPushButton *parkButton = new QPushButton(QStringLiteral("Park vehicle"));
    QPushButton *updateButton = new QPushButton(QStringLiteral("Update details"));
    QPushButton *exitButton = new QPushButton(QStringLiteral("Vehicle exit + receipt"));
    QPushButton *searchButton = new QPushButton(QStringLiteral("Search"));
    searchButton->setObjectName(QStringLiteral("secondaryButton"));
    form->addWidget(new QLabel(QStringLiteral("Registration")), 0, 0);
    form->addWidget(registrationInput, 0, 1);
    form->addWidget(new QLabel(QStringLiteral("Owner")), 0, 2);
    form->addWidget(ownerInput, 0, 3);
    form->addWidget(new QLabel(QStringLiteral("Category")), 1, 0);
    form->addWidget(typeInput, 1, 1);
    form->addWidget(parkButton, 1, 2);
    form->addWidget(updateButton, 1, 3);
    form->addWidget(exitButton, 2, 2);
    form->addWidget(searchButton, 2, 3);
    vehicleTable = makeTable(QStringList()
                                 << QStringLiteral("Registration")
                                 << QStringLiteral("Owner")
                                 << QStringLiteral("Vehicle type")
                                 << QStringLiteral("Slot")
                                 << QStringLiteral("Entry time"));
    QComboBox *sortBox = new QComboBox;
    sortBox->addItems(QStringList() << QStringLiteral("Registration")
                                    << QStringLiteral("Entry time")
                                    << QStringLiteral("Parking slot"));
    QPushButton *sortButton = new QPushButton(QStringLiteral("Sort records"));
    QHBoxLayout *sortBar = new QHBoxLayout;
    sortBar->addWidget(new QLabel(QStringLiteral("Sort by")));
    sortBar->addWidget(sortBox);
    sortBar->addWidget(sortButton);
    sortBar->addStretch();

    connect(parkButton, &QPushButton::clicked, this, [this]() { parkFromForm(); });
    connect(updateButton, &QPushButton::clicked, this, [this]() { updateFromForm(); });
    connect(exitButton, &QPushButton::clicked, this, [this]() { exitSelectedVehicle(); });
    connect(searchButton, &QPushButton::clicked, this, [this]() { searchVehicle(); });
    connect(sortButton, &QPushButton::clicked, this, [this, sortBox]() {
        sortVehicles(sortBox->currentIndex());
    });
    connect(vehicleTable, &QTableWidget::cellDoubleClicked, this,
            [this](int row, int) {
                if (vehicleTable->item(row, 0) != nullptr)
                    registrationInput->setText(vehicleTable->item(row, 0)->text());
                if (vehicleTable->item(row, 1) != nullptr)
                    ownerInput->setText(vehicleTable->item(row, 1)->text());
                if (vehicleTable->item(row, 2) != nullptr)
                    typeInput->setCurrentText(vehicleTable->item(row, 2)->text());
            });

    layout->addWidget(title);
    layout->addLayout(form);
    layout->addLayout(sortBar);
    layout->addWidget(vehicleTable, 1);
    return page;
}

QWidget *MainWindow::buildQueuePage()
{
    QWidget *page = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setContentsMargins(28, 24, 28, 28);
    QLabel *title = new QLabel(QStringLiteral("Waiting queue"));
    title->setObjectName(QStringLiteral("pageTitle"));
    QLabel *subtitle = new QLabel(QStringLiteral("First Come, First Served — the queue head receives the next available slot."));
    subtitle->setObjectName(QStringLiteral("mutedLabel"));
    queueTable = makeTable(QStringList()
                               << QStringLiteral("Position")
                               << QStringLiteral("Registration")
                               << QStringLiteral("Owner")
                               << QStringLiteral("Vehicle type"));
    layout->addWidget(title);
    layout->addWidget(subtitle);
    layout->addWidget(queueTable, 1);
    return page;
}

QWidget *MainWindow::buildHistoryPage()
{
    QWidget *page = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setContentsMargins(28, 24, 28, 28);
    QLabel *title = new QLabel(QStringLiteral("Parking history"));
    title->setObjectName(QStringLiteral("pageTitle"));
    historyFilter = new QLineEdit;
    historyFilter->setPlaceholderText(QStringLiteral("Search history by registration, owner, or vehicle type"));
    connect(historyFilter, &QLineEdit::textChanged, this, [this]() { refreshHistory(); });
    historyTable = makeTable(QStringList()
                                 << QStringLiteral("Registration")
                                 << QStringLiteral("Owner")
                                 << QStringLiteral("Vehicle type")
                                 << QStringLiteral("Slot")
                                 << QStringLiteral("Entry")
                                 << QStringLiteral("Exit")
                                 << QStringLiteral("Fee"));
    layout->addWidget(title);
    layout->addWidget(historyFilter);
    layout->addWidget(historyTable, 1);
    return page;
}

QWidget *MainWindow::buildReportsPage()
{
    QWidget *page = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setContentsMargins(28, 24, 28, 28);
    QLabel *title = new QLabel(QStringLiteral("Reports and statistics"));
    title->setObjectName(QStringLiteral("pageTitle"));
    QLabel *subtitle = new QLabel(QStringLiteral("Daily exit counts and collected parking revenue"));
    subtitle->setObjectName(QStringLiteral("mutedLabel"));
    reportGranularity = new QComboBox;
    reportGranularity->addItems(QStringList() << QStringLiteral("Daily")
                                               << QStringLiteral("Monthly"));
    connect(reportGranularity, &QComboBox::currentTextChanged, this,
            [this](const QString &) { refreshReports(); });
    reportTable = makeTable(QStringList()
                                << QStringLiteral("Date")
                                << QStringLiteral("Exited vehicles")
                                << QStringLiteral("Revenue"));
    layout->addWidget(title);
    layout->addWidget(subtitle);
    layout->addWidget(reportGranularity, 0, Qt::AlignLeft);
    layout->addWidget(reportTable, 1);
    return page;
}

QWidget *MainWindow::buildSettingsPage()
{
    QWidget *page = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setContentsMargins(28, 24, 28, 28);
    QLabel *title = new QLabel(QStringLiteral("Parking settings"));
    title->setObjectName(QStringLiteral("pageTitle"));
    QLabel *note = new QLabel(QStringLiteral("Capacity is limited to 20 slots. A capacity change is rejected if it would exclude an occupied slot."));
    note->setWordWrap(true);
    note->setObjectName(QStringLiteral("mutedLabel"));
    QFrame *panel = new QFrame;
    panel->setObjectName(QStringLiteral("panel"));
    QGridLayout *form = new QGridLayout(panel);
    capacityInput = new QSpinBox;
    capacityInput->setRange(1, 20);
    firstRateInput = new QSpinBox;
    firstRateInput->setRange(0, 1000000);
    extraRateInput = new QSpinBox;
    extraRateInput->setRange(0, 1000000);
    QPushButton *saveButton = new QPushButton(QStringLiteral("Save settings"));
    form->addWidget(new QLabel(QStringLiteral("Parking capacity")), 0, 0);
    form->addWidget(capacityInput, 0, 1);
    form->addWidget(new QLabel(QStringLiteral("First hour rate (Rs.)")), 1, 0);
    form->addWidget(firstRateInput, 1, 1);
    form->addWidget(new QLabel(QStringLiteral("Additional hour rate (Rs.)")), 2, 0);
    form->addWidget(extraRateInput, 2, 1);
    form->addWidget(saveButton, 3, 1);
    connect(saveButton, &QPushButton::clicked, this, [this]() {
        if (!parking.setCapacity(capacityInput->value()))
        {
            showMessage(QStringLiteral("Capacity cannot be reduced below an occupied slot number."), true);
            refreshAll();
            return;
        }
        if (!parking.setFeeRates(firstRateInput->value(), extraRateInput->value()))
        {
            showMessage(QStringLiteral("Parking rates must be zero or greater."), true);
            refreshAll();
            return;
        }
        if (saveSnapshotOrRestore())
            showMessage(QStringLiteral("Settings saved to the local SQLite database."));
    });
    layout->addWidget(title);
    layout->addWidget(note);
    layout->addWidget(panel, 0, Qt::AlignLeft | Qt::AlignTop);
    layout->addStretch();
    return page;
}

void MainWindow::parkFromForm()
{
    const std::string registration = registrationInput->text().trimmed().toStdString();
    const std::string owner = ownerInput->text().trimmed().toStdString();
    const std::string type = typeInput->currentText().toStdString();
    if (registration.empty() || owner.empty())
    {
        showMessage(QStringLiteral("Registration and owner name are required."), true);
        return;
    }
    if (parking.isDuplicateRegistration(registration))
    {
        showMessage(QStringLiteral("That registration is already parked or waiting."), true);
        return;
    }

    const int parkedBefore = parking.parkedCount();
    const int waitingBefore = parking.waitingCount();
    const bool parked = parking.parkVehicle(registration, owner, type);
    const bool queued = parking.waitingCount() == waitingBefore + 1;
    if (!parked && !queued)
    {
        showMessage(QStringLiteral("The vehicle could not be added. Check available memory and input."), true);
        return;
    }
    if (parked && parking.parkedCount() != parkedBefore + 1)
    {
        showMessage(QStringLiteral("Parking operation did not complete as expected."), true);
        return;
    }
    if (saveSnapshotOrRestore())
        showMessage(parked ? QStringLiteral("Vehicle parked and slot assigned.")
                           : QStringLiteral("Parking is full; vehicle added to the FCFS queue."));
}

void MainWindow::updateFromForm()
{
    if (!parking.updateVehicle(registrationInput->text().trimmed().toStdString(),
                               ownerInput->text().trimmed().toStdString(),
                               typeInput->currentText().toStdString()))
    {
        showMessage(QStringLiteral("Vehicle not found, or owner details are invalid."), true);
        return;
    }
    if (saveSnapshotOrRestore())
        showMessage(QStringLiteral("Vehicle details updated."));
}

void MainWindow::exitSelectedVehicle()
{
    const std::string registration = registrationInput->text().trimmed().toStdString();
    if (!parking.exitVehicle(registration))
    {
        showMessage(QStringLiteral("No parked vehicle has that registration."), true);
        return;
    }

    HistoryNode *receipt = parking.historyRecords();
    if (!saveSnapshotOrRestore())
        return;
    if (receipt != nullptr)
    {
        const QString duration = QString::number(
            static_cast<qlonglong>(std::difftime(receipt->exitTime, receipt->entryTime) / 60.0));
        QMessageBox::information(
            this, QStringLiteral("Parking receipt"),
            QStringLiteral("Registration: %1\nSlot: %2\nEntry: %3\nExit: %4\nDuration: %5 minutes\nTotal charge: Rs. %6")
                .arg(QString::fromStdString(receipt->registration))
                .arg(receipt->slotNumber)
                .arg(formatTimestamp(receipt->entryTime))
                .arg(formatTimestamp(receipt->exitTime))
                .arg(duration)
                .arg(receipt->fee));
    }
    showMessage(QStringLiteral("Vehicle exited. The next waiting vehicle was assigned automatically when applicable."));
}

void MainWindow::searchVehicle()
{
    const std::string registration = registrationInput->text().trimmed().toStdString();
    ParkedNode *vehicle = parking.searchVehicleHashed(registration);
    if (vehicle == nullptr)
    {
        showMessage(QStringLiteral("Parked vehicle not found (hash lookup)."), true);
        return;
    }
    QMessageBox::information(
        this, QStringLiteral("Vehicle found"),
        QStringLiteral("%1\nOwner: %2\nType: %3\nSlot: %4\nEntry: %5")
            .arg(QString::fromStdString(vehicle->vehicle.registration))
            .arg(QString::fromStdString(vehicle->vehicle.ownerName))
            .arg(QString::fromStdString(vehicle->vehicle.vehicleType))
            .arg(vehicle->vehicle.slotNumber)
            .arg(formatTimestamp(vehicle->vehicle.entryTime)));
}

void MainWindow::sortVehicles(int sortMode)
{
    if (sortMode == 0)
        parking.sortParkedVehiclesByRegistration();
    else if (sortMode == 1)
        parking.sortParkedVehiclesByParkingTime();
    else
        parking.sortParkedVehiclesBySlot();
    if (saveSnapshotOrRestore())
        showMessage(QStringLiteral("Parked vehicle records sorted."));
}

void MainWindow::refreshAll()
{
    refreshDashboard();
    refreshSlots();
    refreshVehicles();
    refreshQueue();
    refreshHistory();
    refreshReports();
    if (capacityInput != nullptr)
        capacityInput->setValue(parking.capacity());
    if (firstRateInput != nullptr)
        firstRateInput->setValue(static_cast<int>(parking.firstHourRate()));
    if (extraRateInput != nullptr)
        extraRateInput->setValue(static_cast<int>(parking.additionalHourRate()));
}

void MainWindow::refreshDashboard()
{
    if (parkedMetric == nullptr)
        return;
    parkedMetric->setText(QString::number(parking.parkedCount()));
    availableMetric->setText(QString::number(parking.availableSlotCount()));
    waitingMetric->setText(QString::number(parking.waitingCount()));

    long long revenue = 0;
    for (HistoryNode *node = parking.historyRecords(); node != nullptr; node = node->next)
        revenue += node->fee;
    revenueMetric->setText(QStringLiteral("Rs. %1").arg(revenue));

    QPieSeries *series = new QPieSeries;
    series->append(QStringLiteral("Occupied"), parking.parkedCount());
    series->append(QStringLiteral("Available"), parking.availableSlotCount());
    if (series->slices().size() >= 2)
    {
        series->slices().at(0)->setBrush(QBrush(RED));
        series->slices().at(1)->setBrush(QBrush(GREEN));
    }
    QChart *chart = new QChart;
    chart->addSeries(series);
    chart->setTitle(QStringLiteral("%1 / %2 slots occupied")
                        .arg(parking.parkedCount())
                        .arg(parking.capacity()));
    chart->legend()->setAlignment(Qt::AlignBottom);
    occupancyChart->setChart(chart);

    QString activity;
    int displayed = 0;
    for (HistoryNode *node = parking.historyRecords();
         node != nullptr && displayed < 5;
         node = node->next, ++displayed)
    {
        activity += QStringLiteral("<b>%1</b> exited • Rs. %2<br><span style='color:#75839a'>%3</span><br><br>")
                        .arg(QString::fromStdString(node->registration))
                        .arg(node->fee)
                        .arg(formatTimestamp(node->exitTime));
    }
    if (activity.isEmpty())
        activity = QStringLiteral("<span style='color:#75839a'>No exits recorded yet.</span>");
    recentActivity->setText(activity);

    bool available[ParkingGraph::MAX_ZONES] = {};
    const ParkingSlot *slotData = parking.parkingSlots();
    for (int i = 0; i < parking.capacity(); ++i)
        if (!slotData[i].occupied)
            available[(slotData[i].slotNumber - 1) % ParkingGraph::MAX_ZONES] = true;
    const int nearest = parkingGraph.nearestAvailableZone(4, available);
    QString zoneSummary = nearest < 0
                              ? QStringLiteral("No available zone")
                              : QStringLiteral("Nearest available zone from Central: %1")
                                    .arg(QString::fromStdString(parkingGraph.zoneName(nearest)));
    double predictedAvailability = 0.0;
    int sampleDays = 0;
    if (parking.predictAvailabilityForHour(QTime::currentTime().hour(),
                                           predictedAvailability, sampleDays))
    {
        zoneSummary += QStringLiteral("<br>Historical availability estimate for this hour: %1% "
                                      "(%2 sampled days)")
                           .arg(predictedAvailability, 0, 'f', 0)
                           .arg(sampleDays);
    }
    else
    {
        zoneSummary += QStringLiteral("<br>Availability estimate: not enough recent history yet.");
    }
    nearestZone->setText(zoneSummary);
}

void MainWindow::refreshSlots()
{
    if (slotGridLayout == nullptr)
        return;
    while (QLayoutItem *item = slotGridLayout->takeAt(0))
    {
        delete item->widget();
        delete item;
    }

    const ParkingSlot *slotData = parking.parkingSlots();
    const QString filter = slotFilter != nullptr ? slotFilter->text().trimmed() : QString();
    int startRow = 0;
    if (parking.waitingCount() > 0)
    {
        QLabel *queueStatus = new QLabel(
            QStringLiteral("WAITING QUEUE • %1 vehicle(s) • FCFS")
                .arg(parking.waitingCount()));
        queueStatus->setStyleSheet(QStringLiteral("background:%1;color:white;padding:12px;"
                                                  "font-weight:700;border-radius:8px;")
                                       .arg(AMBER.name()));
        slotGridLayout->addWidget(queueStatus, 0, 0, 1, 4);
        startRow = 1;
    }
    int visibleSlots = 0;
    for (int i = 0; i < parking.capacity(); ++i)
    {
        ParkedNode *vehicle = nullptr;
        for (ParkedNode *node = parking.parkedVehicles(); node != nullptr; node = node->next)
            if (node->vehicle.slotNumber == slotData[i].slotNumber)
                vehicle = node;
        const QString registration = vehicle == nullptr
                                         ? QStringLiteral("Available")
                                         : QString::fromStdString(vehicle->vehicle.registration);
        if (!filter.isEmpty() &&
            !QString::number(slotData[i].slotNumber).contains(filter, Qt::CaseInsensitive) &&
            !registration.contains(filter, Qt::CaseInsensitive))
            continue;

        QPushButton *card = new QPushButton(
            QStringLiteral("SLOT %1\n%2").arg(slotData[i].slotNumber).arg(registration));
        card->setMinimumSize(175, 96);
        card->setStyleSheet(QStringLiteral("QPushButton { background:%1; color:white; "
                                           "font-size:15px; font-weight:700; border-radius:10px; }")
                                .arg(vehicle == nullptr ? GREEN.name() : RED.name()));
        slotGridLayout->addWidget(card, startRow + (visibleSlots / 4), visibleSlots % 4);
        ++visibleSlots;
    }
}

void MainWindow::refreshVehicles()
{
    if (vehicleTable == nullptr)
        return;
    vehicleTable->setSortingEnabled(false);
    vehicleTable->setRowCount(0);
    int row = 0;
    for (ParkedNode *node = parking.parkedVehicles(); node != nullptr; node = node->next)
    {
        vehicleTable->insertRow(row);
        putCell(vehicleTable, row, 0, QString::fromStdString(node->vehicle.registration));
        putCell(vehicleTable, row, 1, QString::fromStdString(node->vehicle.ownerName));
        putCell(vehicleTable, row, 2, QString::fromStdString(node->vehicle.vehicleType));
        putCell(vehicleTable, row, 3, QString::number(node->vehicle.slotNumber));
        putCell(vehicleTable, row, 4, formatTimestamp(node->vehicle.entryTime));
        ++row;
    }
    vehicleTable->setSortingEnabled(true);
}

void MainWindow::refreshQueue()
{
    if (queueTable == nullptr)
        return;
    queueTable->setSortingEnabled(false);
    queueTable->setRowCount(0);
    int row = 0;
    for (WaitingNode *node = parking.waitingVehicles(); node != nullptr; node = node->next)
    {
        queueTable->insertRow(row);
        putCell(queueTable, row, 0, QString::number(row + 1));
        putCell(queueTable, row, 1, QString::fromStdString(node->registration));
        putCell(queueTable, row, 2, QString::fromStdString(node->ownerName));
        putCell(queueTable, row, 3, QString::fromStdString(node->vehicleType));
        ++row;
    }
    queueTable->setSortingEnabled(true);
}

void MainWindow::refreshHistory()
{
    if (historyTable == nullptr)
        return;
    historyTable->setSortingEnabled(false);
    historyTable->setRowCount(0);
    const QString filter = historyFilter != nullptr ? historyFilter->text().trimmed() : QString();
    int row = 0;
    for (HistoryNode *node = parking.historyRecords(); node != nullptr; node = node->next)
    {
        const QString registration = QString::fromStdString(node->registration);
        const QString owner = QString::fromStdString(node->ownerName);
        const QString type = QString::fromStdString(node->vehicleType);
        if (!filter.isEmpty() &&
            !registration.contains(filter, Qt::CaseInsensitive) &&
            !owner.contains(filter, Qt::CaseInsensitive) &&
            !type.contains(filter, Qt::CaseInsensitive))
            continue;
        historyTable->insertRow(row);
        putCell(historyTable, row, 0, registration);
        putCell(historyTable, row, 1, owner);
        putCell(historyTable, row, 2, type);
        putCell(historyTable, row, 3, QString::number(node->slotNumber));
        putCell(historyTable, row, 4, formatTimestamp(node->entryTime));
        putCell(historyTable, row, 5, formatTimestamp(node->exitTime));
        putCell(historyTable, row, 6, QString::number(node->fee));
        ++row;
    }
    historyTable->setSortingEnabled(true);
}

void MainWindow::refreshReports()
{
    if (reportTable == nullptr)
        return;
    std::map<QString, std::pair<int, long long> > daily;
    for (HistoryNode *node = parking.historyRecords(); node != nullptr; node = node->next)
    {
        const QDate exitDate = QDateTime::fromSecsSinceEpoch(
                                   static_cast<qint64>(node->exitTime))
                                   .date();
        const QString date = reportGranularity != nullptr &&
                                     reportGranularity->currentIndex() == 1
                                 ? exitDate.toString(QStringLiteral("yyyy-MM"))
                                 : exitDate.toString(QStringLiteral("yyyy-MM-dd"));
        ++daily[date].first;
        daily[date].second += node->fee;
    }

    reportTable->setSortingEnabled(false);
    reportTable->setRowCount(0);
    int row = 0;
    for (std::map<QString, std::pair<int, long long> >::const_reverse_iterator it =
             daily.rbegin();
         it != daily.rend();
         ++it)
    {
        reportTable->insertRow(row);
        putCell(reportTable, row, 0, it->first);
        putCell(reportTable, row, 1, QString::number(it->second.first));
        putCell(reportTable, row, 2, QStringLiteral("Rs. %1").arg(it->second.second));
        ++row;
    }
    reportTable->setSortingEnabled(true);
}

bool MainWindow::saveSnapshotOrRestore()
{
    QString error;
    if (database.saveSnapshot(parking, &error))
    {
        refreshAll();
        return true;
    }
    QString restoreError;
    if (!database.loadInto(parking, &restoreError))
        error += QStringLiteral("\nRestoring last saved state also failed: ") + restoreError;
    refreshAll();
    showMessage(error, true);
    return false;
}

void MainWindow::showMessage(const QString &message, bool warning)
{
    statusBar()->showMessage(message, 6000);
    if (warning)
        QMessageBox::warning(this, QStringLiteral("Smart Parking"), message);
}

QString MainWindow::formatTimestamp(std::time_t value)
{
    return QDateTime::fromSecsSinceEpoch(static_cast<qint64>(value))
        .toString(QStringLiteral("yyyy-MM-dd HH:mm"));
}
