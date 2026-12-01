#ifndef DAILYSTATEMODEL_H
#define DAILYSTATEMODEL_H

#include <QAbstractListModel>
#include <QDateTime>
#include <QPointer>
#include <QSet>
#include <QTimer>
#include <QVariantMap>
#include <QtQmlIntegration/qqmlintegration.h>

class ProviderBackend;
class SourceReadinessModel;
class SubscriptionToolBackend;

class DailyStateModel : public QAbstractListModel {
  Q_OBJECT
  QML_ELEMENT
  Q_PROPERTY(QDateTime presentationTime READ presentationTime WRITE
                 setPresentationTime NOTIFY presentationTimeChanged)
  Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
  Q_PROPERTY(QVariantMap summary READ summary NOTIFY summaryChanged)
  Q_PROPERTY(int warningThreshold READ warningThreshold WRITE
                 setWarningThreshold NOTIFY thresholdsChanged)
  Q_PROPERTY(int criticalThreshold READ criticalThreshold WRITE
                 setCriticalThreshold NOTIFY thresholdsChanged)

public:
  enum Role {
    StableIdRole = Qt::UserRole + 1,
    DisplayNameRole,
    SourceKindRole,
    MonitoringLevelRole,
    ReadinessStateRole,
    QualityClassRole,
    FreshnessStateRole,
    LastSuccessRole,
    LastAttemptRole,
    RetryAfterRole,
    NextScheduledRefreshRole,
    LastErrorKindRole,
    NextActionKeyRole,
    NextActionTextRole,
    HasUsefulDataRole,
    HasActualDataRole,
    HasEstimatedDataRole,
    HasBalanceRole,
    ConnectivityOnlyRole,
    AttentionSeverityRole,
    AttentionReasonKeyRole,
    PrimaryMetricKindRole,
    PrimaryMetricQualityRole,
    PrimaryMetricAvailableRole,
    PrimaryMetricValueRole,
    PrimaryMetricUnitRole,
    PrimaryMetricCurrencyRole,
    PrimaryMetricWindowRole,
    PrimaryMetricPeriodStartRole,
    PrimaryMetricPeriodEndRole,
    PercentUsedAvailableRole,
    PercentUsedRole,
    PercentRemainingAvailableRole,
    PercentRemainingRole,
    ResetAtAvailableRole,
    ResetAtRole,
    CurrencyRole,
    CostAvailableRole,
    CostValueRole,
    CostSourceRole,
    BudgetAvailableRole,
    BudgetPercentUsedRole,
    QuotaWindowsRole,
    DetailMetricsRole,
    HistoryDbNameRole,
    LastUsableObservationAtRole,
    RoleCountSentinel
  };
  Q_ENUM(Role)

  explicit DailyStateModel(QObject *parent = nullptr);

  int rowCount(const QModelIndex &parent = QModelIndex()) const override;
  QVariant data(const QModelIndex &index, int role) const override;
  QHash<int, QByteArray> roleNames() const override;

  QVariantMap summary() const;
  Q_INVOKABLE QVariantMap summaryForSources(const QStringList &stableIds) const;
  QDateTime presentationTime() const;
  void setPresentationTime(const QDateTime &time);
  Q_INVOKABLE void resetPresentationTime();
  int warningThreshold() const;
  int criticalThreshold() const;
  void setWarningThreshold(int threshold);
  void setCriticalThreshold(int threshold);

  Q_INVOKABLE void registerReadinessModel(QObject *model);
  Q_INVOKABLE void registerProviderBackend(const QString &stableId,
                                           QObject *backend);
  Q_INVOKABLE void registerLocalTool(const QString &stableId, QObject *backend);
  Q_INVOKABLE void setHistoryIdentity(const QString &stableId,
                                      const QString &dbName);
  Q_INVOKABLE QVariantMap source(const QString &stableId) const;
  Q_INVOKABLE QStringList prioritizedSourceIds() const;
  Q_INVOKABLE void refresh();

Q_SIGNALS:
  void presentationTimeChanged();
  void countChanged();
  void summaryChanged();
  void sourceChanged(const QString &stableId);
  void thresholdsChanged();

private:
  QVariantMap buildRow(const QVariantMap &readiness, int sourceOrder) const;
  QVariantMap buildProviderRow(QVariantMap row, ProviderBackend *backend) const;
  QVariantMap buildToolRow(QVariantMap row,
                           SubscriptionToolBackend *backend) const;
  QVariantMap finalizeRow(QVariantMap row, int sourceOrder) const;
  QVariantMap buildSummary(const QList<QVariantMap> &rows) const;
  void connectProvider(const QString &stableId, ProviderBackend *backend);
  void connectTool(const QString &stableId, SubscriptionToolBackend *backend);
  void scheduleRebuild(const QString &changedSourceId = QString());
  void ensureCurrent() const;
  void rebuild();
  void rebuildInternal(bool deferSignals);

  QPointer<SourceReadinessModel> m_readinessModel;
  QHash<QString, QPointer<ProviderBackend>> m_providerBackends;
  QHash<QString, QPointer<SubscriptionToolBackend>> m_toolBackends;
  QHash<QString, QString> m_historyDbNames;
  QList<QVariantMap> m_rows;
  QVariantMap m_summary;
  QDateTime m_presentationTime = QDateTime::currentDateTimeUtc();
  QTimer m_presentationTimer;
  QTimer m_rebuildTimer;
  bool m_clockInjected = false;
  bool m_rebuildPending = false;
  QSet<QString> m_pendingChangedSources;
  bool m_deferredNotifyPending = false;
  bool m_deferredCountChanged = false;
  QSet<QString> m_deferredChangedSources;
  int m_warningThreshold = 80;
  int m_criticalThreshold = 95;
};

#endif // DAILYSTATEMODEL_H
