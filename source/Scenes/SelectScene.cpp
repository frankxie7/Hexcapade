#include "SelectScene.h"
using namespace cugl;
using namespace cugl::audio;
using namespace cugl::graphics;

#define SCENE_HEIGHT 720

bool SelectScene::init(const std::shared_ptr<cugl::AssetManager>& assets, const std::shared_ptr<NetworkController>& network) {
    if (assets == nullptr) return false;
    if (!Scene2::initWithHint(Size(0, SCENE_HEIGHT))) return false;

    _assets = assets;
    _networkCtrl = network;
    Size dimen = getSize();

    std::shared_ptr<scene2::SceneNode> scene = _assets->get<scene2::SceneNode>("char-select");
    if (!scene) return false;

    scene->setContentSize(dimen);
    scene->doLayout();

    _startgame = std::dynamic_pointer_cast<scene2::Button>(scene->getChildByName("start"));
    if (!_startgame) return false;

    _portrait = std::dynamic_pointer_cast<scene2::PolygonNode>(scene->getChildByName("selected_char"));
    if (!_portrait) return false;

    auto namingNode = scene->getChildByName("naming");
    if (namingNode) {
        _nameField = std::dynamic_pointer_cast<scene2::TextField>(namingNode->getChildByName("player_name"));
    }

    auto charButtonsNode = scene->getChildByName("char_buttons");
    if (!charButtonsNode) return false;

    _catBtn = std::dynamic_pointer_cast<scene2::Button>(charButtonsNode->getChildByName("cat"));
    _foxBtn = std::dynamic_pointer_cast<scene2::Button>(charButtonsNode->getChildByName("fox"));
    _duckBtn = std::dynamic_pointer_cast<scene2::Button>(charButtonsNode->getChildByName("duck"));
    _bunnyBtn = std::dynamic_pointer_cast<scene2::Button>(charButtonsNode->getChildByName("bunny"));

    if (!_catBtn || !_foxBtn || !_duckBtn || !_bunnyBtn) return false;

    _startgame->addListener([this](const std::string& name, bool down) {
        if (!down) return;
        // start button click is local before host or client state changes
        auto sound = _assets->get<Sound>("general_click");
        AudioEngine::get()->play("general_click", sound, false, 1.0f, true);
        _networkCtrl->setPlayerName(_networkCtrl->getPID(), _playerName);
        std::string charStr = selectedCharacterKey();
        _networkCtrl->setPlayerCharacter(_networkCtrl->getPID(), charStr);
        _networkCtrl->pushOutEvent(PlayerNameEvent::allocPlayerNameEvent(_networkCtrl->getPID(), _playerName, charStr));
        if (_networkCtrl->isHost()) {
            _networkCtrl->pushOutEvent(StartGameEvent::allocStartGameEvent());
        }
        else {
            _status = SSStatus::HANDSHAKE;
        }
        _startPressed = true;
        _nameField->releaseFocus();
        });
        
    _nameField->addTypeListener([this](const std::string&, const std::string& value) {
        std::string clamped = value.size() > 12 ? value.substr(0, 12) : value; // max 12 characters for now
        if (clamped != value && _nameField) {
            _nameField->setText(clamped);
        }
        _playerName = clamped;
    });

    _catBtn->addListener([this](const std::string& name, bool down) {
        if (down) {
            onCharacterSelected(CharacterType::CAT);
        }
        });
    _foxBtn->addListener([this](const std::string& name, bool down) {
        if (down) {
            onCharacterSelected(CharacterType::FOX);
        }
        });
    _duckBtn->addListener([this](const std::string& name, bool down) {
        if (down) {
            onCharacterSelected(CharacterType::DUCK);
        }
        });
    _bunnyBtn->addListener([this](const std::string& name, bool down) {
        if (down) {
            onCharacterSelected(CharacterType::BUNNY);
        }
        });

    addChild(scene);
    setActive(false);
    return true;
}

void SelectScene::dispose() {
    if (_active) {
        removeAllChildren();
        _networkCtrl = nullptr;
        _active = false;
    }
}

