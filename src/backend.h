#pragma once

#include <QColor>
#include <QObject>
#include <QTimer>
#include <QUrl>
#include <QVariantList>

class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString homeUrl READ homeUrl CONSTANT)
    Q_PROPERTY(QString currentUrl READ currentUrl NOTIFY currentUrlChanged)
    Q_PROPERTY(QString pageTitle READ pageTitle NOTIFY pageTitleChanged)
    Q_PROPERTY(QString displayHost READ displayHost NOTIFY currentUrlChanged)
    Q_PROPERTY(bool canGoBack READ canGoBack WRITE setCanGoBack NOTIFY canGoBackChanged)
    Q_PROPERTY(bool canGoForward READ canGoForward WRITE setCanGoForward NOTIFY canGoForwardChanged)
    Q_PROPERTY(bool loading READ loading WRITE setLoading NOTIFY loadingChanged)
    Q_PROPERTY(int loadProgress READ loadProgress WRITE setLoadProgress NOTIFY loadProgressChanged)
    Q_PROPERTY(QString loadError READ loadError NOTIFY loadErrorChanged)
    Q_PROPERTY(double zoomFactor READ zoomFactor NOTIFY zoomFactorChanged)
    Q_PROPERTY(bool toolbarVisible READ toolbarVisible NOTIFY toolbarVisibleChanged)
    Q_PROPERTY(bool syncColorScheme READ syncColorScheme NOTIFY syncColorSchemeChanged)
    Q_PROPERTY(bool adBlockEnabled READ adBlockEnabled NOTIFY adBlockEnabledChanged)
    Q_PROPERTY(bool webEngineEnabled READ webEngineEnabled CONSTANT)
    Q_PROPERTY(QString storageDir READ storageDir CONSTANT)
    Q_PROPERTY(QString cacheDir READ cacheDir CONSTANT)
    Q_PROPERTY(QVariantList bookmarks READ bookmarks NOTIFY bookmarksChanged)
    Q_PROPERTY(bool currentBookmarked READ currentBookmarked NOTIFY bookmarksChanged)
    Q_PROPERTY(QString notice READ notice NOTIFY noticeChanged)
    Q_PROPERTY(QString initialUrl READ initialUrl CONSTANT)

public:
    static constexpr const char *kHomeUrl = "https://mobalytics.gg/poe-2";

    explicit Backend(const QString &stateFilePath = {}, bool webEngineEnabled = true,
                     const QString &initialUrl = {}, QObject *parent = nullptr);

    QString homeUrl() const { return QString::fromLatin1(kHomeUrl); }
    QString initialUrl() const { return m_initialUrl; }
    QString currentUrl() const { return m_currentUrl; }
    QString pageTitle() const { return m_pageTitle; }
    QString displayHost() const;
    bool canGoBack() const { return m_canGoBack; }
    bool canGoForward() const { return m_canGoForward; }
    bool loading() const { return m_loading; }
    int loadProgress() const { return m_loadProgress; }
    QString loadError() const { return m_loadError; }
    double zoomFactor() const { return m_zoomFactor; }
    bool toolbarVisible() const { return m_toolbarVisible; }
    bool syncColorScheme() const { return m_syncColorScheme; }
    bool adBlockEnabled() const { return m_adBlockEnabled; }
    bool webEngineEnabled() const { return m_webEngineEnabled; }
    QString storageDir() const { return m_storageDir; }
    QString cacheDir() const { return m_cacheDir; }
    QVariantList bookmarks() const { return m_bookmarks; }
    bool currentBookmarked() const;
    QString notice() const { return m_notice; }

    Q_INVOKABLE void reportUrl(const QUrl &url);
    Q_INVOKABLE void reportTitle(const QString &title);
    Q_INVOKABLE void setCanGoBack(bool value);
    Q_INVOKABLE void setCanGoForward(bool value);
    Q_INVOKABLE void setLoading(bool value);
    Q_INVOKABLE void setLoadProgress(int value);
    Q_INVOKABLE void reportLoadError(const QString &message);
    Q_INVOKABLE void reportInvalidAddressError();
    Q_INVOKABLE void reportLoadFailed(const QString &errorString, const QUrl &url);
    Q_INVOKABLE void clearLoadError();
    Q_INVOKABLE void retranslate();

    Q_INVOKABLE QUrl normalizeUrl(const QString &input) const;
    Q_INVOKABLE bool isAllowedNavigation(const QUrl &url) const;
    Q_INVOKABLE bool isExternalHost(const QUrl &url) const;
    Q_INVOKABLE bool isMobalyticsHost(const QUrl &url) const;

    Q_INVOKABLE void toggleBookmark();
    Q_INVOKABLE bool addBookmark(const QString &title, const QString &url);
    Q_INVOKABLE bool removeBookmark(const QString &url);
    Q_INVOKABLE bool isBookmarked(const QString &url) const;

    Q_INVOKABLE void zoomIn();
    Q_INVOKABLE void zoomOut();
    Q_INVOKABLE void zoomReset();
    Q_INVOKABLE void toggleToolbar();
    Q_INVOKABLE void setToolbarVisible(bool visible);
    Q_INVOKABLE void toggleSyncColorScheme();
    Q_INVOKABLE void toggleAdBlock();
    Q_INVOKABLE void copyCurrentUrl();
    Q_INVOKABLE bool openUrlExternally(const QUrl &url);
    Q_INVOKABLE void openCurrentInBrowser();
    Q_INVOKABLE void clearNotice();

    Q_INVOKABLE QString themeStyleScript(const QColor &background, const QColor &accent,
                                         const QColor &selection, bool light, bool enabled) const;
    Q_INVOKABLE QString adBlockScript(bool enabled) const;

signals:
    void currentUrlChanged();
    void pageTitleChanged();
    void canGoBackChanged();
    void canGoForwardChanged();
    void loadingChanged();
    void loadProgressChanged();
    void loadErrorChanged();
    void zoomFactorChanged();
    void toolbarVisibleChanged();
    void syncColorSchemeChanged();
    void adBlockEnabledChanged();
    void bookmarksChanged();
    void noticeChanged();

private:
    enum class LoadErrorKind {
        None,
        Raw,
        InvalidAddress,
        CouldNotLoadUrl,
    };

    void loadState();
    bool saveState() const;
    bool persistState();
    void updateLoadError();
    void showNotice(const QString &message);
    static bool hostMatches(const QString &host, const QString &domain);
    static QString safeHex(const QColor &color, const QString &fallback);

    QString m_stateFilePath;
    QString m_storageDir;
    QString m_cacheDir;
    bool m_webEngineEnabled = true;
    QString m_initialUrl;
    QString m_currentUrl;
    QString m_pageTitle;
    bool m_canGoBack = false;
    bool m_canGoForward = false;
    bool m_loading = false;
    int m_loadProgress = 0;
    LoadErrorKind m_loadErrorKind = LoadErrorKind::None;
    QString m_loadErrorArg;
    QString m_loadError;
    double m_zoomFactor = 1.0;
    bool m_toolbarVisible = false;
    bool m_syncColorScheme = true;
    bool m_adBlockEnabled = true;
    QVariantList m_bookmarks;
    bool m_lastSaveOk = true;
    QString m_notice;
    QTimer m_noticeTimer;
};
