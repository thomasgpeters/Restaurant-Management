#include "RestaurantApp.h"

#include <Wt/WBootstrap5Theme.h>
#include <Wt/WEnvironment.h>
#include <Wt/WBreak.h>
#include <Wt/WComboBox.h>
#include <Wt/WLineEdit.h>
#include <Wt/WCssDecorationStyle.h>
#include <Wt/WPushButton.h>
#include <Wt/WText.h>

#include <sstream>
#include <vector>
#include <iomanip>

#include "../widgets/ManagerView.h"
#include "../widgets/FrontDeskView.h"
#include "../widgets/MobileFrontDeskView.h"
#include "../widgets/KitchenView.h"

std::shared_ptr<IApiService> RestaurantApp::sharedApiService = nullptr;
std::shared_ptr<SiteConfig> RestaurantApp::sharedSiteConfig = nullptr;

RestaurantApp::RestaurantApp(const Wt::WEnvironment& env,
                             std::shared_ptr<IApiService> apiService,
                             std::shared_ptr<SiteConfig> siteConfig)
    : Wt::WApplication(env), api_(apiService), siteConfig_(siteConfig),
      touchDetected_(this, "touchDetected"),
      themeChanged_(this, "themeChanged")
{
    setTitle("Restaurant POS System");

    // Detect device type from User-Agent (catches most cases)
    isMobile_ = detectMobileDevice();

    // Use custom stylesheet
    useStyleSheet("resources/style.css");

    // Add mobile class to root for CSS targeting
    if (isMobile_) {
        root()->addStyleClass("is-mobile");
    }

    // Connect JS->C++ signal for client-side touch detection callback
    touchDetected_.connect(this, &RestaurantApp::onTouchDetected);

    // Connect theme change signal
    themeChanged_.connect(this, &RestaurantApp::onThemeChanged);

    auth_ = std::make_unique<AuthService>(*api_);

    setupLayout();
    showLoginScreen();
}

bool RestaurantApp::detectMobileDevice() {
    const std::string& ua = environment().userAgent();

    // iPad: older iPads send "iPad"; modern iPadOS sends "Macintosh"
    if (ua.find("iPad") != std::string::npos) {
        isTablet_ = true;
        return true;
    }

    // "Tablet" token → definitely a tablet
    if (ua.find("Tablet") != std::string::npos) {
        isTablet_ = true;
        return true;
    }

    // Silk browser (Amazon Fire tablets)
    if (ua.find("Silk") != std::string::npos) {
        isTablet_ = true;
        return true;
    }

    // Android: "Mobile" present → phone, absent → tablet
    if (ua.find("Android") != std::string::npos) {
        isTablet_ = (ua.find("Mobile") == std::string::npos);
        return true;
    }

    // Samsung devices: SM-T = tablet, SM-G/SM-A/SM-S = phone (usually)
    if (ua.find("SM-") != std::string::npos) {
        isTablet_ = (ua.find("SM-T") != std::string::npos);
        return true;
    }

    // Generic mobile tokens (phones)
    if (ua.find("Mobile") != std::string::npos ||
        ua.find("webOS") != std::string::npos ||
        ua.find("Opera Mini") != std::string::npos ||
        ua.find("Opera Mobi") != std::string::npos) {
        isTablet_ = false;
        return true;
    }

    return false;
}

void RestaurantApp::onTouchDetected(const std::string& info) {
    // Called from client-side JS when a touch device is detected that
    // the server-side UA parsing missed (e.g. Samsung desktop mode,
    // modern iPadOS). Only act if we haven't already detected mobile.
    // JS detection uses screen >= 600px, so this is always a tablet.
    if (!isMobile_) {
        isMobile_ = true;
        isTablet_ = true;
        root()->addStyleClass("is-mobile");
        if (info.find("ipad") != std::string::npos) {
            root()->addStyleClass("is-ipad");
        }
        // Re-render the login screen so the user gets mobile routing
        if (currentRole_.empty()) {
            showLoginScreen();
        }
    }
}

