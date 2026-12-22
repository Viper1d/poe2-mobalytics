#include "adblocker.h"

#include <QtWebEngineCore/QWebEngineUrlRequestInfo>

namespace {

bool isDomainOrSubdomain(const QString &host, const QString &domain) {
    return host == domain || host.endsWith("." + domain);
}

} // namespace

AdBlocker::AdBlocker(bool enabled, QObject *parent)
    : QWebEngineUrlRequestInterceptor(parent),
      m_enabled(enabled) {
    // Warm up the static set on the main thread before IO-thread calls begin.
    (void)blockedDomains();
}

void AdBlocker::setEnabled(bool enabled) {
    m_enabled.store(enabled, std::memory_order_relaxed);
}

bool AdBlocker::matchesDomain(const QString &host, const QString &domain) {
    return isDomainOrSubdomain(host, domain);
}

bool AdBlocker::isProtectedHost(const QString &host) {
    static const QStringList kProtected{
        QStringLiteral("mobalytics.gg"),
        QStringLiteral("cloudflare.com"),
        QStringLiteral("accounts.google.com"),
        QStringLiteral("discord.com"),
        QStringLiteral("pathofexile.com"),
        QStringLiteral("appleid.apple.com"),
        QStringLiteral("github.com"),
        QStringLiteral("twitch.tv"),
    };
    for (const QString &domain : kProtected) {
        if (matchesDomain(host, domain))
            return true;
    }
    return false;
}

const QSet<QString> &AdBlocker::blockedDomains() {
    static const QSet<QString> kDomains{
        // Google Ads / GPT / DoubleClick
        QStringLiteral("doubleclick.net"),
        QStringLiteral("googlesyndication.com"),
        QStringLiteral("googleadservices.com"),
        QStringLiteral("googletagservices.com"),
        QStringLiteral("adservice.google.com"),
        QStringLiteral("2mdn.net"),
        // Major gaming/content ad networks & header bidders
        QStringLiteral("vntsm.com"),
        QStringLiteral("venatus.com"),
        QStringLiteral("playwire.com"),
        QStringLiteral("intergient.com"),
        QStringLiteral("nitropay.com"),
        QStringLiteral("freestar.com"),
        QStringLiteral("pub.network"),
        QStringLiteral("snigelweb.com"),
        QStringLiteral("adapex.io"),
        QStringLiteral("adthrive.com"),
        QStringLiteral("mediavine.com"),
        QStringLiteral("amazon-adsystem.com"),
        QStringLiteral("adnxs.com"),
        QStringLiteral("criteo.com"),
        QStringLiteral("criteo.net"),
        QStringLiteral("pubmatic.com"),
        QStringLiteral("rubiconproject.com"),
        QStringLiteral("openx.net"),
        QStringLiteral("casalemedia.com"),
        QStringLiteral("indexww.com"),
        QStringLiteral("3lift.com"),
        QStringLiteral("bidswitch.net"),
        QStringLiteral("sharethrough.com"),
        QStringLiteral("smartadserver.com"),
        QStringLiteral("teads.tv"),
        QStringLiteral("yieldmo.com"),
        QStringLiteral("gumgum.com"),
        QStringLiteral("sovrn.com"),
        QStringLiteral("lijit.com"),
        QStringLiteral("media.net"),
        QStringLiteral("taboola.com"),
        QStringLiteral("outbrain.com"),
        QStringLiteral("mgid.com"),
        QStringLiteral("revcontent.com"),
        QStringLiteral("adform.net"),
        QStringLiteral("adsrvr.org"),
        QStringLiteral("serving-sys.com"),
        QStringLiteral("advertising.com"),
        QStringLiteral("undertone.com"),
        QStringLiteral("connatix.com"),
        QStringLiteral("primis.tech"),
        QStringLiteral("aniview.com"),
        QStringLiteral("spotxchange.com"),
        QStringLiteral("springserve.com"),
        QStringLiteral("flashtalking.com"),
        QStringLiteral("innovid.com"),
        QStringLiteral("kargo.com"),
        QStringLiteral("nativo.com"),
        QStringLiteral("zemanta.com"),
        QStringLiteral("contextweb.com"),
        QStringLiteral("pulsepoint.com"),
        QStringLiteral("yieldlab.net"),
        QStringLiteral("onetag-sys.com"),
        QStringLiteral("sonobi.com"),
        QStringLiteral("kueezrtb.com"),
        QStringLiteral("improvedigital.com"),
        QStringLiteral("richaudience.com"),
        QStringLiteral("smilewanted.com"),
        QStringLiteral("seedtag.com"),
        QStringLiteral("unruly.co"),
        QStringLiteral("loopme.me"),
        QStringLiteral("nexxen.com"),
        QStringLiteral("rhythmone.com"),
        // Verification, identity sync & ad trackers
        QStringLiteral("adsafeprotected.com"),
        QStringLiteral("doubleverify.com"),
        QStringLiteral("moatads.com"),
        QStringLiteral("quantserve.com"),
        QStringLiteral("scorecardresearch.com"),
        QStringLiteral("imrworldwide.com"),
        QStringLiteral("id5-sync.com"),
        QStringLiteral("crwdcntrl.net"),
        QStringLiteral("bluekai.com"),
        QStringLiteral("demdex.net"),
        QStringLiteral("rlcdn.com"),
        QStringLiteral("pippio.com"),
        QStringLiteral("agkn.com"),
        QStringLiteral("liadm.com"),
        QStringLiteral("intentiq.com"),
        QStringLiteral("audigent.com"),
        QStringLiteral("hadronid.net"),
        QStringLiteral("uidapi.com"),
        QStringLiteral("euid.eu"),
        QStringLiteral("confiant-integrations.net"),
        QStringLiteral("btloader.com"),
        QStringLiteral("ad-delivery.net"),
        QStringLiteral("tapad.com"),
        QStringLiteral("inmobi.com"),
        QStringLiteral("google-analytics.com"),
    };
    return kDomains;
}

