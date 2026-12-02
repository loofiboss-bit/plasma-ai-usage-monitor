#include <QtTest>

#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>

#include "costengine.h"
#include "providerpricingcatalog.h"
#include "subscriptionplancatalog.h"

class EnvVarGuard
{
public:
    explicit EnvVarGuard(const char *name)
        : m_name(name)
        , m_oldValue(qgetenv(name))
        , m_hadValue(!m_oldValue.isNull())
    {
    }

    ~EnvVarGuard()
    {
        if (m_hadValue) {
            qputenv(m_name.constData(), m_oldValue);
        } else {
            qunsetenv(m_name.constData());
        }
    }

private:
    QByteArray m_name;
    QByteArray m_oldValue;
    bool m_hadValue = false;
};

static bool writeCatalogFixture(
    const QString &source, const QString &destination,
    const QDateTime &hardExpiry = QDateTime::currentDateTimeUtc().addDays(1),
    const QDate &reviewed = QDate::currentDate())
{
    QFile fixture(source);
    if (!fixture.open(QIODevice::ReadOnly))
        return false;
    QByteArray data = fixture.readAll();
    data.replace("@REVIEWED_DATE@", reviewed.toString(Qt::ISODate).toLatin1());
    data.replace("@EXPIRY_DATE@", reviewed.addDays(1).toString(Qt::ISODate).toLatin1());
    data.replace("@HARD_EXPIRY@", hardExpiry.toString(Qt::ISODateWithMs).toLatin1());
    QFile catalog(destination);
    return catalog.open(QIODevice::WriteOnly) && catalog.write(data) == data.size();
}

class CatalogsTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void providerCatalogLoads();
    void decimalParsingPreservesValidationAndRounding();
    void pricingSchemaV7EstimatesWithoutFalsePrecision();
    void exactCacheWriteAndLifecycleFailuresAreUnavailable();
    void subscriptionCatalogLoads();
    void subscriptionFixturePreservesEvidencePrecision();
    void subscriptionEvidenceBoundaries();
    void staleCatalogDetection();
    void catalogExpiryIsRecheckedWithoutReloading();
    void invalidCatalogExposesStatus();
};

void CatalogsTest::decimalParsingPreservesValidationAndRounding()
{
    const auto estimate = [](const QString &amount, const QString &quantity = QStringLiteral("1")) {
        return CostEngine::estimate(
            {{QStringLiteral("currency"), QStringLiteral("USD")},
             {QStringLiteral("unit"), QStringLiteral("second")},
             {QStringLiteral("amount"), amount}},
            {{QStringLiteral("unitUsage"), QVariantMap{{QStringLiteral("second"), quantity}}}});
    };
    const QList<QPair<QString, QString>> valid{
        {QStringLiteral("1.1234567895"), QStringLiteral("1.12345679")},
        {QStringLiteral("1.1234567894999"), QStringLiteral("1.123456789")},
        {QStringLiteral("-1.1234567895"), QStringLiteral("-1.12345679")},
        {QStringLiteral("1e-6"), QStringLiteral("0.000001")},
        {QStringLiteral("  +.5  "), QStringLiteral("0.5")},
        {QStringLiteral("1\n.2"), QStringLiteral("1.2")},
    };
    for (const auto &[amount, expected] : valid) {
        const auto result = estimate(amount);
        QVERIFY2(result.value(QStringLiteral("available")).toBool(), qPrintable(amount));
        QCOMPARE(result.value(QStringLiteral("unroundedAmountText")).toString(), expected);
    }
    const QStringList invalid{
        QStringLiteral("1.1234567895x"), QString::fromUtf8("1.1234567895١"),
        QString::fromUtf8("١.٢"), QString::fromUtf8("１.２"),
        QStringLiteral("9223372036854775808"), QStringLiteral("-9223372036854775808"),
        QStringLiteral("1..2"),
        QStringLiteral("1\n\n.2"), QStringLiteral("1\r\n.2"),
    };
    for (const auto &amount : invalid) {
        QVERIFY2(!estimate(amount).value(QStringLiteral("available")).toBool(), qPrintable(amount));
    }
    QVERIFY(!estimate(QStringLiteral("1"), QStringLiteral("-1"))
                 .value(QStringLiteral("available")).toBool());
    QVERIFY(!estimate(QStringLiteral("9223372036854775807"))
                 .value(QStringLiteral("available")).toBool());
}

