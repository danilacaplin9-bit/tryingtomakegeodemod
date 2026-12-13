#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/utils/web.hpp>

using namespace geode::prelude;

// Состояние прокси и локальный адрес (подходит для ByeByeDPI в режиме Proxy)
static bool g_proxyEnabled = false;
static std::string g_proxyAddress = "127.0.0.1";
static uint16_t g_proxyPort = 1080;

// Перехват всех сетевых запросов игры и отправка их через прокси, если он включён
$execute {
    new EventListener<EventFilter<web::WebRequestInterceptEvent>>(+[](web::WebRequestInterceptEvent* event) {
        if (g_proxyEnabled) {
            event->getRequest()->proxyOpts(web::ProxyOpts{
                .address = g_proxyAddress,
                .port = g_proxyPort,
                .type = web::ProxyType::SOCKS5
            });
        }
        return ListenerResult::Propagate;
    });
}

// Всплывающее окно управления прокси внутри Geometry Dash
class ProxyPopup : public geode::Popup<> {
protected:
    CCLabelBMFont* m_statusLabel = nullptr;
    CCMenuItemToggler* m_toggleBtn = nullptr;

    bool setup() override {
        this->setTitle("VPN / Proxy");

        auto winSize = m_mainLayer->getContentSize();

        // Текст статуса
        m_statusLabel = CCLabelBMFont::create(
            g_proxyEnabled ? "Статус: ВКЛЮЧЕН" : "Статус: ВЫКЛЮЧЕН",
            "bigFont.fnt"
        );
        m_statusLabel->setScale(0.55f);
        m_statusLabel->setColor(g_proxyEnabled ? ccColor3B{100, 255, 100} : ccColor3B{255, 100, 100});
        m_statusLabel->setPosition({winSize.width / 2.f, winSize.height / 2.f + 22.f});
        m_mainLayer->addChild(m_statusLabel);

        // Отображение адреса прокси
        std::string fullAddr = fmt::format("SOCKS5: {}:{}", g_proxyAddress, g_proxyPort);
        auto addrLabel = CCLabelBMFont::create(fullAddr.c_str(), "goldFont.fnt");
        addrLabel->setScale(0.45f);
        addrLabel->setPosition({winSize.width / 2.f, winSize.height / 2.f - 5.f});
        m_mainLayer->addChild(addrLabel);

        // Кнопка-переключатель (галочка в стиле GD)
        auto onSpr = CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png");
        auto offSpr = CCSprite::createWithSpriteFrameName("GJ_checkOff_001.png");

        m_toggleBtn = CCMenuItemToggler::create(
            offSpr,
            onSpr,
            this,
            menu_selector(ProxyPopup::onToggleProxy)
        );
        m_toggleBtn->toggle(g_proxyEnabled);
        m_toggleBtn->setPosition({winSize.width / 2.f, 45.f});

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        menu->addChild(m_toggleBtn);
        m_mainLayer->addChild(menu);

        return true;
    }

    void onToggleProxy(CCObject*) {
        g_proxyEnabled = !g_proxyEnabled;

        // Сохраняем состояние, чтобы при перезапуске игры оно не сбрасывалось
        Mod::get()->setSavedValue<bool>("proxy-enabled", g_proxyEnabled);

        // Обновляем надпись и её цвет в окне
        m_statusLabel->setString(g_proxyEnabled ? "Статус: ВКЛЮЧЕН" : "Статус: ВЫКЛЮЧЕН");
        m_statusLabel->setColor(g_proxyEnabled ? ccColor3B{100, 255, 100} : ccColor3B{255, 100, 100});
    }

public:
    static ProxyPopup* create() {
        auto ret = new ProxyPopup();
        if (ret && ret->initAnchored(260.f, 170.f)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

// Добавляем голубую кнопку в нижнее меню главного экрана
class $modify(VPNMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        g_proxyEnabled = Mod::get()->getSavedValue<bool>("proxy-enabled", false);

        // Загружаем твой спрайт или используем встроенную голубую кнопку GD
        auto spr = CCSprite::create("vpn_button.png"_spr);
        if (!spr) {
            spr = CircleButtonSprite::createWithSpriteFrameName(
                "gj_linkBtn_001.png", 1.f, CircleBaseColor::Cyan, CircleBaseSize::MediumAlt
            );
        } else {
            float targetSize = 48.f;
            float maxSide = std::max(spr->getContentSize().width, spr->getContentSize().height);
            if (maxSide > 0.f) {
                spr->setScale(targetSize / maxSide);
            }
        }

        auto btn = CCMenuItemSpriteExtra::create(
            spr,
            this,
            menu_selector(VPNMenuLayer::onOpenProxyMenu)
        );
        btn->setID("vpn-proxy-button"_spr);

        if (auto bottomMenu = this->getChildByID("bottom-menu")) {
            bottomMenu->addChild(btn);
            bottomMenu->updateLayout();
        }

        return true;
    }

    void onOpenProxyMenu(CCObject*) {
        ProxyPopup::create()->show();
    }
};
