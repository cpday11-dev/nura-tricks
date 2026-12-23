#include "backend.h"

#include <QClipboard>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>
#include <QStandardPaths>
#include <QTimer>
#include <QVariantMap>

#include <pwd.h>
#include <unistd.h>

namespace {
constexpr int kMaxLogChars = 64000;
}

TricksBackend::TricksBackend(QObject *parent)
    : QObject(parent)
{
    loadLanguagePreference();
    QTimer::singleShot(0, this, &TricksBackend::refreshStatus);
}

TricksBackend::~TricksBackend()
{
    if (m_taskProcess && m_taskProcess->state() != QProcess::NotRunning) {
        m_taskProcess->terminate();
        if (!m_taskProcess->waitForFinished(1500)) {
            m_taskProcess->kill();
        }
    }
    if (m_statusProcess && m_statusProcess->state() != QProcess::NotRunning) {
        m_statusProcess->kill();
        m_statusProcess->waitForFinished(500);
    }
    if (m_updateCheckProcess && m_updateCheckProcess->state() != QProcess::NotRunning) {
        m_updateCheckProcess->kill();
        m_updateCheckProcess->waitForFinished(500);
    }
}

void TricksBackend::setChineseUi(bool zh)
{
    if (m_chineseUi == zh) {
        return;
    }
    m_chineseUi = zh;
    saveLanguagePreference();
    emit languageChanged();
    emit statusChanged();
}

void TricksBackend::loadLanguagePreference()
{
    QSettings settings(QStringLiteral("nura"), QStringLiteral("nura-tricks"));
    if (settings.contains(QStringLiteral("ui/chinese"))) {
        m_chineseUi = settings.value(QStringLiteral("ui/chinese"), true).toBool();
    } else {
        const QString lang = qEnvironmentVariable("LANG").toLower();
        m_chineseUi = lang.isEmpty() || lang.startsWith(QStringLiteral("zh"));
    }
}

void TricksBackend::saveLanguagePreference() const
{
    QSettings settings(QStringLiteral("nura"), QStringLiteral("nura-tricks"));
    settings.setValue(QStringLiteral("ui/chinese"), m_chineseUi);
}

QString TricksBackend::trText(const QString &zh, const QString &en) const
{
    return m_chineseUi ? zh : en;
}

QString TricksBackend::managerPath() const
{
    const QString envOverride = qEnvironmentVariable("NURA_TRICKS_MANAGER");
    if (!envOverride.isEmpty() && QFile::exists(envOverride)) {
        return envOverride;
    }
    return QStringLiteral("/usr/libexec/nura-tricks/ai-manager.py");
}

QString TricksBackend::rootHelperPath() const
{
    const QString envOverride = qEnvironmentVariable("NURA_TRICKS_ROOT_HELPER");
    if (!envOverride.isEmpty() && QFile::exists(envOverride)) {
        return envOverride;
    }
    return QStringLiteral("/usr/libexec/nura-tricks/root-helper");
}

QString TricksBackend::currentUsername() const
{
    if (struct passwd *pw = getpwuid(geteuid())) {
        if (pw->pw_name && pw->pw_name[0] != '\0') {
            return QString::fromLocal8Bit(pw->pw_name);
        }
    }
    const QString user = qEnvironmentVariable("USER");
    return user.isEmpty() ? QStringLiteral("user") : user;
}

QString TricksBackend::appDisplayName(const QString &appId) const
{
    for (const QVariant &item : m_apps) {
        const QVariantMap map = item.toMap();
        if (map.value(QStringLiteral("id")).toString() == appId) {
            return m_chineseUi
                ? map.value(QStringLiteral("nameZh")).toString()
                : map.value(QStringLiteral("name")).toString();
        }
    }
    return appId;
}

