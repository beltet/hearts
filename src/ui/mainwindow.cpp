// Implementation of the application main window. See mainwindow.h.

#include "mainwindow.h"

#include "ai.h"
#include "gameboard.h"

#include <QActionGroup>
#include <QAbstractButton>
#include <QApplication>
#include <QCloseEvent>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QStatusBar>
#include <QTranslator>

#include <algorithm>

namespace ui {

using hearts::Card;
using hearts::HeartsGame;
using hearts::Phase;

namespace {
constexpr int kAiMoveDelayMs = 360;
constexpr int kTrickRevealMs = 620;
constexpr int kPassDelayMs = 170;
}  // namespace

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent), rng_(std::random_device{}()) {
    buildBoard();
    buildMenus();
    loadSettings();
    retranslate();
    newMatch();
}

QString MainWindow::seatName(int seat) {
    switch (seat) {
        case 0:  return tr("You");
        case 1:  return tr("Left");
        case 2:  return tr("Across");
        default: return tr("Right");
    }
}

void MainWindow::buildBoard() {
    board_ = new GameBoard(this);
    setCentralWidget(board_);
    statusLabel_ = new QLabel(this);
    statusBar()->addWidget(statusLabel_, 1);
    connect(board_, &GameBoard::humanCardClicked, this, &MainWindow::onHumanCardClicked);
    connect(board_, &GameBoard::passConfirmed, this, &MainWindow::onPassConfirmed);
    aiTimer_ = new QTimer(this);
    aiTimer_->setSingleShot(true);
    connect(aiTimer_, &QTimer::timeout, this, &MainWindow::runPendingStep);
}

void MainWindow::buildMenus() {
    // File
    QMenu* fileMenu = menuBar()->addMenu(QString());
    fileMenu->setObjectName("fileMenu");
    actNewMatch_ = fileMenu->addAction(QString(), this, &MainWindow::newMatch);
    actNewMatch_->setShortcut(QKeySequence::New);
    fileMenu->addSeparator();
    actQuit_ = fileMenu->addAction(QString(), this, &MainWindow::close);
    actQuit_->setShortcut(QKeySequence::Quit);

    // Game
    QMenu* gameMenu = menuBar()->addMenu(QString());
    gameMenu->setObjectName("gameMenu");

    QMenu* zoomMenu = gameMenu->addMenu(QString());
    zoomMenu->setObjectName("zoomMenu");
    QActionGroup* zoomGroup = new QActionGroup(this);
    for (int i = 0; i < GameBoard::ZoomCount; ++i) {
        zoomActions_[i] = zoomMenu->addAction(QString::number(i + 1) + "x");
        zoomActions_[i]->setCheckable(true);
        zoomGroup->addAction(zoomActions_[i]);
        connect(zoomActions_[i], &QAction::triggered, this, [this, i]() {
            board_->setZoomIndex(i);
            onZoomChosen();
        });
    }

    QMenu* backMenu = gameMenu->addMenu(QString());
    backMenu->setObjectName("backMenu");
    QActionGroup* backGroup = new QActionGroup(this);
    for (int i = 0; i < 4; ++i) {
        backActions_[i] = backMenu->addAction(QString());
        backActions_[i]->setCheckable(true);
        backGroup->addAction(backActions_[i]);
        connect(backActions_[i], &QAction::triggered, this, [this, i]() {
            board_->setBackStyle(i);
            onBackStyleChosen();
        });
    }

    QMenu* langMenu = gameMenu->addMenu(QString());
    langMenu->setObjectName("langMenu");
    QActionGroup* langGroup = new QActionGroup(this);
    const char* langNames[2] = {"English", "Svenska"};
    for (int i = 0; i < 2; ++i) {
        langActions_[i] = langMenu->addAction(QString::fromLatin1(langNames[i]));
        langActions_[i]->setCheckable(true);
        langGroup->addAction(langActions_[i]);
        connect(langActions_[i], &QAction::triggered, this, [this, i]() {
            setLanguage(i == 0 ? QStringLiteral("en") : QStringLiteral("sv"));
            onLanguageChosen();
        });
    }

    gameMenu->addSeparator();
    actStatistics_ = gameMenu->addAction(QString(), this, &MainWindow::showStatistics);

    // Help
    QMenu* helpMenu = menuBar()->addMenu(QString());
    helpMenu->setObjectName("helpMenu");
    actRules_ = helpMenu->addAction(QString(), this, &MainWindow::showRules);
    helpMenu->addSeparator();
    actAbout_ = helpMenu->addAction(QString(), this, &MainWindow::showAbout);
}