bool AdBlocker::shouldBlockUrl(const QUrl &url) {
    if (!url.isValid())
        return false;
    const QString scheme = url.scheme().toLower();
    if (scheme != "http" && scheme != "https")
        return false;

    const QString host = url.host().toLower();
    if (host.isEmpty() || isProtectedHost(host))
        return false;

    // Walk host labels upward for O(number of labels) exact lookup.
    const auto &domains = blockedDomains();
    qsizetype pos = 0;
    while (pos >= 0 && pos < host.size()) {
        const QString candidate = host.mid(pos);
        if (domains.contains(candidate))
            return true;
        const qsizetype dot = host.indexOf('.', pos);
        if (dot < 0)
            break;
        pos = dot + 1;
    }

    const QString path = url.path().toLower();
    if (path.contains("/pagead/") || path.contains("/gpt/pubads"))
        return true;

    return false;
}

void AdBlocker::interceptRequest(QWebEngineUrlRequestInfo &info) {
    if (!m_enabled.load(std::memory_order_relaxed))
        return;
    // Never block top-level document navigations the user asked for.
    if (info.resourceType() == QWebEngineUrlRequestInfo::ResourceTypeMainFrame)
        return;
    if (shouldBlockUrl(info.requestUrl()))
        info.block(true);
}