void TricksBackend::refreshStatus()
{
    if (m_statusProcess && m_statusProcess->state() != QProcess::NotRunning) {
        return;
    }
    if (m_statusProcess) {
        m_statusProcess->deleteLater();
        m_statusProcess = nullptr;
    }

    m_statusProcess = new QProcess(this);
    m_statusProcess->setProcessChannelMode(QProcess::SeparateChannels);

    connect(m_statusProcess,
            qOverload<int, QProcess::ExitStatus>(&QProcess::finished),
            this,
            [this](int exitCode, QProcess::ExitStatus status) {
                if (!m_statusProcess) {
                    return;
                }
                const QByteArray out = m_statusProcess->readAllStandardOutput();
                const QByteArray err = m_statusProcess->readAllStandardError();
                m_statusProcess->deleteLater();
                m_statusProcess = nullptr;

                if (status == QProcess::NormalExit && exitCode == 0 && !out.trimmed().isEmpty()) {
                    applyStatusJson(out, true);
                } else if (!err.trimmed().isEmpty()) {
                    setBanner(QString::fromUtf8(err.trimmed()), QStringLiteral("negative"));
                }
            });

    m_statusProcess->start(QStringLiteral("python3"),
                           QStringList{managerPath(), QStringLiteral("status")});
}

void TricksBackend::checkUpdates()
{
    if (m_checkingUpdates || m_busy) {
        return;
    }
    if (m_updateCheckProcess) {
        m_updateCheckProcess->deleteLater();
        m_updateCheckProcess = nullptr;
    }

    m_checkingUpdates = true;
    emit checkingUpdatesChanged();

    m_updateCheckProcess = new QProcess(this);
    m_updateCheckProcess->setProcessChannelMode(QProcess::SeparateChannels);

    connect(m_updateCheckProcess,
            qOverload<int, QProcess::ExitStatus>(&QProcess::finished),
            this,
            [this](int exitCode, QProcess::ExitStatus status) {
                if (!m_updateCheckProcess) {
                    return;
                }
                const QByteArray out = m_updateCheckProcess->readAllStandardOutput();
                const QByteArray err = m_updateCheckProcess->readAllStandardError();
                m_updateCheckProcess->deleteLater();
                m_updateCheckProcess = nullptr;

                m_checkingUpdates = false;
                emit checkingUpdatesChanged();

                if (status == QProcess::NormalExit && exitCode == 0 && !out.trimmed().isEmpty()) {
                    applyStatusJson(out, false);
                    if (m_availableUpdateCount > 0) {
                        setBanner(
                            trText(QStringLiteral("有 %1 个软件可以更新。")
                                       .arg(m_availableUpdateCount),
                                   QStringLiteral("%1 app update(s) available.")
                                       .arg(m_availableUpdateCount)),
                            QStringLiteral("information"));
                    } else {
                        setBanner(
                            trText(QStringLiteral("已安装的软件都是最新版。"),
                                   QStringLiteral("All installed apps are up to date.")),
                            QStringLiteral("positive"));
                    }
                } else {
                    const QString detail = QString::fromUtf8(err.trimmed());
                    setBanner(
                        trText(QStringLiteral("检查更新失败，请检查网络。") + (detail.isEmpty() ? QString() : QStringLiteral(" ") + detail),
                               QStringLiteral("Could not check for updates. Check your network.") + (detail.isEmpty() ? QString() : QStringLiteral(" ") + detail)),
                        QStringLiteral("negative"));
                }
            });

    m_updateCheckProcess->start(QStringLiteral("python3"),
                                QStringList{managerPath(), QStringLiteral("check-updates")});
}

