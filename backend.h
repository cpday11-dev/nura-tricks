#pragma once

#include <QObject>
#include <QProcess>
#include <QString>
#include <QStringList>
#include <QVariantList>

class TricksBackend : public QObject
{
    Q_OBJECT

    Q_PROPERTY(bool containerChinaMirror READ containerChinaMirror NOTIFY statusChanged)
    Q_PROPERTY(QString mirrorMode READ mirrorMode NOTIFY statusChanged)
    Q_PROPERTY(QString mirrorSummary READ mirrorSummary NOTIFY statusChanged)
    Q_PROPERTY(QString repositoriesPreview READ repositoriesPreview NOTIFY statusChanged)

    Q_PROPERTY(bool runtimeInstalled READ runtimeInstalled NOTIFY statusChanged)
    Q_PROPERTY(bool containerReady READ containerReady NOTIFY statusChanged)
    Q_PROPERTY(QString containerName READ containerName NOTIFY statusChanged)
    Q_PROPERTY(QString containerMirrorMode READ containerMirrorMode NOTIFY statusChanged)

    Q_PROPERTY(QVariantList apps READ apps NOTIFY statusChanged)
    Q_PROPERTY(int availableUpdateCount READ availableUpdateCount NOTIFY statusChanged)

    Q_PROPERTY(bool busy READ busy NOTIFY taskStateChanged)
    Q_PROPERTY(bool checkingUpdates READ checkingUpdates NOTIFY checkingUpdatesChanged)
    Q_PROPERTY(QString activeAppId READ activeAppId NOTIFY taskStateChanged)
    Q_PROPERTY(QString taskTitle READ taskTitle NOTIFY taskStateChanged)
    Q_PROPERTY(QString taskStep READ taskStep NOTIFY taskStateChanged)
    Q_PROPERTY(double taskProgress READ taskProgress NOTIFY taskStateChanged)
    Q_PROPERTY(QString taskLog READ taskLog NOTIFY taskLogChanged)

    Q_PROPERTY(QString bannerMessage READ bannerMessage NOTIFY bannerChanged)
    Q_PROPERTY(QString bannerType READ bannerType NOTIFY bannerChanged)

    Q_PROPERTY(bool chineseUi READ chineseUi WRITE setChineseUi NOTIFY languageChanged)

public:
    explicit TricksBackend(QObject *parent = nullptr);
    ~TricksBackend() override;

    bool containerChinaMirror() const { return m_mirrorMode == QStringLiteral("tuna"); }
    QString mirrorMode() const { return m_mirrorMode; }
    QString mirrorSummary() const { return m_mirrorSummary; }
    QString repositoriesPreview() const { return m_repositoriesPreview; }

    bool runtimeInstalled() const { return m_runtimeInstalled; }
    bool containerReady() const { return m_containerReady; }
    QString containerName() const { return m_containerName; }
    QString containerMirrorMode() const { return m_containerMirrorMode; }

    QVariantList apps() const { return m_apps; }
    int availableUpdateCount() const { return m_availableUpdateCount; }

    bool busy() const { return m_busy; }
    bool checkingUpdates() const { return m_checkingUpdates; }
    QString activeAppId() const { return m_activeAppId; }
    QString taskTitle() const { return m_taskTitle; }
    QString taskStep() const { return m_taskStep; }
    double taskProgress() const { return m_taskProgress; }
    QString taskLog() const { return m_taskLog; }

    QString bannerMessage() const { return m_bannerMessage; }
    QString bannerType() const { return m_bannerType; }

    bool chineseUi() const { return m_chineseUi; }
    void setChineseUi(bool zh);

    Q_INVOKABLE void refreshStatus();
    Q_INVOKABLE void checkUpdates();
    Q_INVOKABLE void setContainerChinaMirror(bool enable);
    Q_INVOKABLE void installApp(const QString &appId);
    Q_INVOKABLE void upgradeApp(const QString &appId);
    Q_INVOKABLE void upgradeAllApps();
    Q_INVOKABLE void uninstallApp(const QString &appId);
    Q_INVOKABLE void launchApp(const QString &appId);
    Q_INVOKABLE void cancelActiveTask();
    Q_INVOKABLE void dismissBanner();
    Q_INVOKABLE void copyLogToClipboard();

signals:
    void statusChanged();
    void taskStateChanged();
    void checkingUpdatesChanged();
    void taskLogChanged();
    void bannerChanged();
    void languageChanged();

private:
    struct CommandStep {
        QString program;
        QStringList arguments;
        QString stepLabel;
        bool allowFailure = false;
    };

    void startPipeline(const QString &activeId,
                       const QString &title,
                       const QList<CommandStep> &steps,
                       const QString &successBanner,
                       const QString &failureBanner);
    void runNextStep();
    void handleTaskOutput(const QByteArray &data);
    void appendLogLine(const QString &line);
    void finishPipeline(bool ok, const QString &message);
    void applyStatusJson(const QByteArray &jsonData, bool preserveLatestVersions);
    void setBanner(const QString &message, const QString &type);
    QString currentUsername() const;
    QString appDisplayName(const QString &appId) const;
    QString managerPath() const;
    QString rootHelperPath() const;
    QString trText(const QString &zh, const QString &en) const;
    void loadLanguagePreference();
    void saveLanguagePreference() const;
    void saveLastTaskLog() const;

    QString m_mirrorMode = QStringLiteral("tuna");
    QString m_mirrorSummary;
    QString m_repositoriesPreview;

    bool m_runtimeInstalled = false;
    bool m_containerReady = false;
    QString m_containerName = QStringLiteral("nura-ai");
    QString m_containerMirrorMode;

    QVariantList m_apps;
    int m_availableUpdateCount = 0;

    bool m_busy = false;
    bool m_checkingUpdates = false;
    bool m_cancelled = false;
    QString m_activeAppId;
    QString m_taskTitle;
    QString m_taskStep;
    double m_taskProgress = -1.0;
    QString m_taskLog;
    QString m_outputRemainder;

    QString m_bannerMessage;
    QString m_bannerType;

    bool m_chineseUi = true;

    QProcess *m_taskProcess = nullptr;
    QProcess *m_statusProcess = nullptr;
    QProcess *m_updateCheckProcess = nullptr;

    QList<CommandStep> m_pendingSteps;
    QString m_successBanner;
    QString m_failureBanner;
};