void CatalogsTest::pricingSchemaV7EstimatesWithoutFalsePrecision()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QVERIFY(writeCatalogFixture(QFINDTESTDATA("fixtures/catalog/provider-pricing-v7-test.json"),
                                dir.filePath(QStringLiteral("providers-v4.json"))));
    EnvVarGuard guard("AIUSAGE_MONITOR_CATALOG_DIR");
    qputenv("AIUSAGE_MONITOR_CATALOG_DIR", dir.path().toUtf8());

    ProviderPricingCatalog catalog;
    QVariantMap usage{{QStringLiteral("inputTokens"), 250000},
                      {QStringLiteral("cachedInputTokens"), 100000},
                      {QStringLiteral("outputTokens"), 10000},
                      {QStringLiteral("modality"), QStringLiteral("text")},
                      {QStringLiteral("serviceTier"), QStringLiteral("standard")}};
    QVariantMap estimate = catalog.estimateCost(QStringLiteral("fixture"), QStringLiteral("tiered"), usage);
    QVERIFY(estimate.value(QStringLiteral("complete")).toBool());
    QVERIFY(qAbs(estimate.value(QStringLiteral("amount")).toDouble() - 0.55) < 0.000001);
    QCOMPARE(estimate.value(QStringLiteral("currency")).toString(), QStringLiteral("USD"));

    usage.insert(QStringLiteral("serviceTier"), QStringLiteral("batch"));
    estimate = catalog.estimateCost(QStringLiteral("fixture"), QStringLiteral("tiered"), usage);
    QVERIFY(estimate.value(QStringLiteral("complete")).toBool());
    QVERIFY(qAbs(estimate.value(QStringLiteral("amount")).toDouble() - 0.28) < 0.000001);

    usage.insert(QStringLiteral("serviceTier"), QStringLiteral("standard"));
    usage.insert(QStringLiteral("additiveUsage"), QVariantMap{{QStringLiteral("search"), 2}});
    estimate = catalog.estimateCost(QStringLiteral("fixture"), QStringLiteral("tiered"), usage);
    QVERIFY(!estimate.value(QStringLiteral("complete")).toBool());
    QVERIFY(estimate.value(QStringLiteral("missingDimensions")).toStringList()
                .contains(QStringLiteral("allowanceConsumed:search")));

    usage.insert(QStringLiteral("allowanceConsumed"), QVariantMap{{QStringLiteral("search"), 1500}});
    estimate = catalog.estimateCost(QStringLiteral("fixture"), QStringLiteral("tiered"), usage);
    QVERIFY(estimate.value(QStringLiteral("complete")).toBool());
    QVERIFY(qAbs(estimate.value(QStringLiteral("amount")).toDouble() - 0.62) < 0.000001);

    const QVariantMap incomplete = catalog.estimateCost(
        QStringLiteral("fixture"), QStringLiteral("missing-cache"),
        QVariantMap{{QStringLiteral("inputTokens"), 1000},
                    {QStringLiteral("cachedInputTokens"), 500},
                    {QStringLiteral("outputTokens"), 100}});
    QVERIFY(!incomplete.value(QStringLiteral("complete")).toBool());
    QVERIFY(incomplete.value(QStringLiteral("missingDimensions")).toStringList()
                .contains(QStringLiteral("cachedInputRate")));
}