void RestaurantApp::setupLayout() {
    auto body = root();
    body->addStyleClass("app-body");

    // Client-side touch detection: catches tablets in desktop mode
    // (Samsung desktop mode, modern iPadOS reporting as Macintosh, etc.)
    // Uses touch capability + screen size to determine if this is a tablet.
    // Fires a JSignal back to the server so we can switch to mobile views.
    //
    // The detection retries until Wt's JS framework is loaded (Wt.emit),
    // and also hooks a touchstart listener as a fallback trigger.
    std::string signalCall = touchDetected_.createCall({"info"});
    doJavaScript(
        "(function(){"
        "  var fired = false;"
        "  function detect(){"
        "    var isTouch = ('ontouchstart' in window) || "
        "      (navigator.maxTouchPoints > 0) || "
        "      (navigator.msMaxTouchPoints > 0);"
        "    if (!isTouch) return false;"
        "    var sw = Math.min(screen.width, screen.height);"
        "    var ww = Math.min(window.innerWidth, window.innerHeight);"
        "    var w = Math.max(sw, ww);"
        "    return (w >= 600);"  // tablet-sized screen
        "  }"
        "  function fire(){"
        "    if (fired) return;"
        "    if (!detect()) return;"
        "    if (typeof Wt === 'undefined' || typeof Wt.emit !== 'function'){"
        "      setTimeout(fire, 150);"
        "      return;"
        "    }"
        "    fired = true;"
        "    document.body.classList.add('is-mobile');"
        "    var info = 'touch';"
        "    if (navigator.userAgent.indexOf('Macintosh') !== -1){"
        "      document.body.classList.add('is-ipad');"
        "      info = 'ipad';"
        "    }"
        "    " + signalCall + ";"
        "  }"
        // Try immediately, then retry with delays
        "  fire();"
        "  setTimeout(fire, 300);"
        "  setTimeout(fire, 800);"
        "  setTimeout(fire, 2000);"
        // Also trigger on first touch as ultimate fallback
        "  document.addEventListener('touchstart', function ts(){"
        "    document.removeEventListener('touchstart', ts);"
        "    fire();"
        "  }, {passive:true});"
        "})();");

    // Header
    header_ = body->addWidget(std::make_unique<Wt::WContainerWidget>());
    header_->addStyleClass("app-header");

    auto headerInner = header_->addWidget(std::make_unique<Wt::WContainerWidget>());
    headerInner->addStyleClass("header-inner");

    // Branding group: [logo] [title]
    auto brandGroup = headerInner->addWidget(std::make_unique<Wt::WContainerWidget>());
    brandGroup->addStyleClass("header-brand");

    headerLogo_ = brandGroup->addWidget(std::make_unique<Wt::WImage>());
    headerLogo_->addStyleClass("header-logo");
    headerLogo_->setHidden(true);

    headerTitle_ = brandGroup->addWidget(std::make_unique<Wt::WText>("Restaurant POS"));
    headerTitle_->addStyleClass("header-title");

    // Apply store branding from config
    refreshHeaderBranding();

    // Right-side controls group: [cart bubble] [logout] [user info]
    headerControls_ = headerInner->addWidget(std::make_unique<Wt::WContainerWidget>());
    headerControls_->addStyleClass("header-controls");

    // Cart bubble in header (hidden by default, shown during Front Desk)
    headerCartBubble_ = headerControls_->addWidget(std::make_unique<Wt::WContainerWidget>());
    headerCartBubble_->addStyleClass("header-cart-bubble");
    headerCartBubble_->setHidden(true);

    headerCartBubble_->addWidget(std::make_unique<Wt::WText>(
        "<svg width='18' height='18' viewBox='0 0 24 24' fill='none' stroke='currentColor' stroke-width='2'>"
        "<circle cx='9' cy='21' r='1'/><circle cx='20' cy='21' r='1'/>"
        "<path d='M1 1h4l2.68 13.39a2 2 0 0 0 2 1.61h9.72a2 2 0 0 0 2-1.61L23 6H6'/></svg>"))
        ->addStyleClass("header-cart-icon");

    headerCartCount_ = headerCartBubble_->addWidget(std::make_unique<Wt::WText>("0"));
    headerCartCount_->addStyleClass("header-cart-count");

    headerCartTotal_ = headerCartBubble_->addWidget(std::make_unique<Wt::WText>("$0.00"));
    headerCartTotal_->addStyleClass("header-cart-total");

    headerCartBubble_->clicked().connect([this] {
        if (cartClickCallback_) cartClickCallback_();
    });

    // Theme toggle button
    headerThemeBtn_ = headerControls_->addWidget(std::make_unique<Wt::WContainerWidget>());
    headerThemeBtn_->addStyleClass("header-theme-btn");
    headerThemeIcon_ = headerThemeBtn_->addWidget(std::make_unique<Wt::WText>(
        "<svg width='16' height='16' viewBox='0 0 24 24' fill='none' stroke='currentColor' stroke-width='2'>"
        "<path d='M21 12.79A9 9 0 1 1 11.21 3 7 7 0 0 0 21 12.79z'/></svg>"));
    headerThemeIcon_->addStyleClass("theme-icon");

    // Theme toggle: cycles light -> dark -> light
    std::string themeSignalCall = themeChanged_.createCall({"theme"});
    headerThemeBtn_->clicked().connect([this, themeSignalCall] {
        doJavaScript(
            "(function(){"
            "  var cur = document.documentElement.getAttribute('data-theme') || 'light';"
            "  var next = (cur === 'dark') ? 'light' : 'dark';"
            "  document.documentElement.setAttribute('data-theme', next);"
            "  try { localStorage.setItem('pos-theme', next); } catch(e) {}"
            "  var theme = next;"
            "  " + themeSignalCall + ";"
            "})();");
    });

    // Initialize theme from localStorage on page load
    doJavaScript(
        "(function(){"
        "  try {"
        "    var t = localStorage.getItem('pos-theme');"
        "    if (t === 'dark') {"
        "      document.documentElement.setAttribute('data-theme', 'dark');"
        "    }"
        "  } catch(e) {}"
        "})();");

    // Logout button in header (hidden until logged in)
    headerLogoutBtn_ = headerControls_->addWidget(std::make_unique<Wt::WPushButton>("Logout"));
    headerLogoutBtn_->addStyleClass("header-logout-btn");
    headerLogoutBtn_->setHidden(true);
    headerLogoutBtn_->clicked().connect(this, &RestaurantApp::logout);

    // User info pill
    headerUserInfo_ = headerControls_->addWidget(std::make_unique<Wt::WText>(""));
    headerUserInfo_->addStyleClass("header-user-info");

    // Refresh button (circular icon, shown in Manager view)
    headerRefreshBtn_ = headerControls_->addWidget(std::make_unique<Wt::WContainerWidget>());
    headerRefreshBtn_->addStyleClass("header-refresh-btn");
    headerRefreshBtn_->setHidden(true);
    headerRefreshBtn_->addWidget(std::make_unique<Wt::WText>(
        "<svg width='16' height='16' viewBox='0 0 24 24' fill='none' stroke='currentColor' stroke-width='2.5'>"
        "<polyline points='23 4 23 10 17 10'/>"
        "<polyline points='1 20 1 14 7 14'/>"
        "<path d='M3.51 9a9 9 0 0 1 14.85-3.36L23 10'/>"
        "<path d='M20.49 15a9 9 0 0 1-14.85 3.36L1 14'/></svg>"));
    headerRefreshBtn_->clicked().connect([this] {
        if (refreshClickCallback_) refreshClickCallback_();
    });

    // Main workspace
    workspace_ = body->addWidget(std::make_unique<Wt::WContainerWidget>());
    workspace_->addStyleClass("app-workspace");

    // Footer
    footer_ = body->addWidget(std::make_unique<Wt::WContainerWidget>());
    footer_->addStyleClass("app-footer");
    footer_->addWidget(std::make_unique<Wt::WText>(
        "Restaurant POS System &copy; 2026 | Powered by Wt C++ Framework | ApiLogicServer Integration"));
}

