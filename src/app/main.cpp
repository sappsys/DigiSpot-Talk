#include <QtGlobal>
#ifdef Q_OS_ANDROID
#include <QGuiApplication>
#else
#include <QApplication>
#endif
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QFont>
#include <QFontDatabase>
#include <QIcon>
#include <QQmlContext>
#include "digispottalk.h"
#include "dmr.h"  // Ensure this is the correct include for your DMR class
#include <QSharedPointer>
#include "vuidupdater.h"  // Include the new header
#include "LogHandler.h"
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
// logcat and the console. Warnings and errors still go through. Set DIGISPOTTALK_VERBOSE_LOG=1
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
    if (!qEnvironmentVariableIsSet("DIGISPOTTALK_VERBOSE_LOG"))
        s_defaultMessageHandler = qInstallMessageHandler(releaseMessageHandler);
#endif
#ifdef Q_OS_ANDROID
    QGuiApplication app(argc, argv);
#else
    // QApplication so desktop settings export/restore can use native QFileDialog.
    QApplication app(argc, argv);
#endif
    QCoreApplication::setOrganizationName(QStringLiteral("M8NLR"));
    QCoreApplication::setOrganizationDomain(QStringLiteral("sappsys.github.io"));
    QCoreApplication::setApplicationName(QStringLiteral("DigiSpotTalk"));
#ifdef APP_VERSION
    QCoreApplication::setApplicationVersion(QStringLiteral(APP_VERSION));
#else
    QCoreApplication::setApplicationVersion(QStringLiteral("dev"));
#endif
    // Use Material styling for a modern dark UI (Fusion defaults to a light palette).
    // Outfit is the DigiSpot family typeface; other scripts fall back to the system fonts.
    for (const char *face : { "Regular", "Medium", "SemiBold", "Bold" })
        QFontDatabase::addApplicationFont(QStringLiteral(":/DigiSpotTalk/assets/fonts/Outfit-%1.ttf").arg(QLatin1String(face)));
    QFont uiFont = app.font();
    uiFont.setFamily(QStringLiteral("Outfit"));
    app.setFont(uiFont);
    QQuickStyle::setStyle("Material");
    // QRC icon (registered via `DigiSpotTalk.pro` resources.files)
    app.setWindowIcon(QIcon(":/DigiSpotTalk/assets/images/digispottalk.png"));

    // Register DigiSpotTalk type
    qmlRegisterType<DigiSpotTalk>("io.github.sappsys.digispottalk", 1, 0, "DigiSpotTalk");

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

    // QSO Replay engine. Declared before DigiSpotTalk so it outlives every Mode/AudioEngine that taps
    // into it (the capture ring itself is static storage, see QsoReplayCapture.h).
    QsoReplayEngine replayEngine;
    engine.rootContext()->setContextProperty("replayEngine", &replayEngine);

    // Create an instance of DigiSpotTalk
    DigiSpotTalk digiSpotTalkInstance;

    // Expose the DigiSpotTalk instance to QML as a context property
    engine.rootContext()->setContextProperty("digiSpotTalk", &digiSpotTalkInstance);

    // Hardware PTT buttons (headset media button, Bluetooth LE buttons, keyboard-type buttons).
    // Declared after DigiSpotTalk so it is torn down first and its native callbacks are gone
    // before the audio session and modes go away.
    PttButtonManager pttButtons;
    engine.rootContext()->setContextProperty("pttButtons", &pttButtons);

    // QSO Replay playback. Declared after DigiSpotTalk (torn down first) so the native player is
    // released before the audio session goes away.
    QsoReplayPlayer replayPlayer(&replayEngine);
    engine.rootContext()->setContextProperty("replayPlayer", &replayPlayer);

    // Expose instances to QML
    VUIDUpdater vuidUpdater;
    engine.rootContext()->setContextProperty("vuidUpdater", &vuidUpdater);

    DmrSmsManager smsManager(&digiSpotTalkInstance, &vuidUpdater);
    engine.rootContext()->setContextProperty("smsManager", &smsManager);

    LogHandler logHandler;
    engine.rootContext()->setContextProperty("logHandler", &logHandler);
    replayEngine.attachLogHandler(&logHandler);
    replayEngine.start();

#ifdef USE_FLITE
    engine.rootContext()->setContextProperty("USE_FLITE", QVariant(true));
#else
    engine.rootContext()->setContextProperty("USE_FLITE", QVariant(false));
#endif

    const QUrl url(QStringLiteral("qrc:/DigiSpotTalk/qml/Main.qml"));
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