void SelectScene::onCharacterSelected(CharacterType c) {
    if (isCharacterTakenByOther(c)) {
        // block local selection if another player already claimed it
        auto sound = _assets->get<Sound>("effect_error");
        AudioEngine::get()->play("effect_error", sound, false, 1.0f, true);
        return;
    }

    auto sound = _assets->get<Sound>("character_select");
    AudioEngine::get()->play("character_select", sound, false, 1.0f, true);

    if (_characterChosen && _selectedCharacter == c) {
        // clicking claimed portrait again releases it
        _characterChosen = false;
        _networkCtrl->setPlayerCharacter(_networkCtrl->getPID(), "");
        _networkCtrl->pushOutEvent(PlayerNameEvent::allocPlayerNameEvent(_networkCtrl->getPID(), _playerName, ""));
        _portrait->setVisible(false);
        refreshCharacterPortraitStates();
        configureStartButton();
        return;
    }

    _selectedCharacter = c;
    _characterChosen = true;

    std::string charStr = selectedCharacterKey();
    if (_networkCtrl) {
        _networkCtrl->setPlayerCharacter(_networkCtrl->getPID(), charStr);
        _networkCtrl->pushOutEvent(PlayerNameEvent::allocPlayerNameEvent(_networkCtrl->getPID(), _playerName, charStr));
    }

    auto tex = _assets->get<graphics::Texture>(portraitKey(c));
    if (tex) {
        _portrait->setTexture(tex);
        _portrait->setContentSize(Size(400, 400));
        _portrait->setVisible(true);
    }

    refreshCharacterPortraitStates();
    configureStartButton();
}

std::string SelectScene::characterKey(CharacterType c) const {
    // convert the local enum to the network character key
    switch (c) {
        case CharacterType::CAT:
            return "player_cat";
        case CharacterType::DUCK:
            return "player_duck";
        case CharacterType::BUNNY:
            return "player_bunny";
        default:
            return "player_fox";
    }
}

std::string SelectScene::selectedCharacterKey() const {
    return characterKey(_selectedCharacter);
}

bool SelectScene::characterTypeFromKey(const std::string& key, CharacterType& out) const {
    // convert the stored network character key back to the select enum
    if (key == "player_cat") {
        out = CharacterType::CAT;
        return true;
    }
    if (key == "player_duck") {
        out = CharacterType::DUCK;
        return true;
    }
    if (key == "player_bunny") {
        out = CharacterType::BUNNY;
        return true;
    }
    if (key == "player_fox") {
        out = CharacterType::FOX;
        return true;
    }
    return false;
}

bool SelectScene::isCharacterClaimed(CharacterType c) const {
    // claimed means any player currently owns this portrait
    std::string key = characterKey(c);
    for (auto pid : _networkCtrl->getPlayers()) {
        if (_networkCtrl->hasPlayerCharacter(pid) && _networkCtrl->getPlayerCharacter(pid) == key) {
            return true;
        }
    }
    return _characterChosen && _selectedCharacter == c;
}

bool SelectScene::isCharacterTakenByOther(CharacterType c) const {
    // other-player claims block local clicks
    std::string key = characterKey(c);
    std::string localPid = _networkCtrl->getPID();
    for (auto pid : _networkCtrl->getPlayers()) {
        if (pid != localPid && _networkCtrl->hasPlayerCharacter(pid) &&
            _networkCtrl->getPlayerCharacter(pid) == key) {
            return true;
        }
    }
    return false;
}

void SelectScene::setCharacterButtonColor(const std::shared_ptr<scene2::Button>& button,
                                          const std::string& imageName, Color4 color) {
    auto image = button->getChildByName(imageName);
    image->setColor(color);
}