QString AdBlocker::cosmeticScript(bool enabled) {
    if (!enabled) {
        return QStringLiteral(
            "(function(){"
            "var st=document.getElementById('omarchy-adblock-style');"
            "if(st)st.remove();"
            "if(window.__omarchyAdObserver){window.__omarchyAdObserver.disconnect();window.__omarchyAdObserver=null;}"
            "document.querySelectorAll('[data-omarchy-hidden-ad]').forEach(function(el){"
            "el.style.removeProperty('display');el.removeAttribute('data-omarchy-hidden-ad');"
            "});"
            "})();");
    }

    // Pure CSS selectors plus a cautious DOM pass that collapses empty
    // ADVERTISEMENT rails/sticky banners without touching real page content
    // or Cloudflare verification pages.
    return QStringLiteral(
        "(function(){"
        "var h=location.hostname.toLowerCase();"
        "if(h!=='mobalytics.gg'&&!h.endsWith('.mobalytics.gg'))return;"
        "if(document.getElementById('challenge-running')||document.getElementById('cf-wrapper')||document.querySelector('[name=\"cf-turnstile-response\"]'))return;"
        "var css=["
        "\"iframe[src*='doubleclick.net']\","
        "\"iframe[src*='googlesyndication.com']\","
        "\"iframe[src*='safeframe']\","
        "\"iframe[id^='google_ads_iframe']\","
        "\"iframe[title*='advertisement' i]\","
        "\"[id^='div-gpt-ad']\","
        "\"[id^='google_ads_']\","
        "\"[data-google-query-id]\","
        "\".adsbygoogle\","
        "\"[data-ad-slot]\","
        "\"[data-ad-unit]\","
        "\"[data-pw-desk]\","
        "\"[data-pw-mobi]\","
        "\"[id*='vntsm' i]\","
        "\"[id*='playwire' i]\","
        "\"[id*='nitropay' i]\","
        "\"[class*='venatus' i]\","
        "\"[class*='vntsm' i]\","
        "\"[class*='playwire' i]\","
        "\"[class*='ad-container' i]\","
        "\"[class*='ad-wrapper' i]\","
        "\"[class*='ad-slot' i]\","
        "\"[class*='ad-banner' i]\","
        "\"[class*='sticky-ad' i]\","
        "\"[class*='sidebar-ad' i]\","
        "\"aside[aria-label*='advertisement' i]\","
        "\"div[aria-label*='advertisement' i]\","
        "\"section[aria-label*='advertisement' i]\""
        "].join(',')+'{display:none!important;}';"
        "var sid='omarchy-adblock-style';"
        "var st=document.getElementById(sid);"
        "if(!st){st=document.createElement('style');st.id=sid;(document.head||document.documentElement).appendChild(st);}"
        "st.textContent=css;"
        "function isSafeToHide(el){"
        "if(!el||el===document.body||el===document.documentElement)return false;"
        "var tag=el.tagName;"
        "if(tag==='MAIN'||tag==='ARTICLE'||tag==='NAV'||tag==='HEADER'||tag==='FOOTER')return false;"
        "if(el.querySelector('main,article,h1,nav,table,form,input'))return false;"
        "return true;"
        "}"
        "function hideElement(el){"
        "el.style.setProperty('display','none','important');"
        "el.setAttribute('data-omarchy-hidden-ad','1');"
        "}"
        "function collapseEmptyParents(el){"
        "var p=el.parentElement;"
        "var steps=0;"
        "while(p&&steps<3&&isSafeToHide(p)){"
        "var r=p.getBoundingClientRect();"
        "if(r.width>440)break;"
        "var hasVisible=false;"
        "for(var j=0;j<p.children.length;j++){"
        "var ch=p.children[j];"
        "if(ch.hasAttribute('data-omarchy-hidden-ad'))continue;"
        "var cs=getComputedStyle(ch);"
        "if(cs.display!=='none'&&cs.visibility!=='hidden'&&(ch.textContent||'').trim().length>0){hasVisible=true;break;}"
        "}"
        "if(hasVisible)break;"
        "hideElement(p);"
        "p=p.parentElement;steps++;"
        "}"
        "}"
        "function hideAdRails(){"
        "var nodes=document.querySelectorAll('div,span,p,a,aside,button');"
        "for(var i=0;i<nodes.length;i++){"
        "var el=nodes[i];"
        "if(el.hasAttribute('data-omarchy-hidden-ad')||el.children.length!==0)continue;"
        "var txt=(el.textContent||'').trim().toUpperCase();"
        "if(txt!=='ADVERTISEMENT')continue;"
        "var box=el.parentElement;"
        "var target=null;"
        "var depth=0;"
        "while(box&&depth<6&&isSafeToHide(box)){"
        "var r=box.getBoundingClientRect();"
        "var full=(box.textContent||'').replace(/\\s+/g,' ').trim().toUpperCase();"
        "if(full.length>280)break;"
        "var isFallback=full.indexOf('REMOVE ALL ADS')!==-1||full.indexOf('REMOVE ADS')!==-1;"
        "var looksCard=r.width>0&&r.width<=520&&r.height>0&&r.height<=1400;"
        "var looksBanner=r.height>0&&r.height<=260&&r.width>=240;"
        "var hasAdChild=!!box.querySelector('iframe,ins,[id*=\"ad\" i],[class*=\"ad\" i],a[href*=\"plus\" i],a[href*=\"premium\" i],a[href*=\"subscribe\" i]');"
        "if((isFallback&&(looksCard||looksBanner))||((looksCard||looksBanner)&&hasAdChild)){"
        "target=box;"
        "}"
        "box=box.parentElement;depth++;"
        "}"
        "if(target){hideElement(target);collapseEmptyParents(target);}"
        "}"
        "}"
        "hideAdRails();"
        "if(!window.__omarchyAdObserver&&window.MutationObserver){"
        "var timer=null;"
        "window.__omarchyAdObserver=new MutationObserver(function(){"
        "if(timer)return;"
        "timer=setTimeout(function(){timer=null;hideAdRails();},200);"
        "});"
        "window.__omarchyAdObserver.observe(document.documentElement,{childList:true,subtree:true});"
        "}"
        "})();");
}