void CatalogsTest::exactCacheWriteAndLifecycleFailuresAreUnavailable()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QVERIFY(writeCatalogFixture(QFINDTESTDATA("fixtures/catalog/provider-pricing-v7-test.json"),
                                dir.filePath(QStringLiteral("providers-v4.json"))));
    EnvVarGuard guard("AIUSAGE_MONITOR_CATALOG_DIR");
    qputenv("AIUSAGE_MONITOR_CATALOG_DIR", dir.path().toUtf8());

    ProviderPricingCatalog catalog;
    const QVariantMap estimate = catalog.estimateCost(
        QStringLiteral("fixture"), QStringLiteral("metered"),
        QVariantMap{{QStringLiteral("inputTokens"), 1000000},
                    {QStringLiteral("cachedInputTokens"), 100000},
                    {QStringLiteral("cacheWriteTokens"), 50000},
                    {QStringLiteral("outputTokens"), 100000}});
    QVERIFY(estimate.value(QStringLiteral("available")).toBool());
    QCOMPARE(estimate.value(QStringLiteral("amountText")).toString(), QStringLiteral("3.05"));
    QVERIFY(estimate.value(QStringLiteral("components")).toList().size() >= 4);

    const QVariantMap retired = catalog.estimateCost(
        QStringLiteral("fixture"), QStringLiteral("retired"),
        QVariantMap{{QStringLiteral("inputTokens"), 1000},
                    {QStringLiteral("outputTokens"), 1000}});
    QVERIFY(!retired.value(QStringLiteral("available")).toBool());
    QVERIFY(retired.value(QStringLiteral("missingDimensions")).toStringList()
                .contains(QStringLiteral("pricing:retired")));

    const QVariantMap missingModality = catalog.estimateCost(
        QStringLiteral("fixture"), QStringLiteral("missing-modality"),
        QVariantMap{{QStringLiteral("inputTokens"), 1000},
                    {QStringLiteral("outputTokens"), 1000}});
    QVERIFY(!missingModality.value(QStringLiteral("available")).toBool());
    QVERIFY(missingModality.value(QStringLiteral("missingDimensions")).toStringList()
                .contains(QStringLiteral("modality")));

    QCOMPARE(catalog.model("fixture", "metered-alias").value("id").toString(),
             QStringLiteral("metered"));
    QVERIFY(catalog.pricing("fixture", "metered-other").isEmpty());
    QCOMPARE(catalog.effectiveModelIdAt("fixture", "deprecated", QDate(2026, 7, 23)),
             QStringLiteral("deprecated"));
    QCOMPARE(catalog.effectiveModelIdAt("fixture", "deprecated", QDate(2026, 7, 24)),
             QStringLiteral("metered"));
    QCOMPARE(catalog.effectiveModelIdAt("fixture", "retired", QDate(2026, 7, 23)),
             QStringLiteral("metered"));
    QCOMPARE(catalog.amountForModelUnit("fixture", "video", "video_second"), 0.4);
}

void CatalogsTest::providerCatalogLoads()
{
    const QString path = QFINDTESTDATA("../../package/contents/catalog/providers-v4.json");
    QVERIFY(!path.isEmpty());
    EnvVarGuard guard("AIUSAGE_MONITOR_CATALOG_DIR");
    qputenv("AIUSAGE_MONITOR_CATALOG_DIR", QFileInfo(path).absolutePath().toUtf8());
    ProviderPricingCatalog catalog;

    QVERIFY(catalog.isValid());
    QCOMPARE(catalog.schemaVersion(), 7);
    QVERIFY(QDate::fromString(catalog.catalogVersion(), QStringLiteral("yyyy.MM.dd")).isValid());
    QVERIFY(QDateTime::fromString(catalog.hardExpiresAt(), Qt::ISODate).isValid());
    QVERIFY(catalog.sequence() > 0);
    QCOMPARE(catalog.runtimeScraping(), false);
    for (const QVariant &item : catalog.reviewItems()) {
        QVERIFY(!item.toMap().value("key").toString().isEmpty());
        QVERIFY(item.toMap().contains("reviewReason"));
    }

    const QVariantList openAiModels = catalog.tokenModelsForProvider(QStringLiteral("openai"));
    QVERIFY(!openAiModels.isEmpty());
    const QVariantMap pricing = catalog.pricing("openai", openAiModels.first().toMap().value("id").toString());
    QCOMPARE(pricing.value("unit").toString(), QStringLiteral("1M_tokens"));
    QVERIFY(!pricing.value("sourceRefs").toList().isEmpty());
    const QVariantMap openAi = catalog.provider(QStringLiteral("openai"));
    QCOMPARE(openAi.value(QStringLiteral("stableId")).toString(), QStringLiteral("openai"));
    QVERIFY(openAi.value(QStringLiteral("capabilities")).toList().contains(QStringLiteral("cost")));
    QCOMPARE(openAi.value(QStringLiteral("supportedBudgetScopes")).toStringList(),
             QStringList({QStringLiteral("aggregate"), QStringLiteral("project"),
                          QStringLiteral("line_item")}));
    QVERIFY(!openAi.value(QStringLiteral("supportedBudgetScopes")).toStringList()
                 .contains(QStringLiteral("model")));
    QCOMPARE(openAi.value(QStringLiteral("budgetPolicyContractVersion")).toString(),
             QStringLiteral("budget-policy-v2"));
    QVERIFY(openAi.value(QStringLiteral("supportedBillingCycles")).toStringList()
                .contains(QStringLiteral("iso_week")));
    QVERIFY(QDate::fromString(openAi.value(QStringLiteral("capabilityReviewedAt")).toString(), Qt::ISODate).isValid());
    QVERIFY(QDate::fromString(openAi.value(QStringLiteral("capabilityReviewExpiresAt")).toString(), Qt::ISODate).isValid());

    const QVariantMap anthropic = catalog.provider(QStringLiteral("anthropic"));
    const QVariantMap anthropicAuth = anthropic.value(QStringLiteral("auth")).toMap();
    QCOMPARE(anthropic.value(QStringLiteral("monitoringLevel")).toString(),
             QStringLiteral("actual_usage_spend"));
    QCOMPARE(anthropicAuth.value(QStringLiteral("credentialSlots")).toStringList(),
             QStringList({QStringLiteral("anthropic"), QStringLiteral("anthropic_admin")}));
    QCOMPARE(anthropicAuth.value(QStringLiteral("acceptAnyCredentialSet")).toList().size(), 2);
    const QVariantMap capabilityCredentials =
        anthropicAuth.value(QStringLiteral("capabilityCredentialSets")).toMap();
    QVERIFY(capabilityCredentials.contains(QStringLiteral("connectivity")));
    QVERIFY(capabilityCredentials.contains(QStringLiteral("usage")));
    QVERIFY(capabilityCredentials.contains(QStringLiteral("cost")));
    QCOMPARE(anthropic.value(QStringLiteral("safeRefresh")).toMap()
                 .value(QStringLiteral("minimumIntervalSeconds")).toInt(), 300);
    QCOMPARE(anthropic.value(QStringLiteral("supportedBudgetScopes")).toStringList(),
             QStringList({QStringLiteral("aggregate"), QStringLiteral("workspace"),
                          QStringLiteral("model"), QStringLiteral("service_tier"),
                          QStringLiteral("line_item")}));

    const QVariantMap liteLlm = catalog.provider(QStringLiteral("litellm"));
    QCOMPARE(liteLlm.value(QStringLiteral("supportedBudgetScopes")).toStringList(),
             QStringList({QStringLiteral("aggregate")}));
}

