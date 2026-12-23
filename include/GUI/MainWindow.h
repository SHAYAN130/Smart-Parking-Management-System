#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include "DSA/ParkingGraph.h"

#include <QMainWindow>

class QLabel;
class QGridLayout;
class QLineEdit;
class QSpinBox;
class QStackedWidget;
class QTableWidget;
class QVBoxLayout;
class QChartView;
class QComboBox;
class ParkingDatabase;
class ParkingSystem;

class MainWindow : public QMainWindow
{
public:
    MainWindow(ParkingSystem &parking, ParkingDatabase &database);

private:
    ParkingSystem &parking;
    ParkingDatabase &database;
    ParkingGraph parkingGraph;
    QStackedWidget *pageStack;
    QLabel *parkedMetric;
    QLabel *availableMetric;
    QLabel *waitingMetric;
    QLabel *revenueMetric;
    QLabel *recentActivity;
    QLabel *nearestZone;
    QChartView *occupancyChart;
    QLineEdit *registrationInput;
    QLineEdit *ownerInput;
    QComboBox *typeInput;
    QLineEdit *slotFilter;
    QLineEdit *historyFilter;
    QTableWidget *vehicleTable;
    QTableWidget *queueTable;
    QTableWidget *historyTable;
    QTableWidget *reportTable;
    QComboBox *reportGranularity;
    QGridLayout *slotGridLayout;
    QSpinBox *capacityInput;
    QSpinBox *firstRateInput;
    QSpinBox *extraRateInput;

    QWidget *buildDashboardPage();
    QWidget *buildSlotsPage();
    QWidget *buildVehiclesPage();
    QWidget *buildQueuePage();
    QWidget *buildHistoryPage();
    QWidget *buildReportsPage();
    QWidget *buildSettingsPage();
    void refreshAll();
    void refreshDashboard();
    void refreshSlots();
    void refreshVehicles();
    void refreshQueue();
    void refreshHistory();
    void refreshReports();
    bool saveSnapshotOrRestore();
    void parkFromForm();
    void updateFromForm();
    void exitSelectedVehicle();
    void searchVehicle();
    void sortVehicles(int sortMode);
    void showMessage(const QString &message, bool warning = false);
    static QString formatTimestamp(std::time_t value);
};

#endif
