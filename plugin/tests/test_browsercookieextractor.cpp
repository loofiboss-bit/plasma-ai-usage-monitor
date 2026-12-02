#include <QtTest>

#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QScopeGuard>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>

#include <openssl/evp.h>

#include "browsercookieextractor.h"

namespace {
QByteArray encryptChromiumCookie(const QByteArray &plainText, const QString &password)
{
    unsigned char key[16] = {};
    const QByteArray pw = password.toUtf8();
    if (PKCS5_PBKDF2_HMAC_SHA1(pw.constData(), pw.size(),
                               reinterpret_cast<const unsigned char *>("saltysalt"),
                               9, 1, sizeof(key), key) != 1) {
        return {};
    }
    const unsigned char iv[16] = {' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ',
                                  ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' '};
    QByteArray out(plainText.size() + EVP_MAX_BLOCK_LENGTH, Qt::Uninitialized);
    int len1 = 0;
    int len2 = 0;
    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    if (!ctx) return {};
    const bool ok =
        EVP_EncryptInit_ex(ctx, EVP_aes_128_cbc(), nullptr, key, iv) == 1
        && EVP_EncryptUpdate(ctx, reinterpret_cast<unsigned char *>(out.data()), &len1,
                             reinterpret_cast<const unsigned char *>(plainText.constData()),
                             plainText.size()) == 1
        && EVP_EncryptFinal_ex(ctx, reinterpret_cast<unsigned char *>(out.data()) + len1, &len2) == 1;
    EVP_CIPHER_CTX_free(ctx);
    if (!ok) return {};
    out.truncate(len1 + len2);
    return QByteArrayLiteral("v11") + out;
}
} // namespace

class BrowserCookieExtractorTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void decryptChromiumV24StripsHostHashPrefix();
    void chromiumExpiresUtcUsesMicrosecondsAndIsolatesCacheByBrowserType();
};

void BrowserCookieExtractorTest::decryptChromiumV24StripsHostHashPrefix()
{
    const QString password = QStringLiteral("unit-test-secret");
    const QString host = QStringLiteral(".claude.ai");
    const QByteArray hostHash = QCryptographicHash::hash(host.toUtf8(), QCryptographicHash::Sha256);
    const QByteArray payload = hostHash + QByteArrayLiteral("session-token-v24");
    const QByteArray encryptedV24 = encryptChromiumCookie(payload, password);
    QVERIFY(!encryptedV24.isEmpty());

    QCOMPARE(BrowserCookieExtractor::decryptChromiumCookiePayload(encryptedV24, password, 24, host),
             QStringLiteral("session-token-v24"));
    // Wrong host_key must be rejected for v24+.
    QVERIFY(BrowserCookieExtractor::decryptChromiumCookiePayload(
                encryptedV24, password, 24, QStringLiteral(".chatgpt.com")).isEmpty());

    // Pre-v24 cookies have no 32-byte host hash prefix.
    const QByteArray encryptedV23 = encryptChromiumCookie(QByteArrayLiteral("legacy-token"), password);
    QCOMPARE(BrowserCookieExtractor::decryptChromiumCookiePayload(encryptedV23, password, 23, host),
             QStringLiteral("legacy-token"));
}