void TricksBackend::applyStatusJson(const QByteArray &jsonData, bool preserveLatestVersions)
{
    QJsonParseError err;
    const QJsonDocument doc = QJsonDocument::fromJson(jsonData, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        return;
    }

    QHash<QString, QVariantMap> prevMap;
    if (preserveLatestVersions) {
        for (const QVariant &v : m_apps) {
            const QVariantMap m = v.toMap();
            prevMap.insert(m.value(QStringLiteral("id")).toString(), m);
        }
    }

    const QJsonObject root = doc.object();
    const QJsonObject mirror = root.value(QStringLiteral("mirror")).toObject();
    m_mirrorMode = mirror.value(QStringLiteral("mode")).toString(QStringLiteral("tuna"));
    m_mirrorSummary = mirror.value(QStringLiteral("summary")).toString();
    m_repositoriesPreview = mirror.value(QStringLiteral("repositories_text")).toString();

    const QJsonObject runtime = root.value(QStringLiteral("runtime")).toObject();
    m_runtimeInstalled = runtime.value(QStringLiteral("ready")).toBool(false);
    m_containerReady = runtime.value(QStringLiteral("container_ready")).toBool(false);
    m_containerName = runtime.value(QStringLiteral("container_name")).toString(QStringLiteral("nura-ai"));
    m_containerMirrorMode = runtime.value(QStringLiteral("container_mirror")).toString();

    QVariantList parsedApps;
    int updateCount = 0;
    const QJsonArray arr = root.value(QStringLiteral("apps")).toArray();
    for (const QJsonValue &val : arr) {
        if (!val.isObject()) {
            continue;
        }
        const QJsonObject obj = val.toObject();
        const QString id = obj.value(QStringLiteral("id")).toString();
        QVariantMap appMap;
        appMap.insert(QStringLiteral("id"), id);
        appMap.insert(QStringLiteral("name"), obj.value(QStringLiteral("name")).toString());
        appMap.insert(QStringLiteral("nameZh"), obj.value(QStringLiteral("name_zh")).toString());
        appMap.insert(QStringLiteral("subtitle"), obj.value(QStringLiteral("subtitle")).toString());
        appMap.insert(QStringLiteral("subtitleZh"), obj.value(QStringLiteral("subtitle_zh")).toString());
        appMap.insert(QStringLiteral("description"), obj.value(QStringLiteral("description")).toString());
        appMap.insert(QStringLiteral("descriptionZh"), obj.value(QStringLiteral("description_zh")).toString());
        appMap.insert(QStringLiteral("iconResource"), obj.value(QStringLiteral("icon_resource")).toString());
        appMap.insert(QStringLiteral("updateMethod"), obj.value(QStringLiteral("update_method")).toString());
        appMap.insert(QStringLiteral("updateMethodZh"), obj.value(QStringLiteral("update_method_zh")).toString());
        appMap.insert(QStringLiteral("homepage"), obj.value(QStringLiteral("homepage")).toString());

        const bool installed = obj.value(QStringLiteral("installed")).toBool(false);
        const QString installedVer = obj.value(QStringLiteral("installed_version")).toString();
        QString latestVer = obj.value(QStringLiteral("latest_version")).toString();
        bool updateAvail = obj.value(QStringLiteral("update_available")).toBool(false);

        if (preserveLatestVersions && latestVer.isEmpty() && prevMap.contains(id)) {
            const QVariantMap prev = prevMap.value(id);
            latestVer = prev.value(QStringLiteral("latestVersion")).toString();
            if (installed && !installedVer.isEmpty() && !latestVer.isEmpty()) {
                updateAvail = prev.value(QStringLiteral("updateAvailable")).toBool()
                    && (installedVer != latestVer);
            } else {
                updateAvail = false;
            }
        }

        appMap.insert(QStringLiteral("installed"), installed);
        appMap.insert(QStringLiteral("installedVersion"), installedVer);
        appMap.insert(QStringLiteral("latestVersion"), latestVer);
        appMap.insert(QStringLiteral("updateAvailable"), updateAvail);
        appMap.insert(QStringLiteral("canLaunch"), obj.value(QStringLiteral("can_launch")).toBool(installed));

        if (installed && updateAvail) {
            ++updateCount;
        }
        parsedApps.append(appMap);
    }

    m_apps = parsedApps;
    m_availableUpdateCount = updateCount;
    emit statusChanged();
}

void TricksBackend::setContainerChinaMirror(bool enable)
{
    if (m_busy) {
        return;
    }
    const QString target = enable ? QStringLiteral("tuna") : QStringLiteral("official");

    QList<CommandStep> steps;
    steps.append(CommandStep{
        QStringLiteral("python3"),
        QStringList{managerPath(), QStringLiteral("set-container-mirror"), target},
        enable
            ? trText(QStringLiteral("正在为容器开启清华大学国内源…"),
                     QStringLiteral("Enabling Tsinghua China mirror for container..."))
            : trText(QStringLiteral("正在恢复容器默认官方源…"),
                     QStringLiteral("Restoring official Ubuntu mirror for container...")),
        false
    });

    startPipeline(
        QStringLiteral("mirror"),
        enable
            ? trText(QStringLiteral("开启容器国内源"), QStringLiteral("Enable Container China Mirror"))
            : trText(QStringLiteral("切换容器官方源"), QStringLiteral("Use Official Container Mirror")),
        steps,
        enable
            ? trText(QStringLiteral("已开启容器内部清华国内源。"),
                     QStringLiteral("Container China mirror (TUNA) enabled."))
            : trText(QStringLiteral("已切换为容器官方软件源。"),
                     QStringLiteral("Container mirror switched to official Ubuntu.")),
        trText(QStringLiteral("容器软件源切换失败，点“查看详情”可以看到原因。"),
               QStringLiteral("Failed to update container mirror. Open Details to see why."))
    );
}

