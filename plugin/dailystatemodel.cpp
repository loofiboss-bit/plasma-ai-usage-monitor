#include "dailystatemodel.h"

#include "providerbackend.h"
#include "sourcereadinessmodel.h"
#include "subscriptionplancatalog.h"
#include "subscriptiontoolbackend.h"

#include <KLocalizedString>
#include <QDateTime>
#include <QSet>
#include <algorithm>
#include <cmath>

namespace {
const QStringList kRoleNames{QStringLiteral("stableId"),
                             QStringLiteral("displayName"),
                             QStringLiteral("sourceKind"),
                             QStringLiteral("monitoringLevel"),
                             QStringLiteral("readinessState"),
                             QStringLiteral("qualityClass"),
                             QStringLiteral("freshnessState"),
                             QStringLiteral("lastSuccess"),
                             QStringLiteral("lastAttempt"),
                             QStringLiteral("retryAfter"),
                             QStringLiteral("nextScheduledRefresh"),
                             QStringLiteral("lastErrorKind"),
                             QStringLiteral("nextActionKey"),
                             QStringLiteral("nextActionText"),
                             QStringLiteral("hasUsefulData"),
                             QStringLiteral("hasActualData"),
                             QStringLiteral("hasEstimatedData"),
                             QStringLiteral("hasBalance"),
                             QStringLiteral("connectivityOnly"),
                             QStringLiteral("attentionSeverity"),
                             QStringLiteral("attentionReasonKey"),
                             QStringLiteral("primaryMetricKind"),
                             QStringLiteral("primaryMetricQuality"),
                             QStringLiteral("primaryMetricAvailable"),
                             QStringLiteral("primaryMetricValue"),
                             QStringLiteral("primaryMetricUnit"),
                             QStringLiteral("primaryMetricCurrency"),
                             QStringLiteral("primaryMetricWindow"),
                             QStringLiteral("primaryMetricPeriodStart"),
                             QStringLiteral("primaryMetricPeriodEnd"),
                             QStringLiteral("percentUsedAvailable"),
                             QStringLiteral("percentUsed"),
                             QStringLiteral("percentRemainingAvailable"),
                             QStringLiteral("percentRemaining"),
                             QStringLiteral("resetAtAvailable"),
                             QStringLiteral("resetAt"),
                             QStringLiteral("currency"),
                             QStringLiteral("costAvailable"),
                             QStringLiteral("costValue"),
                             QStringLiteral("costSource"),
                             QStringLiteral("budgetAvailable"),
                             QStringLiteral("budgetPercentUsed"),
                             QStringLiteral("quotaWindows"),
                             QStringLiteral("detailMetrics"),
                             QStringLiteral("historyDbName"),
                             QStringLiteral("lastUsableObservationAt")};
constexpr int kExpectedRoleCount =
    DailyStateModel::RoleCountSentinel - DailyStateModel::StableIdRole;
static_assert(kExpectedRoleCount == 46,
              "DailyStateModel::Role must stay aligned with kRoleNames");

bool metricAvailable(const QVariantMap &metric) {
  const QVariant value = metric.value(QStringLiteral("value"));
  return metric.value(QStringLiteral("available")).toBool() &&
         value.isValid() && !value.isNull();
}

bool aggregateMetric(const QVariantMap &metric) {
  const QString level =
      metric.value(QStringLiteral("aggregationLevel")).toString();
  if (level == QLatin1String("aggregate"))
    return true;
  if (level == QLatin1String("scoped"))
    return false;
  return metric.value(QStringLiteral("modelScope")).toString().isEmpty() &&
         metric.value(QStringLiteral("projectScope")).toString().isEmpty() &&
         !metric.value(QStringLiteral("scope"))
              .toString()
              .startsWith(QLatin1String("organization_scoped"));
}

bool finiteNumber(const QVariant &value) {
  bool ok = false;
  const double number = value.toDouble(&ok);
  return !value.isNull() && value.metaType().id() != QMetaType::Bool &&
         value.metaType().id() != QMetaType::QString && ok &&
         std::isfinite(number);
}

bool freshObservation(const QDateTime &observed, const QDateTime &now) {
  return observed.isValid() && observed <= now && observed.secsTo(now) < 900;
}

QVariant catalogPriceAmount(const QVariantMap &price) {
  const QVariant amount = price.value(QStringLiteral("amount"));
  if (price.value(QStringLiteral("available"), true).toBool() &&
      finiteNumber(amount))
    return amount;
  return QVariant();
}

QDateTime asDateTime(const QVariant &value) {
  QDateTime result = value.toDateTime();
  if (!result.isValid())
    result = QDateTime::fromString(value.toString(), Qt::ISODate);
  return result.isValid() ? result.toUTC() : QDateTime();
}

bool actualSource(const QString &source) {
  static const QSet<QString> sources{QStringLiteral("billing_api"),
                                     QStringLiteral("usage_api"),
                                     QStringLiteral("actual_api"),
                                     QStringLiteral("metrics_api"),
                                     QStringLiteral("response_headers"),
                                     QStringLiteral("browser_sync"),
                                     QStringLiteral("antigravity_local"),
                                     QStringLiteral("local_daemon_actual")};
  return sources.contains(source);
}

bool estimatedSource(const QString &source) {
  static const QSet<QString> sources{QStringLiteral("estimated_pricing"),
                                     QStringLiteral("estimated_from_usage"),
                                     QStringLiteral("local_observation"),
                                     QStringLiteral("self_tracked")};
  return sources.contains(source);
}


void addCurrency(QVariantMap &totals, const QString &currency, double value) {
  const QString key = currency.trimmed().toUpper();
  if (key.isEmpty() || !std::isfinite(value))
    return;
  totals.insert(key, totals.value(key).toDouble() + value);
}

void mergeCurrencies(QVariantMap &target, const QVariantMap &source) {
  for (auto it = source.cbegin(); it != source.cend(); ++it)
    addCurrency(target, it.key(), it.value().toDouble());
}

QVariantMap publicRow(QVariantMap row) {
  for (auto it = row.begin(); it != row.end();) {
    if (it.key().startsWith(QLatin1Char('_')))
      it = row.erase(it);
    else
      ++it;
  }
  return row;
}

QString quotaSourceClass(const QString &source, const QString &precision = {}) {
  if (actualSource(source))
    return QStringLiteral("actual");
  if (estimatedSource(source) || source == QLatin1String("user_config") ||
      source == QLatin1String("local_activity") ||
      precision == QLatin1String("self_tracked_local") ||
      precision == QLatin1String("estimated"))
    return QStringLiteral("local_estimate");
  if (source == QLatin1String("published_documentation") ||
      precision.startsWith(QLatin1String("official_")))
    return QStringLiteral("configured_limit");
  return QStringLiteral("unknown");
}

QVariantMap quota(const QString &kind, const QString &window, double used,
                  double remaining, const QDateTime &resetAt,
                  const QString &sourceClass, const QString &sourceKey) {
  QVariantMap result{
      {QStringLiteral("kind"), kind},
      {QStringLiteral("window"), window},
      {QStringLiteral("percentUsed"), qBound(0.0, used, 100.0)},
      {QStringLiteral("percentRemaining"), qBound(0.0, remaining, 100.0)},
      {QStringLiteral("sourceClass"), sourceClass},
      {QStringLiteral("sourceKey"), sourceKey}};
  if (resetAt.isValid())
    result.insert(QStringLiteral("resetAt"), resetAt);
  return result;
}

bool betterQuota(const QVariantMap &candidate, const QVariantMap &current) {
  if (current.isEmpty())
    return true;
  const double left =
      candidate.value(QStringLiteral("percentRemaining"), 101.0).toDouble();
  const double right =
      current.value(QStringLiteral("percentRemaining"), 101.0).toDouble();
  if (!qFuzzyCompare(left + 1.0, right + 1.0))
    return left < right;
  const QDateTime leftReset =
      asDateTime(candidate.value(QStringLiteral("resetAt")));
  const QDateTime rightReset =
      asDateTime(current.value(QStringLiteral("resetAt")));
  if (leftReset.isValid() != rightReset.isValid())
    return leftReset.isValid();
  return leftReset.isValid() && leftReset < rightReset;
}

QVariantList metricsAt(const QVariantList &metrics, const QDateTime &now,
                       qint64 maxAgeSeconds) {
  QVariantList result;
  for (const QVariant &entry : metrics) {
    QVariantMap metric = entry.toMap();
    const QDateTime observed =
        asDateTime(metric.value(QStringLiteral("observedAt")));
    const QDateTime reset =
        asDateTime(metric.value(QStringLiteral("resetAt")));
    const QString state =
        !observed.isValid()               ? QStringLiteral("never_observed")
        : reset.isValid() && reset <= now ? QStringLiteral("awaiting_refresh")
        : observed > now || observed.secsTo(now) >= maxAgeSeconds
            ? QStringLiteral("stale")
            : QStringLiteral("fresh");
    const bool wasAvailable = metric.value(QStringLiteral("available")).toBool();
    metric.insert(QStringLiteral("freshnessState"), state);
    if (state != QLatin1String("fresh")) {
      const QVariant previousValue = metric.value(QStringLiteral("value"));
      if (wasAvailable && observed.isValid() && observed <= now &&
          previousValue.isValid() && !previousValue.isNull()) {
        metric.insert(QStringLiteral("lastKnownValue"), previousValue);
        metric.insert(QStringLiteral("lastKnownAvailable"), true);
      }
      metric.insert(QStringLiteral("value"), QVariant());
      metric.insert(QStringLiteral("available"), false);
    } else {
      metric.insert(QStringLiteral("available"), wasAvailable);
    }
    result.append(metric);
  }
  return result;
}

QVariantList providerQuotas(const QVariantList &metrics) {
  QVariantList result;
  QSet<QString> seen;
  for (const QVariant &entry : metrics) {
    const QVariantMap remainingMetric = entry.toMap();
    const QString kind =
        remainingMetric.value(QStringLiteral("kind")).toString();
    if (!metricAvailable(remainingMetric) ||
        (kind != QLatin1String("request_remaining") &&
         kind != QLatin1String("token_remaining")))
      continue;
    const QString limitKind = kind == QLatin1String("request_remaining")
                                  ? QStringLiteral("request_limit")
                                  : QStringLiteral("token_limit");
    QVariantMap limitMetric;
    for (const QVariant &possibleEntry : metrics) {
      const QVariantMap possible = possibleEntry.toMap();
      if (possible.value(QStringLiteral("kind")) == limitKind &&
          possible.value(QStringLiteral("scope")) ==
              remainingMetric.value(QStringLiteral("scope")) &&
          possible.value(QStringLiteral("window")) ==
              remainingMetric.value(QStringLiteral("window")) &&
          metricAvailable(possible)) {
        limitMetric = possible;
        break;
      }
    }
    const double limit = limitMetric.value(QStringLiteral("value")).toDouble();
    if (!finiteNumber(limitMetric.value(QStringLiteral("value"))) ||
        limit <= 0.0)
      continue;
    const double remaining =
        remainingMetric.value(QStringLiteral("value")).toDouble() * 100.0 /
        limit;
    if (!finiteNumber(remainingMetric.value(QStringLiteral("value"))) ||
        remaining < 0 || remaining > 100)
      continue;
    const QString remainingSource =
        remainingMetric.value(QStringLiteral("source")).toString();
    const QString limitSource =
        limitMetric.value(QStringLiteral("source")).toString();
    const QString sourceClass =
        actualSource(remainingSource) && actualSource(limitSource)
            ? QStringLiteral("actual")
        : (estimatedSource(remainingSource) || estimatedSource(limitSource))
            ? QStringLiteral("local_estimate")
            : quotaSourceClass(limitSource);
    QVariantMap candidate =
        quota(kind, remainingMetric.value(QStringLiteral("window")).toString(),
              100.0 - remaining, remaining,
              asDateTime(remainingMetric.value(QStringLiteral("resetAt"))),
              sourceClass, remainingSource);
    const QDateTime observed =
        asDateTime(remainingMetric.value(QStringLiteral("observedAt")));
    if (observed.isValid())
      candidate.insert(QStringLiteral("observedAt"), observed);
    candidate.insert(QStringLiteral("freshnessState"),
                      remainingMetric.value(QStringLiteral("freshnessState")));
    const QString key = candidate.value(QStringLiteral("kind")).toString() +
                        QLatin1Char('|') +
                        candidate.value(QStringLiteral("window")).toString() +
                        QLatin1Char('|') + sourceClass;
    if (!seen.contains(key)) {
      result.append(candidate);
      seen.insert(key);
    }
  }
  return result;
}

QVariantMap bestQuota(const QVariantList &quotas, bool actualOnly = false) {
  QVariantMap best;
  for (const QVariant &entry : quotas) {
    const QVariantMap candidate = entry.toMap();
    if (actualOnly && candidate.value(QStringLiteral("sourceClass")) !=
                          QLatin1String("actual"))
      continue;
    if (betterQuota(candidate, best))
      best = candidate;
  }
  return best;
}

QVariantMap providerQuota(const QVariantList &metrics,
                          bool actualOnly = false) {
  return bestQuota(providerQuotas(metrics), actualOnly);
}

QVariantMap providerRemainingRequests(const QVariantList &metrics) {
  QVariantMap best;
  for (const QVariant &entry : metrics) {
    const QVariantMap remaining = entry.toMap();
    if (remaining.value(QStringLiteral("kind")) !=
            QLatin1String("request_remaining") ||
        !metricAvailable(remaining) ||
        !actualSource(remaining.value(QStringLiteral("source")).toString()))
      continue;
    bool hasCompatibleLimit = false;
    for (const QVariant &possibleEntry : metrics) {
      const QVariantMap possible = possibleEntry.toMap();
      if (possible.value(QStringLiteral("kind")) ==
              QLatin1String("request_limit") &&
          possible.value(QStringLiteral("scope")) ==
              remaining.value(QStringLiteral("scope")) &&
          possible.value(QStringLiteral("window")) ==
              remaining.value(QStringLiteral("window")) &&
          metricAvailable(possible) &&
          actualSource(possible.value(QStringLiteral("source")).toString()) &&
          possible.value(QStringLiteral("value")).toDouble() > 0.0) {
        hasCompatibleLimit = true;
        break;
      }
    }
    if (!hasCompatibleLimit)
      continue;
    const double value = remaining.value(QStringLiteral("value")).toDouble();
    if (best.isEmpty() ||
        value < best.value(QStringLiteral("value")).toDouble()) {
      best = {
          {QStringLiteral("value"), value},
          {QStringLiteral("unit"), remaining.value(QStringLiteral("unit"))}};
    }
  }
  return best;
}

QVariantList toolQuotas(SubscriptionToolBackend *tool, const QDateTime &now) {
  QVariantList result;
  QSet<QString> seen;
  for (const QVariant &entry : tool->quotaWindowsAt(now)) {
    const QVariantMap window = entry.toMap();
    if (!window.value(QStringLiteral("available"), true).toBool())
      continue;
    if (window.value(QStringLiteral("precision")) ==
        QLatin1String("availability_only"))
      continue;
    const bool hasUsed =
        finiteNumber(window.value(QStringLiteral("percentUsed")));
    const bool hasRemaining =
        finiteNumber(window.value(QStringLiteral("percentRemaining")));
    if (!hasUsed && !hasRemaining)
      continue;
    const double used =
        hasUsed
            ? window.value(QStringLiteral("percentUsed")).toDouble()
            : 100.0 -
                  window.value(QStringLiteral("percentRemaining")).toDouble();
    const double remaining =
        hasRemaining
            ? window.value(QStringLiteral("percentRemaining")).toDouble()
            : 100.0 - used;
    if (used < 0 || used > 100 || remaining < 0 || remaining > 100)
      continue;
    const QString source = window.value(QStringLiteral("source")).toString();
    const QString sourceClass = quotaSourceClass(
        source, window.value(QStringLiteral("precision")).toString());
    QVariantMap candidate = quota(
        window.value(QStringLiteral("kind"), QStringLiteral("quota"))
            .toString(),
        window
            .value(QStringLiteral("window"),
                   window.value(QStringLiteral("label")))
            .toString(),
        used, remaining, asDateTime(window.value(QStringLiteral("resetAt"))),
        sourceClass, source);
    const QDateTime observed = asDateTime(window.value(QStringLiteral("observedAt")));
    if (observed.isValid())
      candidate.insert(QStringLiteral("observedAt"), observed);
    if (window.contains(QStringLiteral("freshnessState")))
      candidate.insert(QStringLiteral("freshnessState"),
                       window.value(QStringLiteral("freshnessState")));
    const QString key = candidate.value(QStringLiteral("kind")).toString() +
                        QLatin1Char('|') +
                        candidate.value(QStringLiteral("window")).toString() +
                        QLatin1Char('|') + sourceClass;
    if (!seen.contains(key)) {
      result.append(candidate);
      seen.insert(key);
    }
  }
  return result;
}

QVariantList preferredCosts(const QVariantList &metrics) {
  QVariantList available;
  for (const QVariant &entry : metrics) {
    const QVariantMap metric = entry.toMap();
    if (metric.value(QStringLiteral("kind")) == QLatin1String("cost") &&
        metricAvailable(metric) && aggregateMetric(metric))
      available.append(metric);
  }
  if (available.isEmpty())
    return {};
  for (const QString &window :
       {QStringLiteral("current"), QStringLiteral("month"),
        QStringLiteral("day")}) {
    QVariantList selected;
    for (const QVariant &entry : available) {
      if (entry.toMap().value(QStringLiteral("window")) == window)
        selected.append(entry);
    }
    if (!selected.isEmpty())
      return selected;
  }
  const QString firstWindow =
      available.first().toMap().value(QStringLiteral("window")).toString();
  QVariantList selected;
  for (const QVariant &entry : available) {
    if (entry.toMap().value(QStringLiteral("window")).toString() == firstWindow)
      selected.append(entry);
  }
  return selected;
}

QVariantList availableAggregateCosts(const QVariantList &metrics) {
  QVariantList result;
  for (const QVariant &entry : metrics) {
    const QVariantMap metric = entry.toMap();
    if (metric.value(QStringLiteral("kind")) == QLatin1String("cost") &&
        metricAvailable(metric) && aggregateMetric(metric) &&
        (actualSource(metric.value(QStringLiteral("source")).toString()) ||
         estimatedSource(metric.value(QStringLiteral("source")).toString())))
      result.append(metric);
  }
  return result;
}

QString spendSourceName(const QVariantMap &row) {
  const QString displayName = row.value(QStringLiteral("displayName")).toString();
  return displayName.isEmpty()
             ? row.value(QStringLiteral("stableId")).toString()
             : displayName;
}

QString spendGroupKey(const QVariantMap &metric, const QString &quality,
                      const QString &sourceId) {
  const QString currency = metric.value(QStringLiteral("currency")).toString();
  const QString window = metric.value(QStringLiteral("window")).toString();
  const QString semantic = metric.value(QStringLiteral("semantic"),
                                        QStringLiteral("interval_total")).toString();
  const QDateTime start = asDateTime(metric.value(QStringLiteral("periodStart")));
  const QDateTime end = asDateTime(metric.value(QStringLiteral("periodEnd")));

  // Unbounded current/all-time and unknown windows remain source-specific.
  if (!start.isValid() || !end.isValid() || end <= start ||
      window == QLatin1String("current") || window == QLatin1String("all_time") ||
      window.isEmpty() || semantic.isEmpty())
    return QStringList{quality, currency, window, semantic, sourceId}.join(
        QChar(0x1f));

  return QStringList{quality, currency, window, semantic,
                     start.toUTC().toString(Qt::ISODateWithMs),
                     end.toUTC().toString(Qt::ISODateWithMs)}
      .join(QChar(0x1f));
}

QVariantList spendGroupsForRows(const QVariantList &rows) {
  QMap<QString, QVariantMap> groups;
  for (const QVariant &rowValue : rows) {
    const QVariantMap row = rowValue.toMap();
    const QString sourceId = row.value(QStringLiteral("stableId")).toString();
    const QVariantList metrics = row.value(QStringLiteral("_spendMetrics")).toList();
    for (const QVariant &metricValue : metrics) {
      const QVariantMap metric = metricValue.toMap();
      const QString source = metric.value(QStringLiteral("source")).toString();
      const QString quality = estimatedSource(source) ? QStringLiteral("estimated")
                                                       : QStringLiteral("actual");
      const QString key = spendGroupKey(metric, quality, sourceId);
      QVariantMap group = groups.value(key);
      if (group.isEmpty()) {
        group = {{QStringLiteral("currency"),
                  metric.value(QStringLiteral("currency"))},
                 {QStringLiteral("window"),
                  metric.value(QStringLiteral("window"))},
                 {QStringLiteral("semantic"),
                  metric.value(QStringLiteral("semantic"))},
                 {QStringLiteral("periodStart"),
                  asDateTime(metric.value(QStringLiteral("periodStart")))},
                 {QStringLiteral("periodEnd"),
                  asDateTime(metric.value(QStringLiteral("periodEnd")))},
                 {QStringLiteral("quality"), quality},
                 {QStringLiteral("value"), 0.0},
                 {QStringLiteral("sourceCount"), 0},
                 {QStringLiteral("sourceIds"), QStringList{}},
                 {QStringLiteral("sourceNames"), QStringList{}},
                 {QStringLiteral("bounded"),
                  asDateTime(metric.value(QStringLiteral("periodStart"))).isValid() &&
                      asDateTime(metric.value(QStringLiteral("periodEnd"))).isValid()}};
      }
      group.insert(QStringLiteral("value"),
                   group.value(QStringLiteral("value")).toDouble() +
                       metric.value(QStringLiteral("value")).toDouble());
      QStringList sourceIds =
          group.value(QStringLiteral("sourceIds")).toStringList();
      if (!sourceIds.contains(sourceId)) sourceIds.append(sourceId);
      group.insert(QStringLiteral("sourceIds"), sourceIds);
      QStringList sourceNames =
          group.value(QStringLiteral("sourceNames")).toStringList();
      const QString sourceName = spendSourceName(row);
      if (!sourceNames.contains(sourceName)) sourceNames.append(sourceName);
      group.insert(QStringLiteral("sourceNames"), sourceNames);
      group.insert(QStringLiteral("sourceCount"), sourceIds.size());
      groups.insert(key, group);
    }
  }
  QVariantList result;
  for (auto it = groups.cbegin(); it != groups.cend(); ++it)
    result.append(it.value());
  return result;
}

QVariantMap costTotals(const QVariantList &metrics, const QString &window) {
  QVariantMap totals;
  for (const QVariant &entry : metrics) {
    const QVariantMap metric = entry.toMap();
    if (metric.value(QStringLiteral("kind")) != QLatin1String("cost") ||
        metric.value(QStringLiteral("window")) != window ||
        !metricAvailable(metric) || !aggregateMetric(metric) ||
        !actualSource(metric.value(QStringLiteral("source")).toString()))
      continue;
    addCurrency(totals, metric.value(QStringLiteral("currency")).toString(),
                metric.value(QStringLiteral("value")).toDouble());
  }
  return totals;
}

int severityRank(const QString &severity) {
  return severity == QLatin1String("critical")  ? 3
         : severity == QLatin1String("warning") ? 2
         : severity == QLatin1String("info")    ? 1
                                                : 0;
}

int qualityRank(const QString &quality) {
  if (quality == QLatin1String("actual"))
    return 0;
  if (quality == QLatin1String("estimated") ||
      quality == QLatin1String("balance"))
    return 1;
  if (quality == QLatin1String("connectivity_only"))
    return 2;
  return 3;
}
} // namespace

