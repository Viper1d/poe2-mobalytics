#include "backend.h"
#include "adblocker.h"

#include <QClipboard>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QVariantMap>
#include <algorithm>
#include <cmath>

namespace {

constexpr double kMinZoom = 0.5;
constexpr double kMaxZoom = 2.0;
constexpr double kZoomStep = 0.1;

double roundZoom(double value) {
    return std::round(std::clamp(value, kMinZoom, kMaxZoom) * 100.0) / 100.0;
}

bool ensurePrivateDir(const QString &path) {
    const QString cleaned = QDir::cleanPath(path);
    if (cleaned.isEmpty() || cleaned == ".")
        return false;
    QFileInfo info(cleaned);
    if (info.isSymLink())
        return false;
    if (!info.exists()) {
        if (!QDir().mkpath(cleaned))
            return false;
        info.refresh();
    }
    if (info.isSymLink() || !info.isDir())
        return false;
    return QFile::setPermissions(cleaned, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
}

} // namespace

Backend::Backend(const QString &stateFilePath, bool webEngineEnabled, const QString &initialUrl, QObject *parent)
    : QObject(parent),
      m_webEngineEnabled(webEngineEnabled) {
    const QString appData = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const QString appCache = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);

    if (stateFilePath.isEmpty()) {
        const QString base = appData.isEmpty() ? QDir::homePath() + "/.local/share/poe2-mobalytics" : appData;
        ensurePrivateDir(base);
        m_stateFilePath = base + "/state.json";
        m_storageDir = base + "/webengine";
        ensurePrivateDir(m_storageDir);
        m_cacheDir = (appCache.isEmpty() ? QDir::homePath() + "/.cache/poe2-mobalytics" : appCache) + "/webengine";
        ensurePrivateDir(m_cacheDir);
    } else {
        m_stateFilePath = stateFilePath;
        const QString dir = QFileInfo(stateFilePath).absolutePath();
        ensurePrivateDir(dir);
        m_storageDir = dir + "/webengine";
        m_cacheDir = dir + "/cache";
    }

    m_noticeTimer.setSingleShot(true);
    m_noticeTimer.setInterval(2600);
    connect(&m_noticeTimer, &QTimer::timeout, this, &Backend::clearNotice);

    loadState();

    const QUrl parsedInitial = initialUrl.isEmpty() ? QUrl() : normalizeUrl(initialUrl);
    m_initialUrl = parsedInitial.isValid() ? parsedInitial.toString() : homeUrl();
    m_currentUrl = m_initialUrl;
}

bool Backend::hostMatches(const QString &host, const QString &domain) {
    const QString h = host.toLower();
    const QString d = domain.toLower();
    return h == d || h.endsWith("." + d);
}

QString Backend::safeHex(const QColor &color, const QString &fallback) {
    if (!color.isValid())
        return fallback;
    const QString hex = color.name(QColor::HexRgb).toLower();
    static const QRegularExpression re("^#[0-9a-f]{6}$");
    return re.match(hex).hasMatch() ? hex : fallback;
}

QString Backend::displayHost() const {
    const QUrl url(m_currentUrl);
    if (!url.isValid() || url.host().isEmpty())
        return QStringLiteral("mobalytics.gg");
    return url.host();
}

bool Backend::currentBookmarked() const {
    return isBookmarked(m_currentUrl);
}

void Backend::reportUrl(const QUrl &url) {
    if (!url.isValid())
        return;
    const QString next = url.toString();
    if (next == m_currentUrl)
        return;
    const bool wasBookmarked = currentBookmarked();
    m_currentUrl = next;
    emit currentUrlChanged();
    if (wasBookmarked != currentBookmarked())
        emit bookmarksChanged();
}

void Backend::reportTitle(const QString &title) {
    const QString cleaned = title.trimmed();
    if (cleaned == m_pageTitle)
        return;
    m_pageTitle = cleaned;
    emit pageTitleChanged();
}

void Backend::setCanGoBack(bool value) {
    if (m_canGoBack == value)
        return;
    m_canGoBack = value;
    emit canGoBackChanged();
}

void Backend::setCanGoForward(bool value) {
    if (m_canGoForward == value)
        return;
    m_canGoForward = value;
    emit canGoForwardChanged();
}

void Backend::setLoading(bool value) {
    if (m_loading == value)
        return;
    m_loading = value;
    emit loadingChanged();
}