void TricksBackend::installApp(const QString &appId)
{
    if (m_busy || appId.isEmpty()) {
        return;
    }

    const QString name = appDisplayName(appId);
    QList<CommandStep> steps;

    if (!m_runtimeInstalled) {
        steps.append(CommandStep{
            QStringLiteral("pkexec"),
            QStringList{rootHelperPath(), QStringLiteral("ensure-runtime"), currentUsername()},
            trText(QStringLiteral("正在准备容器运行环境…"),
                   QStringLiteral("Preparing container runtime...")),
            false
        });
    }

    steps.append(CommandStep{
        QStringLiteral("python3"),
        QStringList{managerPath(), QStringLiteral("install"), appId},
        trText(QStringLiteral("正在安装 %1…").arg(name),
               QStringLiteral("Installing %1...").arg(name)),
        false
    });

    startPipeline(
        appId,
        trText(QStringLiteral("安装 %1").arg(name), QStringLiteral("Install %1").arg(name)),
        steps,
        trText(QStringLiteral("%1 装好了，现在可以在桌面打开。").arg(name),
               QStringLiteral("%1 is ready in your app launcher.").arg(name)),
        trText(QStringLiteral("%1 安装失败，点“查看详情”可以看到原因。").arg(name),
               QStringLiteral("Failed to install %1. Open Details to see why.").arg(name))
    );
}

void TricksBackend::upgradeApp(const QString &appId)
{
    if (m_busy || appId.isEmpty()) {
        return;
    }

    const QString name = appDisplayName(appId);
    QList<CommandStep> steps;
    steps.append(CommandStep{
        QStringLiteral("python3"),
        QStringList{managerPath(), QStringLiteral("upgrade"), appId},
        trText(QStringLiteral("正在更新 %1…").arg(name),
               QStringLiteral("Updating %1...").arg(name)),
        false
    });

    startPipeline(
        appId,
        trText(QStringLiteral("更新 %1").arg(name), QStringLiteral("Update %1").arg(name)),
        steps,
        trText(QStringLiteral("%1 已更新到最新版。").arg(name),
               QStringLiteral("%1 updated to the latest version.").arg(name)),
        trText(QStringLiteral("%1 更新失败，点“查看详情”可以看到原因。").arg(name),
               QStringLiteral("Failed to update %1. Open Details to see why.").arg(name))
    );
}

void TricksBackend::upgradeAllApps()
{
    if (m_busy) {
        return;
    }

    QList<CommandStep> steps;
    steps.append(CommandStep{
        QStringLiteral("python3"),
        QStringList{managerPath(), QStringLiteral("upgrade-all")},
        trText(QStringLiteral("正在更新所有软件…"),
               QStringLiteral("Updating installed apps...")),
        false
    });

    startPipeline(
        QStringLiteral("all"),
        trText(QStringLiteral("更新全部软件"), QStringLiteral("Update All Apps")),
        steps,
        trText(QStringLiteral("软件都已更新到最新版。"),
               QStringLiteral("All installed apps are up to date.")),
        trText(QStringLiteral("部分软件更新失败，点“查看详情”可以看到原因。"),
               QStringLiteral("Some updates failed. Open Details to see why."))
    );
}

void TricksBackend::uninstallApp(const QString &appId)
{
    if (m_busy || appId.isEmpty()) {
        return;
    }

    const QString name = appDisplayName(appId);
    QList<CommandStep> steps;
    steps.append(CommandStep{
        QStringLiteral("python3"),
        QStringList{managerPath(), QStringLiteral("uninstall"), appId},
        trText(QStringLiteral("正在卸载 %1…").arg(name),
               QStringLiteral("Removing %1...").arg(name)),
        false
    });

    startPipeline(
        appId,
        trText(QStringLiteral("卸载 %1").arg(name), QStringLiteral("Remove %1").arg(name)),
        steps,
        trText(QStringLiteral("已卸载 %1，个人数据已保留。").arg(name),
               QStringLiteral("Removed %1. Personal data kept.").arg(name)),
        trText(QStringLiteral("卸载 %1 失败，点“查看详情”可以看到原因。").arg(name),
               QStringLiteral("Failed to remove %1. Open Details to see why.").arg(name))
    );
}