void BrowserCookieExtractorTest::chromiumExpiresUtcUsesMicrosecondsAndIsolatesCacheByBrowserType()
{
    QTemporaryDir tempHome;
    QVERIFY(tempHome.isValid());

    const QByteArray oldHome = qgetenv("HOME");
    const bool hadHome = !oldHome.isNull();
    const QByteArray oldChromePw = qgetenv("PLASMA_AI_MONITOR_CHROME_SAFE_STORAGE");
    const bool hadChromePw = !oldChromePw.isNull();
    const QByteArray oldChromiumPw = qgetenv("PLASMA_AI_MONITOR_CHROMIUM_SAFE_STORAGE");
    const bool hadChromiumPw = !oldChromiumPw.isNull();
    auto restoreEnv = qScopeGuard([&]() {
        if (hadHome) qputenv("HOME", oldHome); else qunsetenv("HOME");
        if (hadChromePw) qputenv("PLASMA_AI_MONITOR_CHROME_SAFE_STORAGE", oldChromePw);
        else qunsetenv("PLASMA_AI_MONITOR_CHROME_SAFE_STORAGE");
        if (hadChromiumPw) qputenv("PLASMA_AI_MONITOR_CHROMIUM_SAFE_STORAGE", oldChromiumPw);
        else qunsetenv("PLASMA_AI_MONITOR_CHROMIUM_SAFE_STORAGE");
    });

    qputenv("HOME", tempHome.path().toUtf8());
    qputenv("PLASMA_AI_MONITOR_CHROME_SAFE_STORAGE", "chrome-secret");
    qputenv("PLASMA_AI_MONITOR_CHROMIUM_SAFE_STORAGE", "chromium-secret");

    const auto createCookieDb = [](const QString &dirPath, const QString &password,
                                   const QString &activeVal) {
        QVERIFY(QDir().mkpath(dirPath));
        const QString dbPath = dirPath + QStringLiteral("/Cookies");
        const QString conn = QStringLiteral("cookie_test_") + QFileInfo(dirPath).fileName();
        {
            QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), conn);
            db.setDatabaseName(dbPath);
            QVERIFY(db.open());
            QSqlQuery q(db);
            QVERIFY(q.exec(QStringLiteral("CREATE TABLE meta(key TEXT PRIMARY KEY, value TEXT)")));
            QVERIFY(q.exec(QStringLiteral("INSERT INTO meta(key, value) VALUES('version', '24')")));
            QVERIFY(q.exec(QStringLiteral(
                "CREATE TABLE cookies(host_key TEXT, name TEXT, value TEXT, "
                "encrypted_value BLOB, expires_utc INTEGER)")));
            const qint64 nowMicros =
                (QDateTime::currentMSecsSinceEpoch() + 11644473600000LL) * 1000LL;
            const qint64 expiredMicros = nowMicros - 3600LL * 1000000LL;
            const qint64 futureMicros = nowMicros + 3600LL * 1000000LL;
            const QByteArray hash =
                QCryptographicHash::hash(QByteArrayLiteral(".claude.ai"), QCryptographicHash::Sha256);

            q.prepare(QStringLiteral(
                "INSERT INTO cookies(host_key, name, value, encrypted_value, expires_utc) "
                "VALUES('.claude.ai', ?, '', ?, ?)"));
            q.addBindValue(QStringLiteral("expired_session"));
            q.addBindValue(encryptChromiumCookie(hash + QByteArrayLiteral("stale-val"), password));
            q.addBindValue(expiredMicros);
            QVERIFY(q.exec());

            q.prepare(QStringLiteral(
                "INSERT INTO cookies(host_key, name, value, encrypted_value, expires_utc) "
                "VALUES('.claude.ai', ?, '', ?, ?)"));
            q.addBindValue(QStringLiteral("sessionKey"));
            q.addBindValue(encryptChromiumCookie(hash + activeVal.toUtf8(), password));
            q.addBindValue(futureMicros);
            QVERIFY(q.exec());
            db.close();
        }
        QSqlDatabase::removeDatabase(conn);
    };

    createCookieDb(tempHome.filePath(QStringLiteral(".config/google-chrome/Default")),
                   QStringLiteral("chrome-secret"), QStringLiteral("chrome-live-token"));
    createCookieDb(tempHome.filePath(QStringLiteral(".config/chromium/Default")),
                   QStringLiteral("chromium-secret"), QStringLiteral("chromium-live-token"));

    BrowserCookieExtractor extractor;
    extractor.setBrowserType(BrowserCookieExtractor::Chrome);
    QCOMPARE(extractor.getCookie(QStringLiteral(".claude.ai"), QStringLiteral("sessionKey")),
             QStringLiteral("chrome-live-token"));
    QVERIFY(extractor.getCookie(QStringLiteral(".claude.ai"), QStringLiteral("expired_session")).isEmpty());

    // Switching browserType must invalidate cached cookies and safe-storage password.
    extractor.setBrowserType(BrowserCookieExtractor::Chromium);
    QCOMPARE(extractor.getCookie(QStringLiteral(".claude.ai"), QStringLiteral("sessionKey")),
             QStringLiteral("chromium-live-token"));
}

QTEST_GUILESS_MAIN(BrowserCookieExtractorTest)
#include "test_browsercookieextractor.moc"
