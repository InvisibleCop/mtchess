#include <QtWidgets>
#include <QtTest>
#include "chessboard.hpp"
#include "network_client.hpp"
#include "clickable_label.hpp"

class Tests: public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void testClickableLabel();
    void testClockSignal();
    void testBoardButton();
    void cleanupTestCase();

private:
    NetworkClient* client;
    Chessboard* board;
};

void Tests::initTestCase() {
    client = new NetworkClient();
    board = new Chessboard(client);
}

void Tests::testClickableLabel() {
    QSignalSpy click_spy(board, &Chessboard::tile_clicked);
    QList<ClickableLabel*> list = board -> findChildren<ClickableLabel*>();
    for (int _ = 0; _ < 64; ++_) {
        const ClickableLabel* label = list.at(_);
        QTest::mouseClick((QWidget*)label, Qt::MouseButton::LeftButton);
    }
    QCOMPARE(click_spy.count(), 64);
}

void Tests::testClockSignal() {
    QSignalSpy signal_spy(board, &Chessboard::signal_set_opponent_time);
    QCoreApplication::postEvent(board, new SetOpponentTimeEvent(200));
    QTest::qWait(100);
    QCOMPARE(signal_spy.count(), 1);
}

void Tests::testBoardButton() {
    auto* btn = board -> findChild<QPushButton*>();
    QTimer::singleShot(500, [this] () {
        auto* msg_box = board -> findChild<QMessageBox*>();
        QCOMPARE_NE(msg_box, nullptr);
        QList<QPushButton*> list = msg_box -> findChildren<QPushButton*>();
        QPushButton* cancel_button = list.at(3);
        QTest::mouseClick(cancel_button, Qt::MouseButton::LeftButton);
        QCOMPARE(msg_box -> clickedButton(), cancel_button);
    });
    QTest::mouseClick(btn, Qt::MouseButton::LeftButton);
}

void Tests::cleanupTestCase() {
    delete client;
}

QTEST_MAIN(Tests)
#include "test.moc"