void CatalogsTest::subscriptionCatalogLoads()
{
    const QString path = QFINDTESTDATA("../../package/contents/catalog/subscriptions-v1.json");
    QVERIFY(!path.isEmpty());
    EnvVarGuard guard("AIUSAGE_MONITOR_CATALOG_DIR");
    qputenv("AIUSAGE_MONITOR_CATALOG_DIR", QFileInfo(path).absolutePath().toUtf8());
    SubscriptionPlanCatalog catalog;

    QVERIFY(catalog.isValid());
    QCOMPARE(catalog.schemaVersion(), 1);
    QVERIFY(QDate::fromString(catalog.catalogVersion(), QStringLiteral("yyyy.MM.dd")).isValid());
    QCOMPARE(catalog.runtimeScraping(), false);
    for (const QString &tool : {QStringLiteral("claude-code"), QStringLiteral("codex-cli"),
                               QStringLiteral("github-copilot"), QStringLiteral("cursor"),
                               QStringLiteral("google-antigravity"), QStringLiteral("jetbrains-ai"),
                               QStringLiteral("windsurf")}) {
        const QStringList planIds = catalog.planIdsForTool(tool);
        QVERIFY2(!planIds.isEmpty(), qPrintable(tool));
        for (const QString &id : planIds) {
            const QString label = catalog.planLabelForId(tool, id);
            QVERIFY2(!label.isEmpty(), qPrintable(tool + QLatin1Char('/') + id));
            QCOMPARE(catalog.planIdForLabel(tool, label), id);
        }
    }

    QVERIFY(catalog.price("jetbrains-ai", "does-not-exist").isEmpty());
}