DailyStateModel::DailyStateModel(QObject *parent)
    : QAbstractListModel(parent), m_summary(buildSummary({})) {
  m_presentationTimer.setInterval(60000);
  connect(&m_presentationTimer, &QTimer::timeout, this, [this]() {
    if (!m_clockInjected) {
      resetPresentationTime();
    }
  });
  m_presentationTimer.start();

  m_rebuildTimer.setSingleShot(true);
  m_rebuildTimer.setInterval(0);
  connect(&m_rebuildTimer, &QTimer::timeout, this, &DailyStateModel::rebuild);
}
QDateTime DailyStateModel::presentationTime() const {
  return m_presentationTime;
}
void DailyStateModel::setPresentationTime(const QDateTime &time) {
  if (!time.isValid())
    return;
  m_clockInjected = true;
  m_presentationTime = time.toUTC();
  if (m_readinessModel)
    m_readinessModel->setPresentationTime(m_presentationTime);
  rebuild();
  Q_EMIT presentationTimeChanged();
}
void DailyStateModel::resetPresentationTime() {
  m_clockInjected = false;
  m_presentationTime = QDateTime::currentDateTimeUtc();
  if (m_readinessModel)
    m_readinessModel->setPresentationTime({});
  rebuild();
  Q_EMIT presentationTimeChanged();
}