void Backend::setLoadProgress(int value) {
    const int clamped = std::clamp(value, 0, 100);
    if (m_loadProgress == clamped)
        return;
    m_loadProgress = clamped;
    emit loadProgressChanged();
}

void Backend::reportLoadError(const QString &message) {
    const QString cleaned = message.trimmed();
    if (cleaned.isEmpty()) {
        clearLoadError();
        return;
    }
    m_loadErrorKind = LoadErrorKind::Raw;
    m_loadErrorArg = cleaned;
    updateLoadError();
}

void Backend::reportInvalidAddressError() {
    m_loadErrorKind = LoadErrorKind::InvalidAddress;
    m_loadErrorArg.clear();
    updateLoadError();
}

void Backend::reportLoadFailed(const QString &errorString, const QUrl &url) {
    const QString cleaned = errorString.trimmed();
    if (!cleaned.isEmpty()) {
        m_loadErrorKind = LoadErrorKind::Raw;
        m_loadErrorArg = cleaned;
    } else {
        m_loadErrorKind = LoadErrorKind::CouldNotLoadUrl;
        m_loadErrorArg = url.toString();
    }
    updateLoadError();
}

void Backend::clearLoadError() {
    m_loadErrorKind = LoadErrorKind::None;
    m_loadErrorArg.clear();
    updateLoadError();
}

void Backend::retranslate() {
    updateLoadError();
}

void Backend::updateLoadError() {
    QString next;
    switch (m_loadErrorKind) {
    case LoadErrorKind::None:
        break;
    case LoadErrorKind::Raw:
        next = m_loadErrorArg;
        break;
    case LoadErrorKind::InvalidAddress:
        next = tr("Enter a valid http or https address");
        break;
    case LoadErrorKind::CouldNotLoadUrl:
        next = tr("Could not load %1").arg(m_loadErrorArg);
        break;
    }
    if (m_loadError == next)
        return;
    m_loadError = next;
    emit loadErrorChanged();
}

QUrl Backend::normalizeUrl(const QString &input) const {
    const QString trimmed = input.trimmed();
    if (trimmed.isEmpty())
        return {};
    static const QRegularExpression anyWhitespace("\\s");
    if (anyWhitespace.match(trimmed).hasMatch())
        return {};

    // Reject explicit non-http(s) schemes such as javascript:, file:, or data:.
    static const QRegularExpression schemeRe("^([a-zA-Z][a-zA-Z0-9+.-]*):");
    const auto schemeMatch = schemeRe.match(trimmed);
    if (schemeMatch.hasMatch()) {
        const QString scheme = schemeMatch.captured(1).toLower();
        if (scheme != "http" && scheme != "https")
            return {};
        const QUrl url(trimmed, QUrl::StrictMode);
        if (!url.isValid() || url.host().isEmpty())
            return {};
        return url;
    }

    // Bare paths starting with '/' stay on mobalytics.gg.
    if (trimmed.startsWith('/')) {
        const QUrl url("https://mobalytics.gg" + trimmed, QUrl::StrictMode);
        return url.isValid() ? url : QUrl();
    }

    // Require a dot or localhost for bare hostnames to avoid accidental search strings.
    const QString candidate = "https://" + trimmed;
    const QUrl url(candidate, QUrl::StrictMode);
    if (!url.isValid() || url.host().isEmpty()
        || (!url.host().contains('.') && url.host() != "localhost")) {
        return {};
    }
    return url;
}

bool Backend::isAllowedNavigation(const QUrl &url) const {
    if (!url.isValid())
        return false;
    const QString scheme = url.scheme().toLower();
    return scheme == "http" || scheme == "https";
}

bool Backend::isMobalyticsHost(const QUrl &url) const {
    return url.isValid() && hostMatches(url.host(), "mobalytics.gg");
}

bool Backend::isExternalHost(const QUrl &url) const {
    if (!url.isValid() || !isAllowedNavigation(url))
        return false;
    const QString host = url.host();
    if (host.isEmpty())
        return false;
    static const QStringList kInAppDomains{
        "mobalytics.gg",
        "cloudflare.com",
        "accounts.google.com",
        "discord.com",
        "pathofexile.com",
        "appleid.apple.com",
        "github.com",
        "twitch.tv",
    };
    for (const QString &domain : kInAppDomains) {
        if (hostMatches(host, domain))
            return false;
    }
    return true;
}