void CatalogsTest::subscriptionFixturePreservesEvidencePrecision()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QVERIFY(writeCatalogFixture(QFINDTESTDATA("fixtures/catalog/subscription-evidence-v1-test.json"),
                                dir.filePath(QStringLiteral("subscriptions-v1.json"))));
    EnvVarGuard guard("AIUSAGE_MONITOR_CATALOG_DIR");
    qputenv("AIUSAGE_MONITOR_CATALOG_DIR", dir.path().toUtf8());
    SubscriptionPlanCatalog catalog;

    QVERIFY(catalog.isValid());
    QCOMPARE(catalog.manualReviewCount(), 1);
    QCOMPARE(catalog.sourceConflictCount(), 1);
    const QVariantList reviewItems = catalog.reviewItems();
    QCOMPARE(reviewItems.size(), 1);
    QCOMPARE(reviewItems.first().toMap().value("sourceConflictReason").toString(),
             QStringLiteral("Fixture conflict"));

    const QVariantMap price = catalog.price("fixture", "Standard");
    QVERIFY(price.value("available").toBool());
    QCOMPARE(price.value("amount").toDouble(), 25.0);
    QCOMPARE(price.value("precision").toString(), QStringLiteral("official_exact"));

    const QVariantList quotas = catalog.quotaWindows("fixture", "standard");
    QCOMPARE(quotas.size(), 1);
    const QVariantMap quota = quotas.first().toMap();
    QVERIFY(quota.value("available").toBool());
    QCOMPARE(quota.value("precision").toString(), QStringLiteral("official_qualitative"));
    QVERIFY(!quota.contains("limit"));

    const QVariantList credits = catalog.billingModeQuotaWindows("fixture", "usage");
    QCOMPARE(credits.size(), 1);
    QVERIFY(credits.first().toMap().value("available").toBool());
    QCOMPARE(credits.first().toMap().value("creditUsdValue").toDouble(), 0.01);
}

void CatalogsTest::subscriptionEvidenceBoundaries() {
  const QDate day(2026, 9, 7);
  QVariantMap evidence{
      {"reviewedAt", "2026-09-05"},
      {"effectiveFrom", "2026-09-01"},
      {"expiresAt", "2026-10-05"},
      {"sourceRefs",
       QVariantList{QVariantMap{{"label", "Official"},
                                {"url", "https://example.com/pricing"},
                                {"reviewedAt", "2026-09-05"}}}}};
  QVariantMap entry{{"rangeMin", 10},
                    {"rangeMax", 20},
                    {"precision", "official_range"},
                    {"evidence", evidence}};
  auto result = SubscriptionPlanCatalog::evaluateEvidence(entry, day);
  QVERIFY(result.value("available").toBool());
  QVERIFY(!result.contains("amount"));
  QCOMPARE(result.value("precision").toString(), QStringLiteral("official_range"));
  QCOMPARE(result.value("rangeMin").toInt(), 10);
  QCOMPARE(result.value("rangeMax").toInt(), 20);
  QVERIFY(SubscriptionPlanCatalog::evaluateEvidence(entry, QDate(2026, 10, 5))
              .value("available")
              .toBool());
  result = SubscriptionPlanCatalog::evaluateEvidence(entry, QDate(2026, 10, 6));
  QCOMPARE(result.value("evidenceState").toString(), QStringLiteral("expired"));
  QVERIFY(!result.contains("rangeMin"));
  // 90-day hard expiry with 30-day soft-stale review SLO:
  // Days 0..30 -> current, Days 31..90 -> stale (still available), Day 91+ -> expired.
  QVariantMap ninetyDayEvidence = evidence;
  ninetyDayEvidence.insert("expiresAt", "2026-12-04");
  QVariantMap ninetyDayEntry = entry;
  ninetyDayEntry.insert("evidence", ninetyDayEvidence);
  auto freshResult = SubscriptionPlanCatalog::evaluateEvidence(ninetyDayEntry, QDate(2026, 10, 5));
  QCOMPARE(freshResult.value("evidenceState").toString(), QStringLiteral("current"));
  QVERIFY(!freshResult.value("stale").toBool());
  QVERIFY(freshResult.value("available").toBool());
  auto staleResult = SubscriptionPlanCatalog::evaluateEvidence(ninetyDayEntry, QDate(2026, 10, 6));
  QCOMPARE(staleResult.value("evidenceState").toString(), QStringLiteral("stale"));
  QVERIFY(staleResult.value("stale").toBool());
  QVERIFY(staleResult.value("available").toBool());
  QCOMPARE(staleResult.value("rangeMin").toInt(), 10);
  auto expiredResult = SubscriptionPlanCatalog::evaluateEvidence(ninetyDayEntry, QDate(2026, 12, 5));
  QCOMPARE(expiredResult.value("evidenceState").toString(), QStringLiteral("expired"));
  QVERIFY(!expiredResult.value("available").toBool());
  QVERIFY(!expiredResult.contains("rangeMin"));
  QCOMPARE(SubscriptionPlanCatalog::evaluateEvidence(entry, QDate(2026, 8, 31))
               .value("evidenceState")
               .toString(),
           QStringLiteral("not_yet_effective"));
  entry.remove("evidence");
  QVERIFY(!SubscriptionPlanCatalog::evaluateEvidence(entry, day)
               .value("available")
               .toBool());
  evidence.insert("expiresAt", "garbage");
  entry.insert("evidence", evidence);
  QCOMPARE(SubscriptionPlanCatalog::evaluateEvidence(entry, day)
               .value("evidenceState")
               .toString(),
           QStringLiteral("invalid"));
  evidence.insert("expiresAt", "2026-10-05");
  entry.insert("evidence", evidence);
  entry.insert("rangeMin", 21);
  QVERIFY(!SubscriptionPlanCatalog::evaluateEvidence(entry, day)
               .value("available")
               .toBool());
}

