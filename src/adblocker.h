#pragma once

#include <QSet>
#include <QString>
#include <QUrl>
#include <QtWebEngineCore/QWebEngineUrlRequestInterceptor>
#include <atomic>

// Thread-safe network-level ad and tracker blocker for Qt WebEngine.
// interceptRequest() runs on Chromium's IO thread, so the domain set is
// immutable after construction and the toggle uses std::atomic.
class AdBlocker : public QWebEngineUrlRequestInterceptor {
    Q_OBJECT

public:
    explicit AdBlocker(bool enabled = true, QObject *parent = nullptr);

    void setEnabled(bool enabled);
    bool isEnabled() const { return m_enabled.load(std::memory_order_relaxed); }

    void interceptRequest(QWebEngineUrlRequestInfo &info) override;

    static bool shouldBlockUrl(const QUrl &url);
    static QString cosmeticScript(bool enabled);

private:
    static const QSet<QString> &blockedDomains();
    static bool isProtectedHost(const QString &host);
    static bool matchesDomain(const QString &host, const QString &domain);

    std::atomic<bool> m_enabled{true};
};