void MainWindow::retranslate() {
    setWindowTitle(tr("Hearts 3.1"));
    menuBar()->findChild<QMenu*>("fileMenu")->setTitle(tr("&File"));
    menuBar()->findChild<QMenu*>("gameMenu")->setTitle(tr("&Game"));
    menuBar()->findChild<QMenu*>("helpMenu")->setTitle(tr("&Help"));
    menuBar()->findChild<QMenu*>("zoomMenu")->setTitle(tr("&Zoom"));
    menuBar()->findChild<QMenu*>("backMenu")->setTitle(tr("Card &Back"));
    menuBar()->findChild<QMenu*>("langMenu")->setTitle(tr("&Language"));

    actNewMatch_->setText(tr("&New Match"));
    actQuit_->setText(tr("&Quit"));
    actStatistics_->setText(tr("&Statistics..."));
    actRules_->setText(tr("&Rules..."));
    actAbout_->setText(tr("&About Hearts..."));

    static const char* kZoomLabels[GameBoard::ZoomCount] = {
        "1\u00d7", "1.5\u00d7", "2\u00d7", "2.5\u00d7", "3\u00d7"};
    for (int i = 0; i < GameBoard::ZoomCount; ++i) {
        zoomActions_[i]->setText(QString::fromUtf8(kZoomLabels[i]));
    }
    backActions_[0]->setText(tr("Classic Blue"));
    backActions_[1]->setText(tr("Oxblood"));
    backActions_[2]->setText(tr("Forest"));
    backActions_[3]->setText(tr("Charcoal"));

    refreshUI();
    board_->update();
}

void MainWindow::loadSettings() {
    board_->setZoomIndex(settings_.value(QStringLiteral("zoom"), 0).toInt());
    board_->setBackStyle(settings_.value(QStringLiteral("backStyle"), 0).toInt());
    language_ = settings_.value(QStringLiteral("language"), QStringLiteral("en")).toString();

    // Check the saved menu options.
    if (zoomActions_[board_->zoomIndex()]) zoomActions_[board_->zoomIndex()]->setChecked(true);
    if (backActions_[board_->backStyle()]) backActions_[board_->backStyle()]->setChecked(true);
    const bool swedish = (language_ == QStringLiteral("sv"));
    langActions_[swedish ? 1 : 0]->setChecked(true);

    setLanguage(language_);
    restoreGeometry(settings_.value(QStringLiteral("geometry")).toByteArray());
}

void MainWindow::saveSettings() {
    settings_.setValue(QStringLiteral("zoom"), board_->zoomIndex());
    settings_.setValue(QStringLiteral("backStyle"), board_->backStyle());
    settings_.setValue(QStringLiteral("language"), language_);
    settings_.setValue(QStringLiteral("geometry"), saveGeometry());
}

void MainWindow::setLanguage(const QString& lang) {
    if (lang == language_ && translator_) return;
    language_ = lang;
    if (translator_) {
        QApplication::removeTranslator(translator_);
        delete translator_;
        translator_ = nullptr;
    }
    if (lang != QStringLiteral("en")) {
        translator_ = new QTranslator(this);
        if (translator_->load(QStringLiteral(":i18n/hearts_%1.qm").arg(lang))) {
            QApplication::installTranslator(translator_);
        } else {
            delete translator_;
            translator_ = nullptr;
        }
    }
    retranslate();
}

void MainWindow::closeEvent(QCloseEvent* event) {
    saveSettings();
    QMainWindow::closeEvent(event);
}

void MainWindow::scheduleStep(int delayMs, std::function<void()> step) {
    pendingStep_ = std::move(step);
    aiTimer_->start(delayMs);
}