void CatalogsTest::staleCatalogDetection()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    EnvVarGuard guard("AIUSAGE_MONITOR_CATALOG_DIR");
    qputenv("AIUSAGE_MONITOR_CATALOG_DIR", dir.path().toUtf8());

    QVERIFY(writeCatalogFixture(QFINDTESTDATA("fixtures/catalog/provider-pricing-v7-test.json"),
                                dir.filePath(QStringLiteral("providers-v4.json")),
                                QDateTime::currentDateTimeUtc().addDays(1),
                                QDate::currentDate().addDays(-5)));

    ProviderPricingCatalog catalog;
    QVERIFY(catalog.isValid());
    QVERIFY(catalog.isStale(1));
    QVERIFY(catalog.estimatesAllowed());
}

void CatalogsTest::catalogExpiryIsRecheckedWithoutReloading()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    EnvVarGuard guard("AIUSAGE_MONITOR_CATALOG_DIR");
    qputenv("AIUSAGE_MONITOR_CATALOG_DIR", dir.path().toUtf8());
    const QDate reviewed = QDate::currentDate();
    const QDateTime before(reviewed, QTime(12, 0), QTimeZone::utc());
    const QDateTime stalePoint = before.addDays(45);
    const QDateTime expiresAt = before.addDays(90);
    QVERIFY(writeCatalogFixture(QFINDTESTDATA("fixtures/catalog/provider-pricing-v7-test.json"),
                                dir.filePath(QStringLiteral("providers-v4.json")), expiresAt, reviewed));

    ProviderPricingCatalog catalog;
    QVERIFY(catalog.isValid());
    QSignalSpy statusSpy(&catalog, &CatalogLoader::statusChanged);
    catalog.refreshStatus(before);
    QVERIFY(catalog.estimatesAllowed());
    QCOMPARE(catalog.verificationState(), QStringLiteral("packaged"));
    const auto estimate = [&catalog]() {
        return catalog.estimateCost("fixture", "metered", {{"inputTokens", 500}, {"outputTokens", 200}});
    };
    QVERIFY(estimate().value("available").toBool());
    catalog.refreshStatus(stalePoint);
    QVERIFY(catalog.estimatesAllowed());
    QCOMPARE(catalog.verificationState(), QStringLiteral("stale"));
    QVERIFY(estimate().value("available").toBool());
    catalog.refreshStatus(expiresAt);
    QVERIFY(!catalog.estimatesAllowed());
    QCOMPARE(catalog.verificationState(), QStringLiteral("expired"));
    const auto expiredEstimate = estimate();
    QVERIFY(!expiredEstimate.value("available").toBool());
    QVERIFY(expiredEstimate.value("missingDimensions").toStringList().contains("catalog:expired"));
    QVERIFY(statusSpy.count() >= 1);
    catalog.refreshStatus(before);
    QVERIFY(catalog.estimatesAllowed());
    QCOMPARE(catalog.verificationState(), QStringLiteral("packaged"));
}

void CatalogsTest::invalidCatalogExposesStatus()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    EnvVarGuard guard("AIUSAGE_MONITOR_CATALOG_DIR");
    qputenv("AIUSAGE_MONITOR_CATALOG_DIR", dir.path().toUtf8());

    QFile file(dir.filePath(QStringLiteral("subscriptions-v1.json")));
    QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Text));
    file.write(R"JSON({
        "schemaVersion": 99,
        "catalogVersion": "bad",
        "lastReviewed": "not-a-date",
        "runtimeScraping": true,
        "tools": []
    })JSON");
    file.close();

    SubscriptionPlanCatalog catalog;
    QVERIFY(!catalog.isValid());
    QVERIFY(catalog.diagnostics().size() >= 3);
}

QTEST_MAIN(CatalogsTest)
#include "test_catalogs.moc"