int DailyStateModel::rowCount(const QModelIndex &parent) const {
  ensureCurrent();
  return parent.isValid() ? 0 : m_rows.size();
}

QVariant DailyStateModel::data(const QModelIndex &index, int role) const {
  ensureCurrent();
  const int offset = role - StableIdRole;
  if (!index.isValid() || index.row() < 0 || index.row() >= m_rows.size() ||
      offset < 0 || offset >= kRoleNames.size())
    return {};
  return m_rows.at(index.row()).value(kRoleNames.at(offset));
}

QHash<int, QByteArray> DailyStateModel::roleNames() const {
  QHash<int, QByteArray> result;
  for (int i = 0; i < kRoleNames.size(); ++i)
    result.insert(StableIdRole + i, kRoleNames.at(i).toUtf8());
  return result;
}

QVariantMap DailyStateModel::summary() const {
  ensureCurrent();
  return m_summary;
}

QVariantMap DailyStateModel::summaryForSources(const QStringList &stableIds) const {
  ensureCurrent();
  // Select from normalized rows so scoped presentation uses the same freshness,
  // quota provenance and compatible-spend grouping as the global summary.
  QList<QVariantMap> selected;
  for (const QVariantMap &row : m_rows) {
    if (stableIds.contains(row.value(QStringLiteral("stableId")).toString()))
      selected.append(row);
  }
  return buildSummary(selected);
}
int DailyStateModel::warningThreshold() const { return m_warningThreshold; }
int DailyStateModel::criticalThreshold() const { return m_criticalThreshold; }

void DailyStateModel::setWarningThreshold(int threshold) {
  threshold = qBound(0, threshold, 100);
  if (m_warningThreshold == threshold)
    return;
  m_warningThreshold = threshold;
  if (m_criticalThreshold < threshold)
    m_criticalThreshold = threshold;
  Q_EMIT thresholdsChanged();
  rebuild();
}

void DailyStateModel::setCriticalThreshold(int threshold) {
  threshold = qBound(0, threshold, 100);
  if (m_criticalThreshold == threshold)
    return;
  m_criticalThreshold = threshold;
  if (m_warningThreshold > threshold)
    m_warningThreshold = threshold;
  Q_EMIT thresholdsChanged();
  rebuild();
}

void DailyStateModel::registerReadinessModel(QObject *modelObject) {
  auto *model = qobject_cast<SourceReadinessModel *>(modelObject);
  if (m_readinessModel == model)
    return;
  if (m_readinessModel)
    disconnect(m_readinessModel, nullptr, this, nullptr);
  m_readinessModel = model;
  if (model != nullptr) {
    connect(model, &SourceReadinessModel::sourceChanged, this,
            [this](const QString &stableId) { scheduleRebuild(stableId); });
    connect(model, &QAbstractItemModel::modelReset, this,
            [this]() { scheduleRebuild(); });
    connect(model, &QObject::destroyed, this, [this]() {
      m_readinessModel = nullptr;
      scheduleRebuild();
    });
  }
  rebuild();
}