void RestaurantApp::showLoginScreen() {
    workspace_->clear();
    workspace_->addStyleClass("login-mode");
    headerUserInfo_->setText("");
    headerLogoutBtn_->setHidden(true);
    headerCartBubble_->setHidden(true);
    headerRefreshBtn_->setHidden(true);
    refreshClickCallback_ = nullptr;

    auto loginPanel = workspace_->addWidget(std::make_unique<Wt::WContainerWidget>());
    loginPanel->addStyleClass("login-panel");

    loginPanel->addWidget(std::make_unique<Wt::WText>("<h2>Welcome to Restaurant POS</h2>"))
        ->addStyleClass("login-title");
    loginPanel->addWidget(std::make_unique<Wt::WText>(
        api_->supportsLogin() ? "<p>Sign in to begin</p>"
                              : "<p>Select a restaurant and role to begin</p>"))
        ->addStyleClass("login-subtitle");

    // Restaurant selection
    auto restGroup = loginPanel->addWidget(std::make_unique<Wt::WContainerWidget>());
    restGroup->addStyleClass("form-group");
    restGroup->addWidget(std::make_unique<Wt::WText>("Restaurant"));

    auto restCombo = restGroup->addWidget(std::make_unique<Wt::WComboBox>());
    restCombo->addStyleClass("form-control");

    auto restaurants = api_->getRestaurants();
    std::vector<long long> restIds;
    for (auto& r : restaurants) {
        restCombo->addItem(r.name + " (" + r.cuisine_type + ")");
        restIds.push_back(r.id);
    }

    if (api_->supportsLogin())
        showLoginForm(loginPanel, restCombo, restIds);
    else
        showLegacyRolePicker(loginPanel, restCombo, restIds);
}