bool Backend::isBookmarked(const QString &url) const {
    const QString target = url.trimmed();
    for (const QVariant &entry : m_bookmarks) {
        if (entry.toMap().value("url").toString() == target)
            return true;
    }
    return false;
}

void Backend::toggleBookmark() {
    if (currentBookmarked()) {
        if (removeBookmark(m_currentUrl) && m_lastSaveOk)
            showNotice(tr("Removed bookmark"));
    } else {
        const QString title = m_pageTitle.isEmpty() ? displayHost() : m_pageTitle;
        if (addBookmark(title, m_currentUrl) && m_lastSaveOk)
            showNotice(tr("Bookmarked page"));
    }
}

bool Backend::addBookmark(const QString &title, const QString &url) {
    const QUrl normalized = normalizeUrl(url);
    if (!normalized.isValid())
        return false;
    const QString key = normalized.toString();
    if (isBookmarked(key))
        return false;
    const QString label = title.trimmed().isEmpty() ? normalized.host() : title.trimmed();
    m_bookmarks.append(QVariantMap{{"title", label}, {"url", key}});
    emit bookmarksChanged();
    persistState();
    return true;
}

bool Backend::removeBookmark(const QString &url) {
    const QString target = url.trimmed();
    for (int i = 0; i < m_bookmarks.size(); ++i) {
        if (m_bookmarks[i].toMap().value("url").toString() == target) {
            m_bookmarks.removeAt(i);
            emit bookmarksChanged();
            persistState();
            return true;
        }
    }
    return false;
}

void Backend::zoomIn() {
    const double next = roundZoom(m_zoomFactor + kZoomStep);
    if (qFuzzyCompare(next, m_zoomFactor))
        return;
    m_zoomFactor = next;
    emit zoomFactorChanged();
    if (persistState())
        showNotice(tr("Zoom %1%").arg(qRound(m_zoomFactor * 100)));
}

void Backend::zoomOut() {
    const double next = roundZoom(m_zoomFactor - kZoomStep);
    if (qFuzzyCompare(next, m_zoomFactor))
        return;
    m_zoomFactor = next;
    emit zoomFactorChanged();
    if (persistState())
        showNotice(tr("Zoom %1%").arg(qRound(m_zoomFactor * 100)));
}

void Backend::zoomReset() {
    if (qFuzzyCompare(m_zoomFactor, 1.0))
        return;
    m_zoomFactor = 1.0;
    emit zoomFactorChanged();
    if (persistState())
        showNotice(tr("Zoom 100%"));
}

void Backend::toggleToolbar() {
    setToolbarVisible(!m_toolbarVisible);
}

void Backend::setToolbarVisible(bool visible) {
    if (m_toolbarVisible == visible)
        return;
    m_toolbarVisible = visible;
    emit toolbarVisibleChanged();
    persistState();
}

void Backend::toggleSyncColorScheme() {
    m_syncColorScheme = !m_syncColorScheme;
    emit syncColorSchemeChanged();
    if (persistState())
        showNotice(m_syncColorScheme ? tr("Theme sync enabled") : tr("Theme sync disabled"));
}

void Backend::toggleAdBlock() {
    m_adBlockEnabled = !m_adBlockEnabled;
    emit adBlockEnabledChanged();
    if (persistState())
        showNotice(m_adBlockEnabled ? tr("Ad blocker enabled") : tr("Ad blocker disabled"));
}

void Backend::copyCurrentUrl() {
    if (auto *clipboard = QGuiApplication::clipboard()) {
        clipboard->setText(m_currentUrl);
        showNotice(tr("Copied URL"));
    }
}

bool Backend::openUrlExternally(const QUrl &url) {
    if (!isAllowedNavigation(url))
        return false;
    return QDesktopServices::openUrl(url);
}

void Backend::openCurrentInBrowser() {
    const QUrl url(m_currentUrl);
    if (openUrlExternally(url))
        showNotice(tr("Opened in browser"));
}

void Backend::clearNotice() {
    if (m_notice.isEmpty())
        return;
    m_notice.clear();
    emit noticeChanged();
}

bool Backend::persistState() {
    m_lastSaveOk = saveState();
    if (!m_lastSaveOk)
        showNotice(tr("Could not save settings"));
    return m_lastSaveOk;
}

void Backend::showNotice(const QString &message) {
    m_notice = message;
    emit noticeChanged();
    m_noticeTimer.start();
}

