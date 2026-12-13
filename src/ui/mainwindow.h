#pragma once

// The application main window: owns the engine, drives the computer players on
// a paced timer, and hosts all menus, dialogs, settings and statistics.
//
// The window is a thin controller over the pure engine (HeartsGame) and the
// board view (GameBoard); it never implements game rules itself.

#include "card.h"
#include "game.h"

#include <QLabel>
#include <QMainWindow>
#include <QSettings>
#include <QTimer>

#include <array>
#include <functional>
#include <memory>
#include <random>

class QTranslator;

namespace ui {

class GameBoard;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

    // Re-applies every translatable string. Called at startup and whenever the
    // language changes (without resetting the match).
    void retranslate();

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    void newMatch();
    void onHumanCardClicked(hearts::Card card);
    void onPassConfirmed(std::array<hearts::Card, 3> cards);
    void onZoomChosen();
    void onBackStyleChosen();
    void onLanguageChosen();
    void showStatistics();
    void showRules();
    void showAbout();
    void runPendingStep();

private:
    // Advances the game by one "atomic step" and schedules the next one.
    void pump();
    void refreshUI();
    void scheduleStep(int delayMs, std::function<void()> step);
    void showHandOverDialog();
    void showMatchOverDialog();
    void loadSettings();
    void saveSettings();
    void buildMenus();
    void buildBoard();
    void setLanguage(const QString& lang);

    static QString seatName(int seat);

    std::unique_ptr<hearts::HeartsGame> game_;
    std::mt19937 rng_;
    GameBoard* board_ = nullptr;
    QTimer* aiTimer_ = nullptr;
    std::function<void()> pendingStep_;

    bool handOverShown_ = false;
    bool matchOverShown_ = false;

    QLabel* statusLabel_ = nullptr;

    // Menu actions kept as members so they can be retranslated on the fly.
    class QAction* actNewMatch_ = nullptr;
    class QAction* actQuit_ = nullptr;
    class QAction* actStatistics_ = nullptr;
    class QAction* actRules_ = nullptr;
    class QAction* actAbout_ = nullptr;
    std::array<class QAction*, 5> zoomActions_{};
    std::array<class QAction*, 4> backActions_{};
    std::array<class QAction*, 2> langActions_{};  // 0 = English, 1 = Svenska

    QSettings settings_;
    QString language_ = QStringLiteral("en");
    QTranslator* translator_ = nullptr;
};

}  // namespace ui