void RestaurantApp::showLoginForm(Wt::WContainerWidget* panel, Wt::WComboBox* restCombo,
                                  const std::vector<long long>& restIds) {
    auto userGroup = panel->addWidget(std::make_unique<Wt::WContainerWidget>());
    userGroup->addStyleClass("form-group");
    userGroup->addWidget(std::make_unique<Wt::WText>("Username"));
    auto userEdit = userGroup->addWidget(std::make_unique<Wt::WLineEdit>());
    userEdit->addStyleClass("form-control");
    userEdit->setAttributeValue("autocomplete", "username");

    auto passGroup = panel->addWidget(std::make_unique<Wt::WContainerWidget>());
    passGroup->addStyleClass("form-group");
    passGroup->addWidget(std::make_unique<Wt::WText>("Password"));
    auto passEdit = passGroup->addWidget(std::make_unique<Wt::WLineEdit>());
    passEdit->addStyleClass("form-control");
    passEdit->setEchoMode(Wt::EchoMode::Password);
    passEdit->setAttributeValue("autocomplete", "current-password");

    auto message = panel->addWidget(std::make_unique<Wt::WText>());
    message->addStyleClass("login-error");
    message->setHidden(true);

    auto signIn = panel->addWidget(std::make_unique<Wt::WPushButton>("Sign in"));
    signIn->addStyleClass("btn btn-primary btn-lg login-btn");

    auto attempt = [this, restCombo, restIds, userEdit, passEdit, message] {
        auto now = std::chrono::steady_clock::now();
        if (now < lockedUntil_) {
            auto secs = std::chrono::duration_cast<std::chrono::seconds>(lockedUntil_ - now).count() + 1;
            message->setText("Too many attempts. Try again in " + std::to_string(secs) + " seconds.");
            message->setHidden(false);
            passEdit->setText("");
            return;
        }
        int idx = restCombo->currentIndex();
        if (idx < 0 || idx >= static_cast<int>(restIds.size())) return;

        LoginResult r;
        try {
            r = auth_->login(restIds[idx], userEdit->text().toUTF8(), passEdit->text().toUTF8());
        } catch (const std::exception& e) {
            message->setText("Cannot reach the server. Try again.");
            message->setHidden(false);
            return;
        }
        if (!r.ok) {
            if (++failedLogins_ >= 5) {
                failedLogins_ = 0;
                lockedUntil_ = now + std::chrono::seconds(30);
            }
            message->setText(r.message);
            message->setHidden(false);
            passEdit->setText("");
            return;
        }
        failedLogins_ = 0;
        finishLogin(r.user);
    };
    signIn->clicked().connect(attempt);
    passEdit->enterPressed().connect(attempt);
    userEdit->enterPressed().connect([passEdit] { passEdit->setFocus(); });
    userEdit->setFocus();
}