void TricksBackend::launchApp(const QString &appId)
{
    if (appId.isEmpty()) {
        return;
    }
    const bool started = QProcess::startDetached(
        QStringLiteral("python3"),
        QStringList{managerPath(), QStringLiteral("launch"), appId}
    );
    const QString name = appDisplayName(appId);
    if (started) {
        setBanner(trText(QStringLiteral("正在启动 %1…").arg(name),
                         QStringLiteral("Launching %1...").arg(name)),
                  QStringLiteral("information"));
    } else {
        setBanner(trText(QStringLiteral("无法启动 %1，请确认已正确安装。").arg(name),
                         QStringLiteral("Could not launch %1.").arg(name)),
                  QStringLiteral("negative"));
    }
}

void TricksBackend::startPipeline(const QString &activeId,
                                  const QString &title,
                                  const QList<CommandStep> &steps,
                                  const QString &successBanner,
                                  const QString &failureBanner)
{
    m_pendingSteps = steps;
    m_successBanner = successBanner;
    m_failureBanner = failureBanner;
    m_cancelled = false;
    m_busy = true;
    m_activeAppId = activeId;
    m_taskTitle = title;
    m_taskStep = steps.isEmpty() ? QString() : steps.first().stepLabel;
    m_taskProgress = -1.0;
    m_taskLog.clear();
    m_outputRemainder.clear();

    setBanner(QString(), QString());
    emit taskStateChanged();
    emit taskLogChanged();

    runNextStep();
}

void TricksBackend::runNextStep()
{
    if (m_cancelled) {
        finishPipeline(false,
                       trText(QStringLiteral("操作已取消。"),
                              QStringLiteral("Operation cancelled.")));
        return;
    }

    if (m_pendingSteps.isEmpty()) {
        finishPipeline(true, m_successBanner);
        return;
    }

    const CommandStep step = m_pendingSteps.takeFirst();
    m_taskStep = step.stepLabel;
    m_outputRemainder.clear();
    emit taskStateChanged();
    appendLogLine(QStringLiteral("==> ") + step.stepLabel);

    if (m_taskProcess) {
        m_taskProcess->deleteLater();
        m_taskProcess = nullptr;
    }

    m_taskProcess = new QProcess(this);
    m_taskProcess->setProcessChannelMode(QProcess::MergedChannels);

    connect(m_taskProcess, &QProcess::readyReadStandardOutput, this, [this]() {
        if (m_taskProcess) {
            handleTaskOutput(m_taskProcess->readAllStandardOutput());
        }
    });

    connect(m_taskProcess, &QProcess::errorOccurred, this, [this, step](QProcess::ProcessError err) {
        if (err == QProcess::FailedToStart) {
            appendLogLine(QStringLiteral("[ERROR] Failed to start: ") + step.program);
            if (step.allowFailure) {
                runNextStep();
            } else {
                finishPipeline(false, m_failureBanner);
            }
        }
    });

    connect(m_taskProcess,
            qOverload<int, QProcess::ExitStatus>(&QProcess::finished),
            this,
            [this, step](int exitCode, QProcess::ExitStatus exitStatus) {
                if (m_taskProcess) {
                    const QByteArray rem = m_taskProcess->readAllStandardOutput();
                    if (!rem.isEmpty()) {
                        handleTaskOutput(rem);
                    }
                    if (!m_outputRemainder.isEmpty()) {
                        appendLogLine(m_outputRemainder);
                        m_outputRemainder.clear();
                    }
                    m_taskProcess->deleteLater();
                    m_taskProcess = nullptr;
                }

                if (m_cancelled) {
                    finishPipeline(false,
                                   trText(QStringLiteral("操作已取消。"),
                                          QStringLiteral("Operation cancelled.")));
                    return;
                }

                if (exitStatus == QProcess::NormalExit && exitCode == 0) {
                    runNextStep();
                } else if (step.allowFailure) {
                    appendLogLine(QStringLiteral("[WARN] Optional step exited with code %1; continuing.").arg(exitCode));
                    runNextStep();
                } else {
                    appendLogLine(QStringLiteral("[ERROR] Command exited with code %1").arg(exitCode));
                    finishPipeline(false, m_failureBanner);
                }
            });

    m_taskProcess->start(step.program, step.arguments);
}