QString Backend::themeStyleScript(const QColor &background, const QColor &accent,
                                  const QColor &selection, bool light, bool enabled) const {
    if (!enabled) {
        return QStringLiteral(
            "(function(){"
            "var el=document.getElementById('omarchy-theme-bridge');"
            "if(el)el.remove();"
            "})();");
    }

    const QString bg = safeHex(background, light ? "#f5f5f5" : "#101112");
    const QString acc = safeHex(accent, "#e68e0d");
    const QString sel = safeHex(selection, light ? "#dcdcdc" : "#2a2c30");
    const QString scheme = light ? QStringLiteral("light") : QStringLiteral("dark");

    // Keep injected CSS minimal and scoped: only scrollbars, color-scheme, and
    // selection accent on mobalytics.gg, never touching Cloudflare checks or
    // overriding PoE 2 item rarity colors.
    const QString css = QStringLiteral(
        ":root{color-scheme:%1;}"
        "::-webkit-scrollbar{width:10px;height:10px;}"
        "::-webkit-scrollbar-track{background:%2;}"
        "::-webkit-scrollbar-thumb{background:%3;border:2px solid %2;}"
        "::-webkit-scrollbar-thumb:hover{background:%4;}"
        "::selection{background:%4;color:%2;}")
        .arg(scheme, bg, sel, acc);

    const QString escaped = QString(css).replace('\\', "\\\\").replace('\'', "\\'");
    return QStringLiteral(
        "(function(){"
        "var h=location.hostname.toLowerCase();"
        "if(h!=='mobalytics.gg'&&!h.endsWith('.mobalytics.gg'))return;"
        "if(document.getElementById('challenge-running')||document.getElementById('cf-wrapper')||document.querySelector('[name=\"cf-turnstile-response\"]'))return;"
        "var id='omarchy-theme-bridge';"
        "var el=document.getElementById(id);"
        "if(!el){el=document.createElement('style');el.id=id;(document.head||document.documentElement).appendChild(el);}"
        "el.textContent='%1';"
        "})();")
        .arg(escaped);
}

QString Backend::adBlockScript(bool enabled) const {
    return AdBlocker::cosmeticScript(enabled);
}

void Backend::loadState() {
    m_bookmarks = QVariantList{
        QVariantMap{{"title", QStringLiteral("PoE 2 Home")}, {"url", homeUrl()}}
    };

    QFile file(m_stateFilePath);
    if (!file.open(QIODevice::ReadOnly))
        return;

    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isObject())
        return;
    const QJsonObject obj = doc.object();

    if (const auto zoom = obj.value("zoomFactor"); zoom.isDouble())
        m_zoomFactor = roundZoom(zoom.toDouble(1.0));
    if (const auto bar = obj.value("toolbarVisible"); bar.isBool())
        m_toolbarVisible = bar.toBool(false);
    if (const auto sync = obj.value("syncColorScheme"); sync.isBool())
        m_syncColorScheme = sync.toBool(true);
    if (const auto adblock = obj.value("adBlockEnabled"); adblock.isBool())
        m_adBlockEnabled = adblock.toBool(true);

    if (const auto marks = obj.value("bookmarks"); marks.isArray()) {
        QVariantList loaded;
        for (const QJsonValue &item : marks.toArray()) {
            const QJsonObject map = item.toObject();
            const QUrl url = normalizeUrl(map.value("url").toString());
            if (!url.isValid())
                continue;
            const QString title = map.value("title").toString().trimmed();
            loaded.append(QVariantMap{
                {"title", title.isEmpty() ? url.host() : title},
                {"url", url.toString()}
            });
        }
        if (!loaded.isEmpty())
            m_bookmarks = loaded;
    }
}

bool Backend::saveState() const {
    if (m_stateFilePath.isEmpty())
        return false;
    QJsonArray marks;
    for (const QVariant &entry : m_bookmarks) {
        const QVariantMap map = entry.toMap();
        marks.append(QJsonObject{
            {"title", map.value("title").toString()},
            {"url", map.value("url").toString()}
        });
    }
    const QJsonObject root{
        {"zoomFactor", m_zoomFactor},
        {"toolbarVisible", m_toolbarVisible},
        {"syncColorScheme", m_syncColorScheme},
        {"adBlockEnabled", m_adBlockEnabled},
        {"bookmarks", marks},
    };
    QSaveFile file(m_stateFilePath);
    file.setDirectWriteFallback(false);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    const QByteArray payload = QJsonDocument(root).toJson(QJsonDocument::Indented);
    return file.write(payload) == payload.size() && file.commit();
}