void DailyStateModel::registerProviderBackend(const QString &stableId,
                                              QObject *backendObject) {
  auto *backend = qobject_cast<ProviderBackend *>(backendObject);
  if (stableId.isEmpty() || backend == nullptr ||
      m_providerBackends.value(stableId) == backend)
    return;
  if (m_providerBackends.value(stableId))
    disconnect(m_providerBackends.value(stableId), nullptr, this, nullptr);
  m_providerBackends.insert(stableId, backend);
  connectProvider(stableId, backend);
  rebuild();
}

void DailyStateModel::registerLocalTool(const QString &stableId,
                                        QObject *backendObject) {
  auto *backend = qobject_cast<SubscriptionToolBackend *>(backendObject);
  if (stableId.isEmpty() || backend == nullptr ||
      m_toolBackends.value(stableId) == backend)
    return;
  if (m_toolBackends.value(stableId))
    disconnect(m_toolBackends.value(stableId), nullptr, this, nullptr);
  m_toolBackends.insert(stableId, backend);
  connectTool(stableId, backend);
  rebuild();
}

void DailyStateModel::setHistoryIdentity(const QString &stableId,
                                         const QString &dbName) {
  if (stableId.isEmpty() || dbName.isEmpty() ||
      m_historyDbNames.value(stableId) == dbName)
    return;
  m_historyDbNames.insert(stableId, dbName);
  rebuild();
  Q_EMIT sourceChanged(stableId);
}

QVariantMap DailyStateModel::source(const QString &stableId) const {
  ensureCurrent();
  for (const QVariantMap &row : m_rows) {
    if (row.value(QStringLiteral("stableId")) == stableId)
      return publicRow(row);
  }
  return {};
}

QStringList DailyStateModel::prioritizedSourceIds() const {
  ensureCurrent();
  QStringList ids;
  for (const QVariantMap &row : m_rows)
    ids.append(row.value(QStringLiteral("stableId")).toString());
  return ids;
}

void DailyStateModel::refresh() { rebuild(); }

QVariantMap DailyStateModel::buildRow(const QVariantMap &readiness,
                                      int sourceOrder) const {
  QVariantMap row{
      {QStringLiteral("stableId"), readiness.value(QStringLiteral("stableId"))},
      {QStringLiteral("displayName"),
       readiness.value(QStringLiteral("displayName"))},
      {QStringLiteral("sourceKind"),
       readiness.value(QStringLiteral("sourceKindKey"))},
      {QStringLiteral("monitoringLevel"),
       readiness.value(QStringLiteral("monitoringLevel"))},
      {QStringLiteral("readinessState"),
       readiness.value(QStringLiteral("readinessStateKey"))},
      {QStringLiteral("qualityClass"), QStringLiteral("unavailable")},
      {QStringLiteral("freshnessState"), QStringLiteral("never")},
      {QStringLiteral("lastSuccess"),
       readiness.value(QStringLiteral("lastSuccess"))},
      {QStringLiteral("lastAttempt"),
       readiness.value(QStringLiteral("lastAttempt"))},
      {QStringLiteral("retryAfter"), readiness.value(QStringLiteral("retryAfter"))},
      {QStringLiteral("nextScheduledRefresh"),
       readiness.value(QStringLiteral("nextScheduledRefresh"))},
      {QStringLiteral("lastErrorKind"),
       readiness.value(QStringLiteral("errorCode"))},
      {QStringLiteral("nextActionKey"),
       readiness.value(QStringLiteral("nextActionKey"))},
      {QStringLiteral("nextActionText"),
       readiness.value(QStringLiteral("nextActionText"))},
      {QStringLiteral("hasUsefulData"), false},
      {QStringLiteral("hasActualData"), false},
      {QStringLiteral("hasEstimatedData"), false},
      {QStringLiteral("hasBalance"), false},
      {QStringLiteral("connectivityOnly"), false},
      {QStringLiteral("primaryMetricKind"), QString()},
      {QStringLiteral("primaryMetricQuality"), QString()},
      {QStringLiteral("primaryMetricAvailable"), false},
      {QStringLiteral("primaryMetricValue"), QVariant()},
      {QStringLiteral("primaryMetricUnit"), QString()},
      {QStringLiteral("primaryMetricCurrency"), QString()},
      {QStringLiteral("primaryMetricWindow"), QString()},
      {QStringLiteral("primaryMetricPeriodStart"), QVariant()},
      {QStringLiteral("primaryMetricPeriodEnd"), QVariant()},
      {QStringLiteral("percentUsedAvailable"), false},
      {QStringLiteral("percentUsed"), QVariant()},
      {QStringLiteral("percentRemainingAvailable"), false},
      {QStringLiteral("percentRemaining"), QVariant()},
      {QStringLiteral("resetAtAvailable"), false},
      {QStringLiteral("resetAt"), QVariant()},
      {QStringLiteral("currency"), QString()},
      {QStringLiteral("costAvailable"), false},
      {QStringLiteral("costValue"), QVariant()},
      {QStringLiteral("costSource"), QStringLiteral("unknown")},
      {QStringLiteral("costProvenance"), QVariantMap()},
      {QStringLiteral("pricingModel"), QString()},
      {QStringLiteral("pricingModality"), QString()},
      {QStringLiteral("pricingServiceTier"), QString()},
      {QStringLiteral("pricingRegion"), QString()},
      {QStringLiteral("pricingRoute"), QString()},
      {QStringLiteral("budgetAvailable"), false},
      {QStringLiteral("budgetPercentUsed"), QVariant()},
      {QStringLiteral("quotaWindows"), QVariantList()},
      {QStringLiteral("detailMetrics"), QVariantList()},
      {QStringLiteral("historyDbName"),
       m_historyDbNames.value(
           readiness.value(QStringLiteral("stableId")).toString())},
      {QStringLiteral("_actualCosts"), QVariantMap()},
      {QStringLiteral("_estimatedCosts"), QVariantMap()},
      {QStringLiteral("_fixedFees"), QVariantMap()},
      {QStringLiteral("_dailyActualCosts"), QVariantMap()},
      {QStringLiteral("_remainingRequests"), QVariantMap()},
      {QStringLiteral("_actualQuota"), QVariantMap()}};
  const QString id = row.value(QStringLiteral("stableId")).toString();
  row = row.value(QStringLiteral("sourceKind")) == QLatin1String("provider")
            ? buildProviderRow(row, m_providerBackends.value(id))
            : buildToolRow(row, m_toolBackends.value(id));
  return finalizeRow(row, sourceOrder);
}