void RestaurantApp::finishLogin(const SessionUser& user) {
    sessionUser_ = user;
    currentUserId_ = user.id;
    currentRestaurantId_ = user.restaurant_id;
    currentRole_ = roleName(user.role);

    std::string restName = api_->getRestaurant(user.restaurant_id).name;
    headerUserInfo_->setText(restName + " | " + user.display_name + " (" + currentRole_ + ")");

    switch (homeArea(user.role)) {
        case Area::ManagerTools: showManagerView(user.restaurant_id); break;
        case Area::KitchenBoard: showKitchenView(user.restaurant_id); break;
        default: showFrontDeskView(user.restaurant_id); break;
    }
}

// Data sources without app_user passwords (local SQLite) keep the old role picker for development.
void RestaurantApp::showLegacyRolePicker(Wt::WContainerWidget* panel, Wt::WComboBox* restCombo,
                                         const std::vector<long long>& restIds) {
    auto roleGroup = panel->addWidget(std::make_unique<Wt::WContainerWidget>());
    roleGroup->addStyleClass("form-group");
    roleGroup->addWidget(std::make_unique<Wt::WText>("Role"));

    auto roleCombo = roleGroup->addWidget(std::make_unique<Wt::WComboBox>());
    roleCombo->addStyleClass("form-control");
    roleCombo->addItem("Restaurant Manager");
    roleCombo->addItem("Front Desk");
    roleCombo->addItem("Kitchen Operations");

    auto loginBtn = panel->addWidget(std::make_unique<Wt::WPushButton>("Enter POS"));
    loginBtn->addStyleClass("btn btn-primary btn-lg login-btn");
    loginBtn->clicked().connect([this, restCombo, roleCombo, restIds] {
        int restIdx = restCombo->currentIndex();
        int roleIdx = roleCombo->currentIndex();
        if (restIdx < 0 || restIdx >= (int)restIds.size()) return;

        currentRestaurantId_ = restIds[restIdx];
        std::string restName = api_->getRestaurant(currentRestaurantId_).name;

        switch (roleIdx) {
            case 0:
                currentRole_ = "Manager";
                headerUserInfo_->setText(restName + " | Manager");
                showManagerView(currentRestaurantId_);
                break;
            case 1:
                currentRole_ = "Front Desk";
                headerUserInfo_->setText(restName + " | Front Desk");
                showFrontDeskView(currentRestaurantId_);
                break;
            case 2:
                currentRole_ = "Kitchen";
                headerUserInfo_->setText(restName + " | Kitchen Operations");
                showKitchenView(currentRestaurantId_);
                break;
        }
    });
}

bool RestaurantApp::allowed(Area area) const {
    // Without password login there is no identity to check (development role picker).
    return !api_->supportsLogin() || canAccess(sessionUser_.role, area);
}

void RestaurantApp::showManagerView(long long restaurantId) {
    if (!allowed(Area::ManagerTools)) return;
    workspace_->clear();
    workspace_->removeStyleClass("login-mode");
    headerLogoutBtn_->setHidden(false);
    headerCartBubble_->setHidden(true);

    workspace_->addWidget(std::make_unique<ManagerView>(api_, restaurantId, this));
}

void RestaurantApp::showFrontDeskView(long long restaurantId) {
    if (!allowed(Area::OrderEntry)) return;
    workspace_->clear();
    workspace_->removeStyleClass("login-mode");
    headerLogoutBtn_->setHidden(false);
    headerCartBubble_->setHidden(true);
    headerRefreshBtn_->setHidden(true);
    refreshClickCallback_ = nullptr;

    if (isMobile_) {
        workspace_->addWidget(
            std::make_unique<MobileFrontDeskView>(api_, restaurantId, this, isTablet_));
    } else {
        workspace_->addWidget(std::make_unique<FrontDeskView>(api_, restaurantId));
    }
}