void TricksBackend::handleTaskOutput(const QByteArray &data)
{
    QString text = m_outputRemainder + QString::fromUtf8(data);
    text.replace(QLatin1Char('\r'), QLatin1Char('\n'));

    const QStringList lines = text.split(QLatin1Char('\n'));
    if (!text.endsWith(QLatin1Char('\n'))) {
        m_outputRemainder = lines.last();
    } else {
        m_outputRemainder.clear();
    }

    const int count = text.endsWith(QLatin1Char('\n')) ? lines.size() : (lines.size() - 1);
    for (int i = 0; i < count; ++i) {
        const QString line = lines.at(i);
        if (line.startsWith(QStringLiteral("@@PROGRESS:"))) {
            const QString rest = line.mid(11);
            const int sep = rest.indexOf(QLatin1Char(':'));
            if (sep > 0) {
                bool ok = false;
                const int pct = rest.left(sep).toInt(&ok);
                const QString msg = rest.mid(sep + 1).trimmed();
                if (ok) {
                    m_taskProgress = qBound(0.0, pct / 100.0, 1.0);
                }
                if (!msg.isEmpty()) {
                    m_taskStep = msg;
                }
                emit taskStateChanged();
            }
            continue;
        }
        if (line.startsWith(QStringLiteral("@@STEP:"))) {
            m_taskStep = line.mid(7).trimmed();
            emit taskStateChanged();
            continue;
        }
        if (!line.isEmpty()) {
            appendLogLine(line);
        }
    }
}

void TricksBackend::appendLogLine(const QString &line)
{
    if (!m_taskLog.isEmpty()) {
        m_taskLog.append(QLatin1Char('\n'));
    }
    m_taskLog.append(line);
    if (m_taskLog.size() > kMaxLogChars) {
        m_taskLog = m_taskLog.right(kMaxLogChars);
    }
    emit taskLogChanged();
}

void TricksBackend::finishPipeline(bool ok, const QString &message)
{
    m_pendingSteps.clear();
    m_busy = false;
    m_activeAppId.clear();
    m_taskProgress = ok ? 1.0 : -1.0;
    if (ok) {
        m_taskStep = trText(QStringLiteral("已完成"), QStringLiteral("Completed"));
    }
    saveLastTaskLog();
    emit taskStateChanged();

    setBanner(message, ok ? QStringLiteral("positive") : QStringLiteral("negative"));
    refreshStatus();
}

void TricksBackend::saveLastTaskLog() const
{
    if (m_taskLog.isEmpty()) {
        return;
    }
    const QString baseDir = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    if (baseDir.isEmpty()) {
        return;
    }
    QDir dir(baseDir + QStringLiteral("/nura-tricks"));
    if (!dir.exists() && !dir.mkpath(QStringLiteral("."))) {
        return;
    }
    QFile f(dir.filePath(QStringLiteral("last.log")));
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        const QString header = QStringLiteral("[%1] %2\n")
            .arg(QDateTime::currentDateTime().toString(Qt::ISODate), m_taskTitle);
        f.write(header.toUtf8());
        f.write(m_taskLog.toUtf8());
        f.write("\n");
    }
}

void TricksBackend::cancelActiveTask()
{
    if (!m_busy) {
        return;
    }
    m_cancelled = true;
    m_pendingSteps.clear();
    appendLogLine(trText(QStringLiteral("[信息] 正在取消当前任务…"),
                         QStringLiteral("[INFO] Cancelling active task...")));

    if (m_taskProcess && m_taskProcess->state() != QProcess::NotRunning) {
        m_taskProcess->terminate();
        QProcess *proc = m_taskProcess;
        QTimer::singleShot(3000, this, [proc]() {
            if (proc && proc->state() != QProcess::NotRunning) {
                proc->kill();
            }
        });
    }
}

void TricksBackend::setBanner(const QString &message, const QString &type)
{
    if (m_bannerMessage == message && m_bannerType == type) {
        return;
    }
    m_bannerMessage = message;
    m_bannerType = type;
    emit bannerChanged();
}

void TricksBackend::dismissBanner()
{
    setBanner(QString(), QString());
}

void TricksBackend::copyLogToClipboard()
{
    if (QClipboard *cb = QGuiApplication::clipboard()) {
        cb->setText(m_taskLog);
        setBanner(trText(QStringLiteral("已复制。"),
                         QStringLiteral("Copied to clipboard.")),
                  QStringLiteral("information"));
    }
}