QVariantMap DailyStateModel::buildProviderRow(QVariantMap row,
                                              ProviderBackend *backend) const {
  if (backend == nullptr)
    return row;
  const qint64 maxAgeSeconds = backend->freshnessMaxAgeSeconds();
  const QVariantList liveMetrics =
      metricsAt(backend->metrics(), m_presentationTime, maxAgeSeconds);
  row.insert(QStringLiteral("lastKnownQuotaWindows"),
             metricsAt(backend->metrics(), m_presentationTime, maxAgeSeconds));
  row.insert(QStringLiteral("lastSuccess"), backend->lastSuccess());
  row.insert(QStringLiteral("lastAttempt"), backend->lastAttempt());
  row.insert(QStringLiteral("retryAfter"), backend->retryAfter());
  row.insert(QStringLiteral("nextScheduledRefresh"),
             backend->nextScheduledRefresh());
  bool hasFreshMetric = false;
  bool hasStaleMetric = false;
  QDateTime lastObservation;
  for (const QVariant &entry : liveMetrics) {
    const QVariantMap metric = entry.toMap();
    const QDateTime observed =
        asDateTime(metric.value(QStringLiteral("observedAt")));
    if ((metricAvailable(metric) ||
         metric.value(QStringLiteral("lastKnownAvailable")).toBool()) &&
        observed.isValid() && observed <= m_presentationTime &&
        (!lastObservation.isValid() || observed > lastObservation))
      lastObservation = observed;
    hasFreshMetric = hasFreshMetric ||
                     (metricAvailable(metric) &&
                      metric.value(QStringLiteral("freshnessState")) ==
                          QLatin1String("fresh"));
    hasStaleMetric = hasStaleMetric ||
                     metric.value(QStringLiteral("freshnessState")) ==
                         QLatin1String("stale") ||
                     metric.value(QStringLiteral("freshnessState")) ==
                         QLatin1String("awaiting_refresh");
  }
  const QDateTime successfulCheck = backend->lastSuccess();
  const bool successInFuture = successfulCheck.isValid() &&
                               successfulCheck > m_presentationTime;
  const qint64 successAge = successfulCheck.isValid() && !successInFuture
      ? successfulCheck.secsTo(m_presentationTime) : -1;
  const QString freshness =
      successInFuture || successAge >= maxAgeSeconds ||
              (!hasFreshMetric && hasStaleMetric)
          ? QStringLiteral("stale")
      : successAge >= 300 ? QStringLiteral("aging")
      : successAge >= 0 || hasFreshMetric
          ? QStringLiteral("fresh")
          : hasStaleMetric ? QStringLiteral("stale")
                           : QStringLiteral("never");
  row.insert(QStringLiteral("freshnessState"), freshness);
  row.insert(QStringLiteral("lastUsableObservationAt"), lastObservation);
  row.insert(QStringLiteral("_remainingRequests"),
             providerRemainingRequests(liveMetrics));
  row.insert(QStringLiteral("quotaWindows"), providerQuotas(liveMetrics));
  row.insert(QStringLiteral("detailMetrics"), liveMetrics);
  row.insert(QStringLiteral("costProvenance"), backend->costProvenance());
  row.insert(QStringLiteral("pricingModel"), backend->pricingModel());
  row.insert(QStringLiteral("pricingModality"), backend->pricingModality());
  row.insert(QStringLiteral("pricingServiceTier"), backend->pricingServiceTier());
  row.insert(QStringLiteral("pricingRegion"), backend->pricingRegion());
  row.insert(QStringLiteral("pricingRoute"), backend->pricingRoute());
  row.insert(
      QStringLiteral("_actualQuota"),
      bestQuota(row.value(QStringLiteral("quotaWindows")).toList(), true));

  bool actual = false;
  bool estimated = false;
  QVariantMap balance;
  QVariantMap fallback;
  for (const QVariant &entry : liveMetrics) {
    const QVariantMap metric = entry.toMap();
    if (!metricAvailable(metric))
      continue;
    actual = actual ||
             actualSource(metric.value(QStringLiteral("source")).toString());
    estimated =
        estimated ||
        estimatedSource(metric.value(QStringLiteral("source")).toString());
    if (metric.value(QStringLiteral("kind")) == QLatin1String("credit_balance"))
      balance = metric;
    if (fallback.isEmpty())
      fallback = metric;
  }
  row.insert(QStringLiteral("hasActualData"), actual);
  row.insert(QStringLiteral("hasEstimatedData"), estimated);
  row.insert(QStringLiteral("hasBalance"), !balance.isEmpty());
  row.insert(QStringLiteral("connectivityOnly"),
             row.value(QStringLiteral("readinessState")) ==
                 QLatin1String("connected_connectivity_only"));

  const QVariantMap quotaRow = providerQuota(liveMetrics);
  if (!quotaRow.isEmpty()) {
    row.insert(QStringLiteral("primaryMetricKind"),
               quotaRow.value(QStringLiteral("kind")));
    row.insert(QStringLiteral("primaryMetricAvailable"), true);
    row.insert(QStringLiteral("primaryMetricValue"),
               quotaRow.value(QStringLiteral("percentRemaining")));
    row.insert(QStringLiteral("primaryMetricUnit"),
               QStringLiteral("percent_remaining"));
    const QString quotaQuality =
        quotaRow.value(QStringLiteral("sourceClass")).toString();
    row.insert(QStringLiteral("primaryMetricQuality"),
               quotaQuality == QLatin1String("actual")
                   ? QStringLiteral("actual")
                   : quotaQuality == QLatin1String("local_estimate")
                         ? QStringLiteral("estimated")
                         : quotaQuality);
    row.insert(QStringLiteral("primaryMetricCurrency"),
               quotaRow.value(QStringLiteral("currency")));
    row.insert(QStringLiteral("primaryMetricWindow"),
               quotaRow.value(QStringLiteral("window")));
    row.insert(QStringLiteral("primaryMetricPeriodStart"),
               quotaRow.value(QStringLiteral("periodStart")));
    row.insert(QStringLiteral("primaryMetricPeriodEnd"),
               quotaRow.value(QStringLiteral("periodEnd")));
    row.insert(QStringLiteral("percentUsedAvailable"), true);
    row.insert(QStringLiteral("percentUsed"),
               quotaRow.value(QStringLiteral("percentUsed")));
    row.insert(QStringLiteral("percentRemainingAvailable"), true);
    row.insert(QStringLiteral("percentRemaining"),
               quotaRow.value(QStringLiteral("percentRemaining")));
    const QDateTime resetAt =
        asDateTime(quotaRow.value(QStringLiteral("resetAt")));
    row.insert(QStringLiteral("resetAtAvailable"), resetAt.isValid());
    row.insert(QStringLiteral("resetAt"), resetAt);
    row.insert(QStringLiteral("_quotaWindow"),
               quotaRow.value(QStringLiteral("window")));
  } else {
    const QVariantMap primary = !balance.isEmpty() ? balance : fallback;
    if (!primary.isEmpty()) {
      row.insert(QStringLiteral("primaryMetricKind"),
                 primary.value(QStringLiteral("kind")));
      row.insert(QStringLiteral("primaryMetricAvailable"), true);
      row.insert(QStringLiteral("primaryMetricValue"),
                 primary.value(QStringLiteral("value")));
      row.insert(QStringLiteral("primaryMetricUnit"),
                 primary.value(QStringLiteral("unit")));
      const QString primarySource =
          primary.value(QStringLiteral("source")).toString();
      row.insert(QStringLiteral("primaryMetricQuality"),
                 primary.value(QStringLiteral("kind")) ==
                         QLatin1String("credit_balance")
                     ? QStringLiteral("balance")
                     : estimatedSource(primarySource) ? QStringLiteral("estimated")
                                                      : actualSource(primarySource)
                                                            ? QStringLiteral("actual")
                                                            : QStringLiteral("unknown"));
      row.insert(QStringLiteral("primaryMetricCurrency"),
                 primary.value(QStringLiteral("currency")));
      row.insert(QStringLiteral("primaryMetricWindow"),
                 primary.value(QStringLiteral("window")));
      row.insert(QStringLiteral("primaryMetricPeriodStart"),
                 primary.value(QStringLiteral("periodStart")));
      row.insert(QStringLiteral("primaryMetricPeriodEnd"),
                 primary.value(QStringLiteral("periodEnd")));
    }
  }

  QVariantMap actualCosts;
  QVariantMap estimatedCosts;
  QStringList costSources;
  for (const QVariant &entry : preferredCosts(liveMetrics)) {
    const QVariantMap metric = entry.toMap();
    const QString source = metric.value(QStringLiteral("source")).toString();
    const QString currency =
        metric.value(QStringLiteral("currency"), backend->currency())
            .toString();
    if (estimatedSource(source))
      addCurrency(estimatedCosts, currency,
                  metric.value(QStringLiteral("value")).toDouble());
    else if (actualSource(source))
      addCurrency(actualCosts, currency,
                  metric.value(QStringLiteral("value")).toDouble());
    if (!costSources.contains(source))
      costSources.append(source);
  }
  row.insert(QStringLiteral("_spendMetrics"),
             availableAggregateCosts(liveMetrics));
  row.insert(QStringLiteral("_actualCosts"), actualCosts);
  row.insert(QStringLiteral("_estimatedCosts"), estimatedCosts);
  row.insert(QStringLiteral("_dailyActualCosts"),
             costTotals(liveMetrics, QStringLiteral("day")));
  QVariantMap combined = actualCosts;
  mergeCurrencies(combined, estimatedCosts);
  if (combined.size() == 1) {
    row.insert(QStringLiteral("currency"), combined.firstKey());
    row.insert(QStringLiteral("costAvailable"), true);
    row.insert(QStringLiteral("costValue"), combined.constBegin().value());
  } else if (combined.size() > 1) {
    row.insert(QStringLiteral("currency"), QStringLiteral("MIXED"));
  }
  row.insert(QStringLiteral("costSource"),
             costSources.size() == 1 ? costSources.first()
             : costSources.isEmpty() ? QStringLiteral("unknown")
                                     : QStringLiteral("mixed"));

  bool hasDailyCost = false;
  bool hasMonthlyCostMetric = false;
  for (const QVariant &entry : liveMetrics) {
    const QVariantMap metric = entry.toMap();
    if (metric.value(QStringLiteral("kind")) != QLatin1String("cost") ||
        !metricAvailable(metric))
      continue;
    hasDailyCost = hasDailyCost || metric.value(QStringLiteral("window")) ==
                                       QLatin1String("day");
    hasMonthlyCostMetric =
        hasMonthlyCostMetric ||
        metric.value(QStringLiteral("window")) == QLatin1String("month");
  }
  const bool hasMonthlyCost =
      hasMonthlyCostMetric || backend->monthlyCost() > 0.0;
  double budgetPercent = -1.0;
  if (!backend->budgetCurrencyMismatch()) {
    if (hasDailyCost && backend->dailyBudget() > 0.0)
      budgetPercent = backend->dailyCost() * 100.0 / backend->dailyBudget();
    if (hasMonthlyCost && backend->monthlyBudget() > 0.0)
      budgetPercent = qMax(budgetPercent, backend->monthlyCost() * 100.0 /
                                              backend->monthlyBudget());
  }
  if (budgetPercent >= 0.0) {
    row.insert(QStringLiteral("budgetAvailable"), true);
    row.insert(QStringLiteral("budgetPercentUsed"), budgetPercent);
  }
  return row;
}