void RestaurantApp::showKitchenView(long long restaurantId) {
    if (!allowed(Area::KitchenBoard)) return;
    workspace_->clear();
    workspace_->removeStyleClass("login-mode");
    headerLogoutBtn_->setHidden(false);
    headerCartBubble_->setHidden(true);
    headerRefreshBtn_->setHidden(true);
    refreshClickCallback_ = nullptr;

    workspace_->addWidget(std::make_unique<KitchenView>(api_, restaurantId));
}

void RestaurantApp::logout() {
    sessionUser_ = SessionUser{};
    currentUserId_ = -1;
    currentRestaurantId_ = -1;
    currentRole_.clear();
    showLoginScreen();
}

void RestaurantApp::updateHeaderCart(int itemCount, double total) {
    if (itemCount > 0) {
        headerCartCount_->setText(std::to_string(itemCount));
        std::stringstream ts;
        ts << "$" << std::fixed << std::setprecision(2) << total;
        headerCartTotal_->setText(ts.str());
        headerCartBubble_->setHidden(false);
        // Trigger bounce animation
        doJavaScript(
            "var b = document.querySelector('.header-cart-bubble');"
            "if(b){b.classList.remove('bounce');"
            "void b.offsetWidth; b.classList.add('bounce');}");
    } else {
        headerCartBubble_->setHidden(true);
    }
}

void RestaurantApp::setHeaderCartVisible(bool visible) {
    headerCartBubble_->setHidden(!visible);
}

void RestaurantApp::setCartClickTarget(std::function<void()> callback) {
    cartClickCallback_ = std::move(callback);
}

void RestaurantApp::setHeaderRefreshVisible(bool visible) {
    headerRefreshBtn_->setHidden(!visible);
}

void RestaurantApp::setRefreshClickTarget(std::function<void()> callback) {
    refreshClickCallback_ = std::move(callback);
}

void RestaurantApp::refreshHeaderBranding() {
    if (!siteConfig_) return;

    std::string name = siteConfig_->storeName();
    std::string logo = siteConfig_->storeLogo();

    // Update title
    if (!name.empty()) {
        headerTitle_->setText(name);
        setTitle(name + " - POS System");
    } else {
        headerTitle_->setText("Restaurant POS");
        setTitle("Restaurant POS System");
    }

    // Update logo
    if (!logo.empty()) {
        headerLogo_->setImageLink(Wt::WLink(logo));
        headerLogo_->setHidden(false);
    } else {
        headerLogo_->setHidden(true);
    }
}

void RestaurantApp::onThemeChanged(const std::string& theme) {
    // Update the theme icon to reflect current state
    if (theme == "dark") {
        headerThemeIcon_->setText(
            "<svg width='16' height='16' viewBox='0 0 24 24' fill='none' stroke='currentColor' stroke-width='2'>"
            "<circle cx='12' cy='12' r='5'/>"
            "<line x1='12' y1='1' x2='12' y2='3'/><line x1='12' y1='21' x2='12' y2='23'/>"
            "<line x1='4.22' y1='4.22' x2='5.64' y2='5.64'/>"
            "<line x1='18.36' y1='18.36' x2='19.78' y2='19.78'/>"
            "<line x1='1' y1='12' x2='3' y2='12'/><line x1='21' y1='12' x2='23' y2='12'/>"
            "<line x1='4.22' y1='19.78' x2='5.64' y2='18.36'/>"
            "<line x1='18.36' y1='5.64' x2='19.78' y2='4.22'/></svg>");
    } else {
        headerThemeIcon_->setText(
            "<svg width='16' height='16' viewBox='0 0 24 24' fill='none' stroke='currentColor' stroke-width='2'>"
            "<path d='M21 12.79A9 9 0 1 1 11.21 3 7 7 0 0 0 21 12.79z'/></svg>");
    }
}