void SelectScene::refreshCharacterPortraitStates() {
    // gray portraits claimed by any player, including u
    Color4 taken = Color4(120, 120, 120, 180);
    setCharacterButtonColor(_catBtn, "player_cat_button", isCharacterClaimed(CharacterType::CAT) ? taken : Color4::WHITE);
    setCharacterButtonColor(_duckBtn, "player_duck_button", isCharacterClaimed(CharacterType::DUCK) ? taken : Color4::WHITE);
    setCharacterButtonColor(_bunnyBtn, "player_bunny_button", isCharacterClaimed(CharacterType::BUNNY) ? taken : Color4::WHITE);
    setCharacterButtonColor(_foxBtn, "player_fox_button", isCharacterClaimed(CharacterType::FOX) ? taken : Color4::WHITE);
}

void SelectScene::update(float dt) {
    if (!_networkCtrl) return;

    _networkCtrl->updateNet();
    _networkCtrl->customEvents();
    refreshCharacterPortraitStates();
    configureStartButton();

    if (_networkCtrl->isHost() && _networkCtrl->canHostStart() && _networkCtrl->getRandSeed() != 0) {
        _status = SSStatus::HANDSHAKE;
    }

    if (!_networkCtrl->isHost() && _startPressed && !_readySent && _networkCtrl->getPhysEnabled()) {
        _networkCtrl->pushOutEvent(GameStateEvent::allocReady());
        _readySent = true;
    }

    if (_networkCtrl->gameState() == NetworkController::NCGameState::RUNNING) {
        _status = SSStatus::START;
    }
}

void SelectScene::setActive(bool value) {
    if (isActive() == value) return;
    Scene2::setActive(value);

    if (value) {
        _characterChosen = false;
        _startPressed = false;
        _readySent = false;
        _status = SSStatus::SELECT;

        _portrait->setVisible(false);

        _playerName = _networkCtrl->getPlayerName(_networkCtrl->getPID());
        if (_nameField) {
            _nameField->setText(_playerName);
            _nameField->activate();
        }

        CharacterType storedCharacter;
        if (_networkCtrl->hasPlayerCharacter(_networkCtrl->getPID()) &&
            characterTypeFromKey(_networkCtrl->getPlayerCharacter(_networkCtrl->getPID()), storedCharacter)) {
            // preselect only if this player already chose a character
            _selectedCharacter = storedCharacter;
            _characterChosen = true;
            auto tex = _assets->get<graphics::Texture>(portraitKey(storedCharacter));
            _portrait->setTexture(tex);
            _portrait->setContentSize(Size(400, 400));
            _portrait->setVisible(true);
        }

        _catBtn->activate();
        _foxBtn->activate();
        _duckBtn->activate();
        _bunnyBtn->activate();
        refreshCharacterPortraitStates();

        if (_networkCtrl && _networkCtrl->isHost()) {
            _networkCtrl->unreadyPlayers();
            _networkCtrl->rerollRandSeed();
            CULog("send map init");
            _networkCtrl->pushOutEvent(InitMapEvent::allocInitMapEvent(_networkCtrl->getRandSeed()));
            _startgame->deactivate();
        }

        configureStartButton();

    }
    else {
        _startgame->deactivate();
        _startgame->setDown(false);
        _catBtn->deactivate();
        _foxBtn->deactivate();
        _duckBtn->deactivate();
        _bunnyBtn->deactivate();
        if (_nameField) {
            _nameField->deactivate();
        }
        _startPressed = false;
        _readySent = false;
    }
}

void SelectScene::configureStartButton() {
    if (_status == SSStatus::SELECT) {
        auto text = _networkCtrl->isHost() ? "Waiting..." : "Ready";
        updateText(_startgame, text);
        if (!_networkCtrl->isHost() && _characterChosen) _startgame->activate();
    }
    else if (_status == SSStatus::HANDSHAKE) {
        auto text = _networkCtrl->isHost() ? "Start" : "Waiting...";
        updateText(_startgame, text);
        if (_networkCtrl->isHost() && _characterChosen) _startgame->activate();
    }
    else {
        updateText(_startgame, "Starting");
        _startgame->deactivate();
    }
}

void SelectScene::updateText(const std::shared_ptr<scene2::Button>& button, const std::string text) {
    auto label = std::dynamic_pointer_cast<scene2::Label>(button->getChildByName("Start"));
    label->setText(text);

}
