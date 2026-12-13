#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/utils/web.hpp>

using namespace geode::prelude;

static bool g_proxyEnabled = false;
static std::string g_proxyHost = "127.0.0.1";
static uint16_t g_proxyPort = 1080;

// Перехват сетевых запросов игры (синтаксис Geode v6)
$on_mod(Loaded) {
    static auto hook = web::WebRequestInterceptEvent().listen([](auto& req) {
        if (g_proxyEnabled) {
            req.proxyOpts(web::ProxyOpts{
                .address = g_proxyHost,
                .port = g_proxyPort,
                .type = web::ProxyType::SOCKS5
            });
        }
        return ListenerResult::Propagate;
    });
}

// Окно переключателя (без шаблона <> для Geode v6)
class VpnMenuPopup : public geode::Popup {
protected:
    CCLabelBMFont* m_label = nullptr;

    bool init() {
        if (!Popup::init(260.f, 170.f)) return false;

        this->setTitle("VPN / Proxy");
        auto sz = m_mainLayer->getContentSize();

        m_label = CCLabelBMFont::create(
            g_proxyEnabled ? "Status: ON" : "Status: OFF",
            "bigFont.fnt"
        );
        m_label->setScale(0.6f);
        m_label->setColor(g_proxyEnabled ? ccColor3B{100, 255, 100} : ccColor3B{255, 100, 100});
        m_label->setPosition({sz.width / 2.f, sz.height / 2.f + 22.f});
        m_mainLayer->addChild(m_label);

        std::string info = "SOCKS5 " + g_proxyHost + ":" + std::to_string(g_proxyPort);
        auto sub = CCLabelBMFont::create(info.c_str(), "goldFont.fnt");
        sub->setScale(0.5f);
        sub->setPosition({sz.width / 2.f, sz.height / 2.f - 5.f});
        m_mainLayer->addChild(sub);

        auto toggler = CCMenuItemToggler::create(
            CCSprite::createWithSpriteFrameName("GJ_checkOff_001.png"),
            CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png"),
            this,
            menu_selector(VpnMenuPopup::onSwitch)
        );
        toggler->toggle(g_proxyEnabled);
        toggler->setPosition({sz.width / 2.f, 45.f});

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        menu->addChild(toggler);
        m_mainLayer->addChild(menu);

        return true;
    }

    void onSwitch(CCObject*) {
        g_proxyEnabled = !g_proxyEnabled;
        Mod::get()->setSavedValue<bool>("proxy-enabled", g_proxyEnabled);
        m_label->setString(g_proxyEnabled ? "Status: ON" : "Status: OFF");
        m_label->setColor(g_proxyEnabled ? ccColor3B{100, 255, 100} : ccColor3B{255, 100, 100});
    }

public:
    static VpnMenuPopup* create() {
        auto p = new VpnMenuPopup();
        if (p && p->init()) {
            p->autorelease();
            return p;
        }
        CC_SAFE_DELETE(p);
        return nullptr;
    }
};

class $modify(MyVpnMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        g_proxyEnabled = Mod::get()->getSavedValue<bool>("proxy-enabled", false);

        auto spr = CCSprite::create("vpn_button.png"_spr);
        if (!spr) {
            spr = CircleButtonSprite::createWithSpriteFrameName(
                "gj_linkBtn_001.png", 1.f, CircleBaseColor::Cyan, CircleBaseSize::MediumAlt
            );
        } else {
            float maxSide = std::max(spr->getContentSize().width, spr->getContentSize().height);
            if (maxSide > 0.f) spr->setScale(48.f / maxSide);
        }

        auto btn = CCMenuItemSpriteExtra::create(
            spr, this, menu_selector(MyVpnMenuLayer::onBtnClick)
        );
        btn->setID("vpn-proxy-btn"_spr);

        if (auto bottom = this->getChildByID("bottom-menu")) {
            bottom->addChild(btn);
            bottom->updateLayout();
        }
        return true;
    }

    void onBtnClick(CCObject*) {
        VpnMenuPopup::create()->show();
    }
};