QVariantMap DailyStateModel::buildToolRow(QVariantMap row,
                                          SubscriptionToolBackend *tool) const {
  if (tool == nullptr)
    return row;
  row.insert(QStringLiteral("quotaWindows"),
             toolQuotas(tool, m_presentationTime));
  QVariantList detailMetrics;
  for (const QVariant &value :
       row.value(QStringLiteral("quotaWindows")).toList()) {
    const QVariantMap quotaWindow = value.toMap();
    detailMetrics.append(QVariantMap{
        {QStringLiteral("kind"), quotaWindow.value(QStringLiteral("kind"))},
        {QStringLiteral("available"), true},
        {QStringLiteral("value"),
         quotaWindow.value(QStringLiteral("percentRemaining"))},
        {QStringLiteral("unit"), QStringLiteral("percent_remaining")},
        {QStringLiteral("window"), quotaWindow.value(QStringLiteral("window"))},
        {QStringLiteral("resetAt"),
         quotaWindow.value(QStringLiteral("resetAt"))},
        {QStringLiteral("source"),
         quotaWindow.value(QStringLiteral("sourceKey"))},
        {QStringLiteral("quality"),
         quotaWindow.value(QStringLiteral("sourceClass"))},
        {QStringLiteral("freshnessState"),
         quotaWindow.value(QStringLiteral("freshnessState"))},
        {QStringLiteral("observedAt"),
         quotaWindow.value(QStringLiteral("observedAt"))},
        {QStringLiteral("semantic"), QStringLiteral("rolling_gauge")},
        {QStringLiteral("scope"), QStringLiteral("subscription")}});
  }
  row.insert(QStringLiteral("detailMetrics"), detailMetrics);
  row.insert(
      QStringLiteral("_actualQuota"),
      bestQuota(row.value(QStringLiteral("quotaWindows")).toList(), true));
  const QDateTime lastSuccess = tool->lastQuotaObservation();
  if (lastSuccess.isValid())
    row.insert(QStringLiteral("lastSuccess"), lastSuccess);
  if (tool->lastSyncTime().isValid())
    row.insert(QStringLiteral("lastAttempt"), tool->lastSyncTime());
  const bool actual = tool->hasFreshQuota(m_presentationTime);
  const QDateTime activityAt = tool->lastActivity();
  QDateTime lastObservation =
      (lastSuccess.isValid() && lastSuccess <= m_presentationTime)
          ? lastSuccess
          : QDateTime{};
  if (activityAt.isValid() && activityAt <= m_presentationTime &&
      (!lastObservation.isValid() || activityAt > lastObservation))
    lastObservation = activityAt;
  row.insert(QStringLiteral("lastUsableObservationAt"), lastObservation);
  const bool activityFresh = freshObservation(activityAt, m_presentationTime);
  row.insert(QStringLiteral("freshnessState"),
             actual || activityFresh ? QStringLiteral("fresh")
             : lastSuccess.isValid() || activityAt.isValid()
                 ? QStringLiteral("stale")
                 : QStringLiteral("never"));
  row.insert(QStringLiteral("lastKnownQuotaWindows"),
             tool->quotaWindowsAt(m_presentationTime));
  const bool estimated = activityFresh;
  row.insert(QStringLiteral("hasActualData"), actual);
  row.insert(QStringLiteral("hasEstimatedData"), estimated);

  const QVariantMap actualQuota =
      row.value(QStringLiteral("_actualQuota")).toMap();
  const QVariantMap quotaRow =
      actualQuota.isEmpty()
          ? bestQuota(row.value(QStringLiteral("quotaWindows")).toList())
          : actualQuota;
  if (!quotaRow.isEmpty()) {
    row.insert(QStringLiteral("primaryMetricKind"),
               quotaRow.value(QStringLiteral("kind")));
    row.insert(QStringLiteral("primaryMetricAvailable"), true);
    row.insert(QStringLiteral("primaryMetricValue"),
               quotaRow.value(QStringLiteral("percentRemaining")));
    row.insert(QStringLiteral("primaryMetricUnit"),
               QStringLiteral("percent_remaining"));
    const QString quotaQuality =
        quotaRow.value(QStringLiteral("sourceClass")).toString();
    row.insert(QStringLiteral("primaryMetricQuality"),
               quotaQuality == QLatin1String("actual")
                   ? QStringLiteral("actual")
                   : quotaQuality == QLatin1String("local_estimate")
                         ? QStringLiteral("estimated")
                         : quotaQuality);
    row.insert(QStringLiteral("primaryMetricCurrency"), QString());
    row.insert(QStringLiteral("primaryMetricWindow"),
               quotaRow.value(QStringLiteral("window")));
    row.insert(QStringLiteral("primaryMetricPeriodStart"),
               quotaRow.value(QStringLiteral("periodStart")));
    row.insert(QStringLiteral("primaryMetricPeriodEnd"),
               quotaRow.value(QStringLiteral("periodEnd")));
    row.insert(QStringLiteral("percentUsedAvailable"), true);
    row.insert(QStringLiteral("percentUsed"),
               quotaRow.value(QStringLiteral("percentUsed")));
    row.insert(QStringLiteral("percentRemainingAvailable"), true);
    row.insert(QStringLiteral("percentRemaining"),
               quotaRow.value(QStringLiteral("percentRemaining")));
    const QDateTime resetAt =
        asDateTime(quotaRow.value(QStringLiteral("resetAt")));
    row.insert(QStringLiteral("resetAtAvailable"), resetAt.isValid());
    row.insert(QStringLiteral("resetAt"), resetAt);
    row.insert(QStringLiteral("_quotaWindow"),
               quotaRow.value(QStringLiteral("window")));
  } else if (tool->hasCredits()) {
    row.insert(QStringLiteral("primaryMetricKind"),
               QStringLiteral("credit_balance"));
    row.insert(QStringLiteral("primaryMetricAvailable"), true);
    row.insert(QStringLiteral("primaryMetricValue"), tool->remainingCredits());
    row.insert(QStringLiteral("primaryMetricUnit"), QStringLiteral("credits"));
    row.insert(QStringLiteral("primaryMetricCurrency"), QString());
    row.insert(QStringLiteral("primaryMetricWindow"), tool->periodLabel());
    row.insert(QStringLiteral("hasBalance"), true);
  }

  const QVariantMap price = SubscriptionPlanCatalog::instance()->price(
      row.value(QStringLiteral("stableId")).toString(), tool->planTier());
  QVariantMap fixedFees;
  const QVariant priceAmount = catalogPriceAmount(price);
  if (priceAmount.isValid())
    addCurrency(fixedFees, price.value(QStringLiteral("currency")).toString(),
                priceAmount.toDouble());
  row.insert(QStringLiteral("_fixedFees"), fixedFees);
  if (price.value(QStringLiteral("available"), true).toBool() &&
      price.contains(QStringLiteral("rangeMin")) &&
      price.contains(QStringLiteral("rangeMax"))) {
    QVariantMap range = price;
    range.insert(QStringLiteral("stableId"),
                 row.value(QStringLiteral("stableId")));
    range.insert(QStringLiteral("displayName"),
                 row.value(QStringLiteral("displayName")));
    row.insert(QStringLiteral("_fixedFeeRange"), range);
  }
  if (tool->hasExtraUsage()) {
    QString currency = price.value(QStringLiteral("currency")).toString();
    if (currency.isEmpty() && tool->currencySymbol() == QLatin1String("$"))
      currency = QStringLiteral("USD");
    QVariantMap actualCosts;
    addCurrency(actualCosts, currency, tool->extraUsageSpent());
    row.insert(QStringLiteral("_actualCosts"), actualCosts);
    QVariantList spendMetrics = row.value(QStringLiteral("_spendMetrics")).toList();
    if (!actualCosts.isEmpty()) {
      spendMetrics.append(QVariantMap{
          {QStringLiteral("kind"), QStringLiteral("cost")},
          {QStringLiteral("value"), tool->extraUsageSpent()},
          {QStringLiteral("available"), true},
          {QStringLiteral("unit"), currency},
          {QStringLiteral("currency"), currency},
          {QStringLiteral("window"), QStringLiteral("current")},
          {QStringLiteral("semantic"), QStringLiteral("interval_total")},
          {QStringLiteral("source"), QStringLiteral("browser_sync")}});
      row.insert(QStringLiteral("_spendMetrics"), spendMetrics);
    }
    if (!actualCosts.isEmpty()) {
      row.insert(QStringLiteral("currency"), actualCosts.firstKey());
      row.insert(QStringLiteral("costAvailable"), true);
      row.insert(QStringLiteral("costValue"), actualCosts.constBegin().value());
      row.insert(QStringLiteral("costSource"), QStringLiteral("browser_sync"));
    }
  }
  return row;
}

