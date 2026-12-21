#include <QtGlobal>
#if defined(Q_OS_ANDROID) || defined(Q_OS_IOS)
#include <QGuiApplication>
#else
#include <QApplication>
#endif
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QIcon>
#include <QQmlContext>
#include "droidstar.h"
#include "dmr.h"  // Ensure this is the correct include for your DMR class
#include <QSharedPointer>
#include "vuidupdater.h"  // Include the new header
#include "LogHandler.h"
#include "AudioSessionManager.h"
#include "LiveActivityQtBridge.h"
#include "TranscriptionEngine.h"
#include "NetReminderManager.h"
#include "DmrSmsManager.h"
#include "pttbuttonmanager.h"
#include "QsoReplayEngine.h"
#include "QsoReplayPlayer.h"
#include <memory>

namespace {

#ifndef QT_DEBUG
QtMessageHandler s_defaultMessageHandler = nullptr;

// Release builds: qDebug()/qInfo() chatter (packet dumps, host names, lookups) stays out of
// logcat and the console. Warnings and errors still go through. Set DROIDSTAR_VERBOSE_LOG=1
// to get the full output back when chasing a problem.
void releaseMessageHandler(QtMsgType type, const QMessageLogContext &context, const QString &message)
{
    if (type == QtDebugMsg || type == QtInfoMsg)
        return;
    if (s_defaultMessageHandler)
        s_defaultMessageHandler(type, context, message);
}
#endif

} // namespace

int main(int argc, char *argv[])
{
#ifndef QT_DEBUG
    if (!qEnvironmentVariableIsSet("DROIDSTAR_VERBOSE_LOG"))
        s_defaultMessageHandler = qInstallMessageHandler(releaseMessageHandler);
#endif
#if defined(Q_OS_ANDROID) || defined(Q_OS_IOS)
    QGuiApplication app(argc, argv);
#else
    // QApplication so desktop settings export/restore can use native QFileDialog.
    QApplication app(argc, argv);
#endif
    QCoreApplication::setOrganizationName(QStringLiteral("dudetronics"));
    QCoreApplication::setOrganizationDomain(QStringLiteral("dudetronics.org"));
    QCoreApplication::setApplicationName(QStringLiteral("droidstar"));
#ifdef APP_VERSION
    QCoreApplication::setApplicationVersion(QStringLiteral(APP_VERSION));
#else
    QCoreApplication::setApplicationVersion(QStringLiteral("0.45.07"));
#endif
    // Use Material styling for a modern dark UI (Fusion defaults to a light palette).
    QQuickStyle::setStyle("Material");
    // QRC icon (registered via `DroidStar.pro` resources.files)
#if defined(Q_OS_ANDROID) || defined(Q_OS_WIN)
    app.setWindowIcon(QIcon(":/DroidStar/images/droidstar_android.png"));
#else
    app.setWindowIcon(QIcon(":/DroidStar/images/droidstar.png"));
#endif

    // Register DroidStar type
    qmlRegisterType<DroidStar>("org.dudetronics.droidstar", 1, 0, "DroidStar");

    // Heap-owned and reset explicitly before main() returns: the QML scene must go before the
    // C++ objects below that it uses as context properties, or bindings and handlers can run
    // against destroyed objects during shutdown.
    auto engineOwner = std::make_unique<QQmlApplicationEngine>();
    QQmlApplicationEngine &engine = *engineOwner;

    // Local RX transcription engine & Ham Net Reminder manager
    TranscriptionEngine transcriptionEngine;
    engine.rootContext()->setContextProperty("transcriptionEngine", &transcriptionEngine);

    NetReminderManager netReminderManager;
    engine.rootContext()->setContextProperty("netReminderManager", &netReminderManager);

    // QSO Replay engine. Declared before DroidStar so it outlives every Mode/AudioEngine that taps
    // into it (the capture ring itself is static storage, see QsoReplayCapture.h).
    QsoReplayEngine replayEngine;
    engine.rootContext()->setContextProperty("replayEngine", &replayEngine);

    // Create an instance of DroidStar
    DroidStar droidStarInstance;

    // Expose the DroidStar instance to QML as a context property
    engine.rootContext()->setContextProperty("droidStar", &droidStarInstance);

    // Hardware PTT buttons (headset media button, Bluetooth LE buttons, keyboard-type buttons).
    // Declared after DroidStar so it is torn down first and its native callbacks are gone
    // before the audio session and modes go away.
    PttButtonManager pttButtons;
    engine.rootContext()->setContextProperty("pttButtons", &pttButtons);

    // QSO Replay playback. Declared after DroidStar (torn down first) so the native player is
    // released before the audio session goes away.
    QsoReplayPlayer replayPlayer(&replayEngine);
    engine.rootContext()->setContextProperty("replayPlayer", &replayPlayer);

    // Expose instances to QML
    VUIDUpdater vuidUpdater;
    engine.rootContext()->setContextProperty("vuidUpdater", &vuidUpdater);

    DmrSmsManager smsManager(&droidStarInstance, &vuidUpdater);
    engine.rootContext()->setContextProperty("smsManager", &smsManager);

    LogHandler logHandler;
    engine.rootContext()->setContextProperty("logHandler", &logHandler);
    replayEngine.attachLogHandler(&logHandler);
    replayEngine.start();

    // iOS Dynamic Island / Live Activity bridge (no-op on non-iOS)
    LiveActivityQtBridge liveActivity;
    engine.rootContext()->setContextProperty("liveActivity", &liveActivity);

#ifdef USE_FLITE
    engine.rootContext()->setContextProperty("USE_FLITE", QVariant(true));
#else
    engine.rootContext()->setContextProperty("USE_FLITE", QVariant(false));
#endif

    const QUrl url(QStringLiteral("qrc:/DroidStar/main.qml"));
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreated,
                     &app, [url](QObject *obj, const QUrl &objUrl) {
                         if (!obj && url == objUrl)
                             QCoreApplication::exit(-1);
                     }, Qt::QueuedConnection);
    engine.load(url);

    const int rc = app.exec();
    engineOwner.reset();
    return rc;
}
