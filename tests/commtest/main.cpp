#include "net/devicelink.h"
#include "net/doorsimulator.h"
#include "net/protocol.h"

#include <QCoreApplication>
#include <QEventLoop>
#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QTcpServer>
#include <QTcpSocket>
#include <QThread>
#include <QTimer>
#include <cstdio>
#include <functional>

static int g_fail = 0;
static void check(bool cond, const char *name)
{
    std::fprintf(stdout, "%s  %s\n", cond ? "PASS" : "FAIL", name);
    if (!cond) {
        ++g_fail;
    }
}

static bool waitFor(const std::function<bool()> &cond, int timeoutMs)
{
    if (cond()) {
        return true;
    }
    QEventLoop loop;
    QTimer timeoutTimer;
    timeoutTimer.setSingleShot(true);
    QObject::connect(&timeoutTimer, &QTimer::timeout, &loop, &QEventLoop::quit);
    QTimer poll;
    poll.setInterval(20);
    QObject::connect(&poll, &QTimer::timeout, &loop, [&]() {
        if (cond()) {
            loop.quit();
        }
    });
    timeoutTimer.start(timeoutMs);
    poll.start();
    loop.exec();
    return cond();
}

static void sleepMs(int ms)
{
    QEventLoop loop;
    QTimer::singleShot(ms, &loop, &QEventLoop::quit);
    loop.exec();
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    qRegisterMetaType<ProtocolMessage>("ProtocolMessage");

    // ================= T3: 协议编解码与非法字段拒绝 =================
    {
        ProtocolMessage msg;
        QString err;
        bool ok = Protocol::decode(QByteArray("{\"msg_type\":\"heartbeat\",\"timestamp\":1,\"seq\":1}"), &msg, &err);
        check(!ok, "T3.1 missing device_id rejected");

        ok = Protocol::decode(QByteArray("{\"device_id\":\"door-01\",\"msg_type\":\"hack_me\",\"timestamp\":1,\"seq\":1}"), &msg, &err);
        check(!ok, "T3.2 unknown msg_type rejected");

        ok = Protocol::decode(QByteArray("not json at all"), &msg, &err);
        check(!ok, "T3.3 malformed json rejected");

        ok = Protocol::decode(QByteArray("{\"device_id\":\"door-01\",\"msg_type\":\"heartbeat\",\"timestamp\":1,\"seq\":1.5}"), &msg, &err);
        check(!ok, "T3.4 non-integer seq rejected");

        ok = Protocol::decode(QByteArray("{\"device_id\":\"door-01\",\"msg_type\":\"heartbeat\",\"timestamp\":\"abc\",\"seq\":1}"), &msg, &err);
        check(!ok, "T3.5 non-numeric timestamp rejected");

        ProtocolMessage m = Protocol::makeMessage(QStringLiteral("open_door"), 42, QJsonObject{{QStringLiteral("k"), 1}});
        const QByteArray frame = Protocol::encode(m);
        check(frame.endsWith('\n'), "T3.6 encode appends newline");
        ok = Protocol::decode(frame, &msg, &err);
        check(ok && msg.seq == 42 && msg.msgType == QStringLiteral("open_door") && msg.payload.value("k").toInt() == 1,
              "T3.7 roundtrip encode/decode ok");

        ok = Protocol::decode(QByteArray("{\"device_id\":\"door-01\",\"msg_type\":\"heartbeat\",\"timestamp\":1,\"seq\":1,\"payload\":123}"), &msg, &err);
        check(!ok, "T3.8 non-object payload rejected");
    }

    // ================= 启动模拟器线程与通信线程 =================
    QThread simThread;
    DoorSimulator *sim = new DoorSimulator;
    sim->moveToThread(&simThread);
    QObject::connect(&simThread, &QThread::finished, sim, &QObject::deleteLater);
    simThread.start();

    QThread linkThread;
    DeviceLink *link = new DeviceLink;
    link->moveToThread(&linkThread);
    QObject::connect(&linkThread, &QThread::finished, link, &QObject::deleteLater);
    linkThread.start();

    auto onLink = [link](const std::function<void()> &fn) {
        QMetaObject::invokeMethod(link, fn, Qt::QueuedConnection);
    };
    auto onSim = [sim](const std::function<void()> &fn) {
        QMetaObject::invokeMethod(sim, fn, Qt::QueuedConnection);
    };

    // 事件记录
    bool connected = false;
    bool online = false;
    int connectCount = 0;
    QList<int> ackCodes;
    QList<QString> ackMsgs;
    QList<QString> failReasons;
    QHash<quint32, int> sentCount;
    QList<QString> deviceMsgTypes;
    QList<QString> doorStates;
    int duplicateCount = 0;
    int invalidFrameCount = 0;
    int heartbeatTimeouts = 0;

    QObject::connect(link, &DeviceLink::connectedChanged, &app, [&](bool c) {
        connected = c;
        if (c) {
            ++connectCount;
        }
    });
    QObject::connect(link, &DeviceLink::deviceOnlineChanged, &app, [&](bool o) { online = o; });
    QObject::connect(link, &DeviceLink::frameSent, &app, [&](const QString &json) {
        ProtocolMessage m;
        if (Protocol::decode(json.toUtf8(), &m, nullptr)) {
            sentCount[m.seq] += 1;
        }
    });
    QObject::connect(link, &DeviceLink::commandAcked, &app, [&](quint32, int code, const QString &msg) {
        ackCodes.append(code);
        ackMsgs.append(msg);
    });
    QObject::connect(link, &DeviceLink::commandFailed, &app, [&](quint32, const QString &reason) {
        failReasons.append(reason);
    });
    QObject::connect(link, &DeviceLink::messageReceived, &app, [&](const ProtocolMessage &m) {
        deviceMsgTypes.append(m.msgType);
        if (m.msgType == QLatin1String("door_state")) {
            doorStates.append(m.payload.value("state").toString());
        }
    });
    QObject::connect(link, &DeviceLink::duplicateIgnored, &app, [&](quint32, const QString &) { ++duplicateCount; });
    QObject::connect(link, &DeviceLink::invalidFrameReceived, &app, [&](const QString &, const QString &) { ++invalidFrameCount; });
    QObject::connect(link, &DeviceLink::heartbeatTimeout, &app, [&]() { ++heartbeatTimeouts; });

    onSim([sim]() { sim->start(9100); });
    sleepMs(200);
    onLink([link]() { link->connectToDevice(QStringLiteral("127.0.0.1"), 9100); });

    // ================= T1: 连接 + hello/heartbeat 上线 =================
    check(waitFor([&]() { return online; }, 4000), "T1.1 device online after connect (hello received)");
    check(connectCount >= 1, "T1.2 connected signal emitted");
    check(waitFor([&]() { return deviceMsgTypes.count(QStringLiteral("hello")) >= 1; }, 1000), "T1.3 hello message received");

    // ================= T2: open_door 正常 ACK + door_state =================
    onLink([link]() { link->sendCommand(QStringLiteral("open_door")); });
    check(waitFor([&]() { return ackCodes.size() >= 1; }, 2000), "T2.1 open_door acked");
    check(ackCodes.value(0) == 0 && ackMsgs.value(0) == QStringLiteral("门已开启"), "T2.2 ack code=0 msg=门已开启");
    check(waitFor([&]() { return doorStates.size() >= 2; }, 3000), "T2.3 door_state open then closed received");
    check(doorStates.value(0) == QStringLiteral("open") && doorStates.value(1) == QStringLiteral("closed"),
          "T2.4 door_state sequence open->closed");

    // ================= T4: 命令超时重试 2 次后失败 =================
    onLink([link]() { link->setCommandTimeoutMs(300); });
    onSim([sim]() { sim->setDropNextCommands(10); });
    sleepMs(50);
    ackCodes.clear();
    ackMsgs.clear();
    failReasons.clear();
    sentCount.clear();
    onLink([link]() { link->sendCommand(QStringLiteral("query_status")); });
    check(waitFor([&]() { return failReasons.size() >= 1; }, 2500), "T4.1 command failed after retries");
    check(failReasons.value(0).contains(QStringLiteral("重试 2 次")), "T4.2 failure reason mentions 2 retries");
    check(sentCount.size() == 1 && sentCount.values().value(0) == 3, "T4.3 same seq sent 1+2=3 times");

    // ================= T5: 丢 1 次后重试成功 =================
    onSim([sim]() { sim->setDropNextCommands(1); });
    sleepMs(50);
    ackCodes.clear();
    ackMsgs.clear();
    failReasons.clear();
    sentCount.clear();
    onLink([link]() { link->sendCommand(QStringLiteral("query_status")); });
    check(waitFor([&]() { return ackCodes.size() >= 1; }, 1500), "T5.1 retry succeeds after one drop");
    check(ackCodes.value(0) == 0, "T5.2 retried command ack code=0");
    check(sentCount.values().value(0) == 2, "T5.3 first attempt dropped, second succeeded (2 sends)");

    // ================= T5b: 延迟应答正常返回 =================
    ackCodes.clear();
    sentCount.clear();
    onSim([sim]() { sim->setResponseDelayMs(450); });
    onLink([link]() { link->setCommandTimeoutMs(2000); });
    sleepMs(50);
    onLink([link]() { link->sendCommand(QStringLiteral("query_status")); });
    check(waitFor([&]() { return ackCodes.size() >= 1; }, 2000), "T5b.1 delayed response acked");
    onSim([sim]() { sim->setResponseDelayMs(0); });
    sleepMs(50);

    // ================= T6: 假服务器验证非法报文拒绝 / 重复 seq 去重 / 未知 ACK =================
    {
        QTcpServer fakeServer;
        check(fakeServer.listen(QHostAddress::LocalHost, 9200), "T6.0 fake server listening");
        QObject::connect(&fakeServer, &QTcpServer::newConnection, &app, [&]() {
            QTcpSocket *s = fakeServer.nextPendingConnection();
            QObject::connect(s, &QTcpSocket::disconnected, s, &QObject::deleteLater);
            QTimer::singleShot(100, s, [s]() {
                s->write("{\"device_id\":\"door-01\",\"msg_type\":\"heartbeat\"}\n");
                s->write("oops not json\n");
                ProtocolMessage hb = Protocol::makeMessage(QStringLiteral("heartbeat"), 7,
                                                           QJsonObject{{QStringLiteral("online"), true}});
                s->write(Protocol::encode(hb));
                s->write(Protocol::encode(hb));
                s->write(Protocol::encode(Protocol::makeAck(9999, 0, QStringLiteral("late"))));
                s->flush();
            });
        });

        const int dupBefore = duplicateCount;
        const int invalidBefore = invalidFrameCount;
        const int hbBefore = deviceMsgTypes.count(QStringLiteral("heartbeat"));

        onLink([link]() { link->connectToDevice(QStringLiteral("127.0.0.1"), 9200); });
        check(waitFor([&]() { return invalidFrameCount - invalidBefore >= 2; }, 3000),
              "T6.1 two invalid frames rejected by DeviceLink");
        check(waitFor([&]() { return duplicateCount - dupBefore >= 2; }, 3000),
              "T6.2 duplicate device seq and unknown ack ignored");
        check(deviceMsgTypes.count(QStringLiteral("heartbeat")) == hbBefore + 1,
              "T6.3 duplicate heartbeat not delivered twice");
        onLink([link]() { link->disconnectFromDevice(); });
        sleepMs(200);

        onLink([link]() { link->connectToDevice(QStringLiteral("127.0.0.1"), 9100); });
        check(waitFor([&]() { return online; }, 4000), "T6.4 reconnected to simulator");
        fakeServer.close();
    }

    // ================= T7: 设备离线与自动重连恢复 =================
    {
        onSim([sim]() { sim->setOffline(true); });
        check(waitFor([&]() { return !online && !connected; }, 3000), "T7.1 device offline detected on disconnect");
        sleepMs(500);
        onSim([sim]() { sim->setOffline(false); });
        check(waitFor([&]() { return online; }, 6000), "T7.2 auto reconnect and online after recovery");
    }

    // ================= T8: 心跳看门狗超时判离线 =================
    {
        onLink([link]() { link->setHeartbeatTimeoutMs(1200); });
        onSim([sim]() { sim->setHeartbeatIntervalMs(10000); });
        sleepMs(50);
        const int timeoutsBefore = heartbeatTimeouts;
        check(waitFor([&]() { return !online && heartbeatTimeouts > timeoutsBefore; }, 3000),
              "T8.1 heartbeat watchdog marks device offline");
        onSim([sim]() { sim->setHeartbeatIntervalMs(500); });
        check(waitFor([&]() { return online; }, 3000), "T8.2 online again after heartbeat resumes");
    }

    // 清理
    onLink([link]() { link->disconnectFromDevice(); });
    onSim([sim]() { sim->stop(); });
    sleepMs(200);
    linkThread.quit();
    linkThread.wait(2000);
    simThread.quit();
    simThread.wait(2000);

    std::fprintf(stdout, "\n==== %s (%d failed) ====\n", g_fail == 0 ? "ALL PASS" : "SOME FAILED", g_fail);
    return g_fail == 0 ? 0 : 1;
}