QVariantMap DailyStateModel::finalizeRow(QVariantMap row,
                                         int sourceOrder) const {
  const bool actual = row.value(QStringLiteral("hasActualData")).toBool();
  const bool estimated = row.value(QStringLiteral("hasEstimatedData")).toBool();
  const bool balance = row.value(QStringLiteral("hasBalance")).toBool();
  const bool connectivity =
      row.value(QStringLiteral("connectivityOnly")).toBool();
  row.insert(QStringLiteral("hasUsefulData"), actual || estimated || balance);
  row.insert(QStringLiteral("qualityClass"),
             balance        ? QStringLiteral("balance")
             : actual       ? QStringLiteral("actual")
             : estimated    ? QStringLiteral("estimated")
             : connectivity ? QStringLiteral("connectivity_only")
                            : QStringLiteral("unavailable"));

  int priority = 10;
  QString severity = QStringLiteral("none");
  QString reason = QStringLiteral("none");
  const QString readiness =
      row.value(QStringLiteral("readinessState")).toString();
  const QString error = row.value(QStringLiteral("lastErrorKind")).toString();
  const bool stale =
      row.value(QStringLiteral("freshnessState")) == QLatin1String("stale") ||
      error == QLatin1String("stale");
  const bool hasRemaining =
      row.value(QStringLiteral("percentRemainingAvailable")).toBool();
  const double remaining =
      row.value(QStringLiteral("percentRemaining")).toDouble();
  const double used = row.value(QStringLiteral("percentUsed")).toDouble();
  const bool hasBudget = row.value(QStringLiteral("budgetAvailable")).toBool();
  const double budget =
      row.value(QStringLiteral("budgetPercentUsed")).toDouble();
  const QString action = row.value(QStringLiteral("nextActionKey")).toString();
  const bool needsInput = action == QLatin1String("sign_in") ||
                          action == QLatin1String("add_credentials") ||
                          action == QLatin1String("replace_credentials") ||
                          action == QLatin1String("grant_read_only_permission") ||
                          action == QLatin1String("complete_configuration");
  if ((!stale || needsInput) && (readiness == QLatin1String("failed") ||
                 readiness == QLatin1String("needs_configuration") ||
                 readiness == QLatin1String("unavailable_locally") ||
                 readiness == QLatin1String("degraded"))) {
    priority = 1;
    severity = QStringLiteral("critical");
    reason = error.isEmpty() ? readiness : error;
  } else if (!stale && hasRemaining && remaining <= 0.0) {
    priority = 2;
    severity = QStringLiteral("critical");
    reason = QStringLiteral("quota_exhausted");
  } else if (!stale && hasRemaining &&
             remaining <= 100.0 - m_criticalThreshold) {
    priority = 3;
    severity = QStringLiteral("critical");
    reason = QStringLiteral("quota_critical");
  } else if (!stale && hasBudget && budget >= 100.0) {
    priority = 4;
    severity = QStringLiteral("critical");
    reason = QStringLiteral("budget_critical");
  } else if (stale) {
    priority = 6;
    severity = QStringLiteral("warning");
    reason = QStringLiteral("stale_data");
  } else if (!stale &&
             ((row.value(QStringLiteral("percentUsedAvailable")).toBool() &&
               used >= m_warningThreshold) ||
              (hasBudget && budget >= m_warningThreshold))) {
    priority = 7;
    severity = QStringLiteral("warning");
    reason = hasBudget && budget >= m_warningThreshold
                 ? QStringLiteral("budget_warning")
                 : QStringLiteral("quota_warning");
  } else if (readiness == QLatin1String("ready_to_verify")) {
    priority = 8;
    severity = QStringLiteral("info");
    reason = QStringLiteral("ready_to_verify");
  }
  if (reason.startsWith(QLatin1String("quota_"))) {
    row.insert(QStringLiteral("nextActionKey"), QStringLiteral("review_quota"));
    row.insert(QStringLiteral("nextActionText"),
               i18n("Review the quota and its reset time."));
  } else if (reason.startsWith(QLatin1String("budget_"))) {
    row.insert(QStringLiteral("nextActionKey"),
               QStringLiteral("open_source_settings"));
    row.insert(QStringLiteral("nextActionText"),
               i18n("Review the source settings and budget."));
  } else if (reason == QLatin1String("stale_data") &&
             (action.isEmpty() || action == QLatin1String("none") ||
              action == QLatin1String("refresh_stale_data"))) {
    row.insert(QStringLiteral("nextActionKey"),
               QStringLiteral("refresh_stale_data"));
    row.insert(QStringLiteral("nextActionText"),
               i18n("Refresh this source's stale data."));
  }
  row.insert(QStringLiteral("attentionSeverity"), severity);
  row.insert(QStringLiteral("attentionReasonKey"), reason);
  row.insert(QStringLiteral("_priority"), priority);
  row.insert(QStringLiteral("_sourceOrder"), sourceOrder);
  return row;
}

QVariantMap
DailyStateModel::buildSummary(const QList<QVariantMap> &rows) const {
  QVariantMap summary{
      {QStringLiteral("enabledSourceCount"), rows.size()},
      {QStringLiteral("reportingUsefulSourceCount"), 0},
      {QStringLiteral("actualSourceCount"), 0},
      {QStringLiteral("estimatedSourceCount"), 0},
      {QStringLiteral("balanceSourceCount"), 0},
      {QStringLiteral("connectivityOnlySourceCount"), 0},
      {QStringLiteral("attentionSourceCount"), 0},
      {QStringLiteral("staleSourceCount"), 0},
      {QStringLiteral("highestSeverity"), QStringLiteral("none")},
      {QStringLiteral("mostUrgentSourceId"), QString()},
      {QStringLiteral("mostUrgentSource"), QVariantMap()},
      {QStringLiteral("lowestRemainingQuota"), QVariantMap()},
      {QStringLiteral("nearestReset"), QVariantMap()},
      {QStringLiteral("lowestActualRemainingQuota"), QVariantMap()},
      {QStringLiteral("nearestActualReset"), QVariantMap()},
      {QStringLiteral("spendGroups"), QVariantList()},
      {QStringLiteral("fixedSubscriptionFees"), QVariantMap()},
      {QStringLiteral("remainingRequests"), QVariantMap()},
      {QStringLiteral("lastAggregateRefreshCompletion"), QDateTime()}};
  QVariantMap fixedFees;
  QVariantList fixedFeeRanges;
  QVariantMap lowestQuota;
  QVariantMap nearestReset;
  QVariantMap lowestActualQuota;
  QVariantMap nearestActualReset;
  QVariantMap remainingRequests;
  QVariantList spendRows;
  QDateTime lastCompletion;
  int highestSeverity = 0;
  for (const QVariantMap &row : rows) {
    const auto increment = [&summary](const QString &key) {
      summary.insert(key, summary.value(key).toInt() + 1);
    };
    if (row.value(QStringLiteral("hasUsefulData")).toBool())
      increment(QStringLiteral("reportingUsefulSourceCount"));
    if (row.value(QStringLiteral("hasActualData")).toBool())
      increment(QStringLiteral("actualSourceCount"));
    if (row.value(QStringLiteral("hasEstimatedData")).toBool())
      increment(QStringLiteral("estimatedSourceCount"));
    if (row.value(QStringLiteral("hasBalance")).toBool())
      increment(QStringLiteral("balanceSourceCount"));
    if (row.value(QStringLiteral("connectivityOnly")).toBool())
      increment(QStringLiteral("connectivityOnlySourceCount"));
    if (row.value(QStringLiteral("attentionSeverity")) != QLatin1String("none"))
      increment(QStringLiteral("attentionSourceCount"));
    if (row.value(QStringLiteral("freshnessState")) == QLatin1String("stale"))
      increment(QStringLiteral("staleSourceCount"));
    const int severity =
        severityRank(row.value(QStringLiteral("attentionSeverity")).toString());
    if (severity > highestSeverity) {
      highestSeverity = severity;
      summary.insert(QStringLiteral("highestSeverity"),
                     row.value(QStringLiteral("attentionSeverity")));
    }
    spendRows.append(row);
    if (!row.value(QStringLiteral("_fixedFeeRange")).toMap().isEmpty())
      fixedFeeRanges.append(row.value(QStringLiteral("_fixedFeeRange")));
    mergeCurrencies(fixedFees, row.value(QStringLiteral("_fixedFees")).toMap());
    if (row.value(QStringLiteral("sourceKind")) == QLatin1String("provider")) {
      const QVariantMap candidate =
          row.value(QStringLiteral("_remainingRequests")).toMap();
      if (!candidate.isEmpty() &&
          (remainingRequests.isEmpty() ||
           candidate.value(QStringLiteral("value")).toDouble() <
               remainingRequests.value(QStringLiteral("value")).toDouble())) {
        remainingRequests = candidate;
        remainingRequests.insert(QStringLiteral("stableId"),
                                 row.value(QStringLiteral("stableId")));
        remainingRequests.insert(QStringLiteral("displayName"),
                                 row.value(QStringLiteral("displayName")));
      }
    }
    if (row.value(QStringLiteral("percentRemainingAvailable")).toBool()) {
      QVariantMap candidate{
          {QStringLiteral("stableId"), row.value(QStringLiteral("stableId"))},
          {QStringLiteral("displayName"),
           row.value(QStringLiteral("displayName"))},
          {QStringLiteral("window"), row.value(QStringLiteral("_quotaWindow"))},
          {QStringLiteral("percentRemaining"),
           row.value(QStringLiteral("percentRemaining"))},
          {QStringLiteral("resetAt"), row.value(QStringLiteral("resetAt"))}};
      if (betterQuota(candidate, lowestQuota))
        lowestQuota = candidate;
    }
    QVariantMap actualQuota = row.value(QStringLiteral("_actualQuota")).toMap();
    if (!actualQuota.isEmpty()) {
      actualQuota.insert(QStringLiteral("stableId"),
                         row.value(QStringLiteral("stableId")));
      actualQuota.insert(QStringLiteral("displayName"),
                         row.value(QStringLiteral("displayName")));
      if (betterQuota(actualQuota, lowestActualQuota))
        lowestActualQuota = actualQuota;
    }
    for (const QVariant &value :
         row.value(QStringLiteral("quotaWindows")).toList()) {
      QVariantMap candidate = value.toMap();
      if (candidate.value(QStringLiteral("sourceClass")) !=
          QLatin1String("actual"))
        continue;
      const QDateTime reset =
          asDateTime(candidate.value(QStringLiteral("resetAt")));
      if (!reset.isValid() || reset <= m_presentationTime)
        continue;
      candidate.insert(QStringLiteral("stableId"),
                       row.value(QStringLiteral("stableId")));
      candidate.insert(QStringLiteral("displayName"),
                       row.value(QStringLiteral("displayName")));
      const QDateTime current =
          asDateTime(nearestActualReset.value(QStringLiteral("resetAt")));
      if (!current.isValid() || reset < current)
        nearestActualReset = candidate;
    }
    const QDateTime resetAt = asDateTime(row.value(QStringLiteral("resetAt")));
    if (row.value(QStringLiteral("resetAtAvailable")).toBool() &&
        (!asDateTime(nearestReset.value(QStringLiteral("resetAt"))).isValid() ||
         resetAt < asDateTime(nearestReset.value(QStringLiteral("resetAt"))))) {
      nearestReset = {
          {QStringLiteral("stableId"), row.value(QStringLiteral("stableId"))},
          {QStringLiteral("displayName"),
           row.value(QStringLiteral("displayName"))},
          {QStringLiteral("window"), row.value(QStringLiteral("_quotaWindow"))},
          {QStringLiteral("resetAt"), resetAt}};
    }
    const QDateTime completion =
        asDateTime(row.value(QStringLiteral("lastSuccess")));
    if (completion.isValid() &&
        (!lastCompletion.isValid() || completion > lastCompletion))
      lastCompletion = completion;
  }
  if (!rows.isEmpty() && rows.first().value(QStringLiteral(
                             "attentionSeverity")) != QLatin1String("none")) {
    summary.insert(QStringLiteral("mostUrgentSourceId"),
                   rows.first().value(QStringLiteral("stableId")));
    summary.insert(QStringLiteral("mostUrgentSource"), publicRow(rows.first()));
  }
  summary.insert(QStringLiteral("lowestRemainingQuota"), lowestQuota);
  summary.insert(QStringLiteral("nearestReset"), nearestReset);
  summary.insert(QStringLiteral("lowestActualRemainingQuota"),
                 lowestActualQuota);
  summary.insert(QStringLiteral("nearestActualReset"), nearestActualReset);
  summary.insert(QStringLiteral("spendGroups"),
                 spendGroupsForRows(spendRows));
  summary.insert(QStringLiteral("fixedSubscriptionFees"), fixedFees);
  summary.insert(QStringLiteral("fixedSubscriptionFeeRanges"), fixedFeeRanges);
  summary.insert(QStringLiteral("remainingRequests"), remainingRequests);
  summary.insert(QStringLiteral("lastAggregateRefreshCompletion"),
                 lastCompletion);
  return summary;
}

