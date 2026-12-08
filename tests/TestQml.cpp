#include "BlockImageProvider.h"
#include "Engine.h"
#include "TestHelpers.h"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QFontDatabase>
#include <QQmlContext>
#include <QQmlEngine>
#include <QtQuickTest/quicktest.h>

using namespace KubeDrop;
using namespace KubeDrop::TestHelpers;
using namespace Qt::StringLiterals;

namespace {

void waitForState(const Engine &engine, Engine::State target, int timeoutMs = 1000)
{
    QElapsedTimer timer;
    timer.start();
    while (engine.state() != target && timer.elapsed() < timeoutMs) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 5);
    }
}

} // namespace

class QmlTestHelper : public QObject
{
    Q_OBJECT

public:
    explicit QmlTestHelper(QObject *parent = nullptr)
        : QObject(parent)
    {
    }

    Q_INVOKABLE KubeDrop::Engine *createFastEngine(int sprintTargetLines = 4,
                                                   int pulseChargeTarget = 2,
                                                   QObject *parent = nullptr)
    {
        Engine::Config config;
        config.lineClearDelayMs = 10;
        config.sprintTargetLines = sprintTargetLines;
        config.linesPerLevel = 4;
        config.pulseChargeTarget = pulseChargeTarget;
        return new Engine(config, parent);
    }

    Q_INVOKABLE void useConstantT(KubeDrop::Engine *engine)
    {
        if (engine != nullptr) {
            engine->setPieceGenerator(constantPiece(PieceType::T));
        }
    }

    Q_INVOKABLE void useConstantO(KubeDrop::Engine *engine)
    {
        if (engine != nullptr) {
            engine->setPieceGenerator(constantPiece(PieceType::O));
        }
    }

    Q_INVOKABLE int activePieceX(KubeDrop::Engine *engine) const
    {
        return (engine != nullptr) ? engine->activePiece().x : -1;
    }

    Q_INVOKABLE int activePieceY(KubeDrop::Engine *engine) const
    {
        return (engine != nullptr) ? engine->activePiece().y : -1;
    }

    Q_INVOKABLE int activePieceRotation(KubeDrop::Engine *engine) const
    {
        return (engine != nullptr) ? engine->activePiece().rotation : -1;
    }

    Q_INVOKABLE void clearDoubleWithO(KubeDrop::Engine *engine, bool waitUntilPlaying = true)
    {
        if (engine == nullptr) {
            return;
        }
        dropDoubleWithO(*engine);
        if (waitUntilPlaying) {
            waitForState(*engine, Engine::State::Playing);
        }
    }

    Q_INVOKABLE void driveToOver(KubeDrop::Engine *engine)
    {
        if (engine == nullptr) {
            return;
        }
        for (int i = 0; i < 60 && engine->state() != Engine::State::Over; ++i) {
            engine->hardDrop();
            if (engine->state() == Engine::State::LineClearing) {
                waitForState(*engine, Engine::State::Playing);
            }
        }
    }

    Q_INVOKABLE void setupPulseReadyBoard(KubeDrop::Engine *engine)
    {
        if (engine == nullptr) {
            return;
        }
        engine->setPieceGenerator(
            pieceQueueGenerator(makePulseCascadeSequence(1, 1, PieceType::T), PieceType::T));
        engine->start(Engine::Mode::Endless);
        clearDoubleWithO(engine, true);
        dropPulseShelfAndOverhang(*engine, 1, 1);
    }
};

class TestQmlSetup : public QObject
{
    Q_OBJECT

public slots:
    void applicationAvailable()
    {
        QFontDatabase::addApplicationFont(u":/assets/fonts/PressStart2P-Regular.ttf"_s);
        QFontDatabase::addApplicationFont(u":/assets/fonts/Silkscreen-Regular.ttf"_s);
        QFontDatabase::addApplicationFont(u":/assets/fonts/Silkscreen-Bold.ttf"_s);
    }

    void qmlEngineAvailable(QQmlEngine *engine)
    {
        engine->addImportPath(QStringLiteral(KUBEDROP_QML_IMPORT_DIR));
        engine->addImportPath(QStringLiteral(KUBEDROP_QML_MOCK_DIR));
        engine->addImageProvider(u"blocks"_s, new BlockImageProvider);
        engine->rootContext()->setContextProperty(u"testHelper"_s, &m_helper);
    }

private:
    QmlTestHelper m_helper;
};

QUICK_TEST_MAIN_WITH_SETUP(TestQml, TestQmlSetup)
#include "TestQml.moc"
