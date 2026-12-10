#include <QFileInfo>
#include <QObject>
#include <QQmlEngine>
#include <QtQuickTest/quicktest.h>

class PanelTestSetup : public QObject
{
    Q_OBJECT

public:
    PanelTestSetup() = default;

public slots:
    void qmlEngineAvailable(QQmlEngine* engine)
    {
        const QString panelsDir = QStringLiteral(ASTRO_PANELS_DIR);
        engine->addImportPath(panelsDir);
        const QString parentQmlDir = QFileInfo(panelsDir).absolutePath();
        if (!parentQmlDir.isEmpty())
        {
            engine->addImportPath(parentQmlDir);
        }
    }
};

QUICK_TEST_MAIN_WITH_SETUP(ConsolePanels, PanelTestSetup)

#include "tst_console_panels.moc"