void DailyStateModel::connectProvider(const QString &stableId,
                                      ProviderBackend *backend) {
  const auto update = [this, stableId]() { scheduleRebuild(stableId); };
  connect(backend, &ProviderBackend::connectedChanged, this, update);
  connect(backend, &ProviderBackend::loadingChanged, this, update);
  connect(backend, &ProviderBackend::errorChanged, this, update);
  connect(backend, &ProviderBackend::stateChanged, this, update);
  connect(backend, &ProviderBackend::dataUpdated, this, update);
  connect(backend, &ProviderBackend::metricsChanged, this, update);
  connect(backend, &ProviderBackend::budgetChanged, this, update);
  connect(backend, &QObject::destroyed, this, [this, stableId]() {
    m_providerBackends.remove(stableId);
    scheduleRebuild(stableId);
  });
}

void DailyStateModel::connectTool(const QString &stableId,
                                  SubscriptionToolBackend *backend) {
  const auto update = [this, stableId]() { scheduleRebuild(stableId); };
  connect(backend, &SubscriptionToolBackend::enabledChanged, this, update);
  connect(backend, &SubscriptionToolBackend::installedChanged, this, update);
  connect(backend, &SubscriptionToolBackend::usageUpdated, this, update);
  connect(backend, &SubscriptionToolBackend::usageLimitChanged, this, update);
  connect(backend, &SubscriptionToolBackend::syncStatusChanged, this, update);
  connect(backend, &SubscriptionToolBackend::quotaWindowsChanged, this, update);
  connect(backend, &SubscriptionToolBackend::planTierChanged, this, update);
  connect(backend, &QObject::destroyed, this, [this, stableId]() {
    m_toolBackends.remove(stableId);
    scheduleRebuild(stableId);
  });
}

void DailyStateModel::scheduleRebuild(const QString &changedSourceId) {
  m_rebuildPending = true;
  if (!changedSourceId.isEmpty())
    m_pendingChangedSources.insert(changedSourceId);
  if (!m_rebuildTimer.isActive())
    m_rebuildTimer.start();
}

void DailyStateModel::ensureCurrent() const {
  if (m_rebuildPending)
    const_cast<DailyStateModel *>(this)->rebuildInternal(true);
}

void DailyStateModel::rebuild() {
  rebuildInternal(false);
}

void DailyStateModel::rebuildInternal(bool deferSignals) {
  if (m_rebuildTimer.isActive())
    m_rebuildTimer.stop();
  m_rebuildPending = false;
  QSet<QString> changedSources;
  changedSources.swap(m_pendingChangedSources);
  if (!m_clockInjected)
    m_presentationTime = QDateTime::currentDateTimeUtc();
  QList<QVariantMap> rows;
  if (m_readinessModel) {
    for (int sourceOrder = 0; sourceOrder < m_readinessModel->rowCount();
         ++sourceOrder) {
      const QModelIndex sourceIndex = m_readinessModel->index(sourceOrder);
      if (!m_readinessModel
               ->data(sourceIndex, SourceReadinessModel::EnabledRole)
               .toBool())
        continue;
      const QString stableId =
          m_readinessModel
              ->data(sourceIndex, SourceReadinessModel::StableIdRole)
              .toString();
      const QVariantMap readiness = m_readinessModel->source(stableId);
      rows.append(buildRow(readiness, sourceOrder));
    }
  }
  std::stable_sort(
      rows.begin(), rows.end(),
      [](const QVariantMap &left, const QVariantMap &right) {
        const int leftPriority =
            left.value(QStringLiteral("_priority")).toInt();
        const int rightPriority =
            right.value(QStringLiteral("_priority")).toInt();
        if (leftPriority != rightPriority)
          return leftPriority < rightPriority;
        const int leftQuality =
            qualityRank(left.value(QStringLiteral("qualityClass")).toString());
        const int rightQuality =
            qualityRank(right.value(QStringLiteral("qualityClass")).toString());
        if (leftQuality != rightQuality)
          return leftQuality < rightQuality;
        const double leftRemaining =
            left.value(QStringLiteral("percentRemainingAvailable")).toBool()
                ? left.value(QStringLiteral("percentRemaining")).toDouble()
                : 101.0;
        const double rightRemaining =
            right.value(QStringLiteral("percentRemainingAvailable")).toBool()
                ? right.value(QStringLiteral("percentRemaining")).toDouble()
                : 101.0;
        if (!qFuzzyCompare(leftRemaining + 1.0, rightRemaining + 1.0))
          return leftRemaining < rightRemaining;
        const QDateTime leftReset =
            asDateTime(left.value(QStringLiteral("resetAt")));
        const QDateTime rightReset =
            asDateTime(right.value(QStringLiteral("resetAt")));
        if (leftReset.isValid() != rightReset.isValid())
          return leftReset.isValid();
        if (leftReset.isValid() && leftReset != rightReset)
          return leftReset < rightReset;
        return left.value(QStringLiteral("_sourceOrder")).toInt() <
               right.value(QStringLiteral("_sourceOrder")).toInt();
      });
  const bool changedCount = rows.size() != m_rows.size();
  const QVariantMap nextSummary = buildSummary(rows);
  beginResetModel();
  m_rows = rows;
  m_summary = nextSummary;
  endResetModel();
  if (deferSignals) {
    m_deferredCountChanged |= changedCount;
    m_deferredChangedSources.unite(changedSources);
    if (!m_deferredNotifyPending) {
      m_deferredNotifyPending = true;
      QMetaObject::invokeMethod(
          this,
          [this]() {
            m_deferredNotifyPending = false;
            const bool emitCount = m_deferredCountChanged;
            m_deferredCountChanged = false;
            QSet<QString> sources;
            sources.swap(m_deferredChangedSources);
            if (emitCount)
              Q_EMIT countChanged();
            Q_EMIT summaryChanged();
            for (const QString &stableId : std::as_const(sources))
              Q_EMIT sourceChanged(stableId);
          },
          Qt::QueuedConnection);
    }
    return;
  }
  const bool emitCount = changedCount || m_deferredCountChanged;
  m_deferredCountChanged = false;
  changedSources.unite(m_deferredChangedSources);
  m_deferredChangedSources.clear();
  if (emitCount)
    Q_EMIT countChanged();
  Q_EMIT summaryChanged();
  for (const QString &stableId : std::as_const(changedSources))
    Q_EMIT sourceChanged(stableId);
}