void MainWindow::runPendingStep() {
    auto step = std::move(pendingStep_);
    pendingStep_ = nullptr;
    if (step) step();
}

void MainWindow::newMatch() {
    aiTimer_->stop();
    pendingStep_ = nullptr;
    handOverShown_ = false;
    matchOverShown_ = false;
    game_ = std::make_unique<HeartsGame>(static_cast<std::uint32_t>(std::random_device{}()));
    rng_.seed(static_cast<std::uint32_t>(std::random_device{}()));
    board_->setGame(game_.get());
    pump();
}

void MainWindow::pump() {
    refreshUI();
    if (!game_) return;
    switch (game_->phase()) {
        case Phase::Passing:
            if (game_->canSubmitPass(0)) {
                // Wait for the human to pick three cards.
            } else {
                int next = -1;
                for (int p = 1; p < HeartsGame::PlayerCount; ++p) {
                    if (game_->canSubmitPass(p)) {
                        next = p;
                        break;
                    }
                }
                if (next >= 0) {
                    scheduleStep(kPassDelayMs, [this, next]() {
                        const auto cards = hearts::ai::choosePass(game_->hand(next), rng_);
                        game_->submitPass(next, cards);
                        pump();
                    });
                }
            }
            break;
        case Phase::Playing:
            if (game_->trickComplete()) {
                scheduleStep(kTrickRevealMs, [this]() {
                    game_->collectTrick();
                    pump();
                });
            } else if (game_->currentPlayer() != 0) {
                const int p = game_->currentPlayer();
                scheduleStep(kAiMoveDelayMs, [this, p]() {
                    const Card c = hearts::ai::chooseMove(*game_, p, rng_);
                    game_->playCard(p, c);
                    pump();
                });
            }
            // Otherwise it is the human's turn: wait for a click.
            break;
        case Phase::HandOver:
            if (!handOverShown_) {
                handOverShown_ = true;
                showHandOverDialog();
            }
            break;
        case Phase::MatchOver:
            if (!matchOverShown_) {
                matchOverShown_ = true;
                showMatchOverDialog();
            }
            break;
    }
}

void MainWindow::refreshUI() {
    if (!game_) {
        statusLabel_->clear();
        return;
    }
    auto dirText = [this]() -> QString {
        switch (game_->passDirection()) {
            case hearts::PassDirection::Left:   return tr("left");
            case hearts::PassDirection::Right:  return tr("right");
            case hearts::PassDirection::Across: return tr("across");
            default:                            return tr("none");
        }
    };
    QString status;
    switch (game_->phase()) {
        case Phase::Passing:
            status = tr("Deal %1 — pass %2").arg(game_->dealNumber()).arg(dirText());
            status += game_->canSubmitPass(0) ? tr(" — select three cards")
                                              : tr(" — waiting for computers");
            break;
        case Phase::Playing: {
            status = tr("Deal %1 — trick %2").arg(game_->dealNumber()).arg(game_->trickNumber());
            if (game_->heartsBroken()) status += tr(" — hearts broken");
            status += (game_->currentPlayer() == 0)
                          ? tr(" — your turn")
                          : tr(" — %1 is playing").arg(seatName(game_->currentPlayer()));
            break;
        }
        case Phase::HandOver:
            status = tr("Deal %1 complete").arg(game_->dealNumber());
            break;
        case Phase::MatchOver:
            status = tr("Match over");
            break;
    }
    statusLabel_->setText(status);
}

void MainWindow::onHumanCardClicked(Card card) {
    if (!game_ || game_->phase() != Phase::Playing) return;
    if (game_->currentPlayer() != 0) return;
    if (!game_->isLegalMove(0, card)) return;
    if (game_->playCard(0, card)) {
        pump();
    }
}

void MainWindow::onPassConfirmed(std::array<Card, 3> cards) {
    if (!game_ || game_->phase() != Phase::Passing) return;
    board_->clearSelection();
    if (game_->submitPass(0, cards)) {
        pump();
    }
}

void MainWindow::showHandOverDialog() {
    QString msg = tr("Deal %1 — points taken this deal:").arg(game_->dealNumber());
    for (int p = 0; p < HeartsGame::PlayerCount; ++p) {
        msg += QStringLiteral("\n%1: %2  (total %3)")
                   .arg(seatName(p))
                   .arg(game_->handPoints(p))
                   .arg(game_->totalPoints(p));
    }
    if (game_->moonShooter() >= 0) {
        msg += QStringLiteral("\n\n") + tr("%1 shot the moon!").arg(seatName(game_->moonShooter()));
    }
    QMessageBox box(this);
    box.setWindowTitle(tr("Deal complete"));
    box.setText(msg);
    box.setStandardButtons(QMessageBox::Ok);
    box.button(QMessageBox::Ok)->setText(tr("Next Deal"));
    box.exec();
    handOverShown_ = false;
    game_->continueAfterHandOver();
    pump();
}

void MainWindow::showMatchOverDialog() {
    const auto winners = game_->matchWinners();
    QString msg = tr("Match over after %1 deals.").arg(game_->dealNumber());
    for (int p = 0; p < HeartsGame::PlayerCount; ++p) {
        msg += QStringLiteral("\n%1: %2").arg(seatName(p)).arg(game_->totalPoints(p));
    }
    QString winnerText;
    for (int w : winners) {
        if (!winnerText.isEmpty()) winnerText += QStringLiteral(", ");
        winnerText += seatName(w);
    }
    msg += QStringLiteral("\n\n") + tr("Winner: %1").arg(winnerText);

    // Count this match exactly once (guarded by matchOverShown_).
    const int matches = settings_.value(QStringLiteral("stats/matches"), 0).toInt() + 1;
    settings_.setValue(QStringLiteral("stats/matches"), matches);
    for (int p = 0; p < HeartsGame::PlayerCount; ++p) {
        const QString key = QStringLiteral("stats/wins/%1").arg(p);
        const bool won = std::find(winners.begin(), winners.end(), p) != winners.end();
        const int wins = settings_.value(key, 0).toInt() + (won ? 1 : 0);
        settings_.setValue(key, wins);
    }
    settings_.sync();

    QMessageBox box(this);
    box.setWindowTitle(tr("Match over"));
    box.setText(msg);
    box.setStandardButtons(QMessageBox::Ok);
    box.button(QMessageBox::Ok)->setText(tr("New Match"));
    box.exec();
    newMatch();
}

void MainWindow::showStatistics() {
    const int matches = settings_.value(QStringLiteral("stats/matches"), 0).toInt();
    QString msg = tr("Matches played: %1").arg(matches);
    for (int p = 0; p < HeartsGame::PlayerCount; ++p) {
        const int wins =
            settings_.value(QStringLiteral("stats/wins/%1").arg(p), 0).toInt();
        msg += QStringLiteral("\n%1: %2").arg(seatName(p)).arg(wins);
    }
    QMessageBox::information(this, tr("Statistics"), msg);
}

void MainWindow::showRules() {
    QMessageBox::information(
        this, tr("Rules"),
        tr("Hearts is a trick-taking game for four players. Avoid winning tricks "
           "containing penalty cards: each heart is worth 1 point and the queen "
           "of spades is worth 13.\n\n"
           "Before play, pass three cards to another player (the direction rotates "
           "each deal). The two of clubs leads the first trick. You must follow "
           "the led suit. Hearts stay locked until someone plays one (hearts are "
           "'broken'), after which they may be led.\n\n"
           "The lowest total score after a deal reaches 100 wins the match. "
           "Taking all 26 points ('shooting the moon') scores 0 for you and 26 "
           "for everyone else."));
}

void MainWindow::showAbout() {
    QMessageBox::about(
        this, tr("About Hearts..."),
        tr("<h3>Hearts 3.1</h3>"
           "<p>A Hearts implementation in the style of the card game bundled with "
           "Windows 3.1, built with Qt 6.</p>"
           "<p>Engine, AI and rules are pure C++20; the table is drawn "
           "programmatically with nearest-neighbour scaling.</p>"));
}

void MainWindow::onZoomChosen() {
    saveSettings();
}

void MainWindow::onBackStyleChosen() {
    saveSettings();
}

void MainWindow::onLanguageChosen() {
    saveSettings();
}

}  // namespace ui