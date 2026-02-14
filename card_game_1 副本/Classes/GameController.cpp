#include "GameController.h"
#include "GameModelFromLevelGenerator.h"
#include "GameConsts.h"
#include "GameScene.h" 

USING_NS_CC;

// =============================================================
// 生命周期与初始化
// =============================================================

/**
 * 静态工厂方法：创建GameController实例
 * @return 自动释放的GameController对象，失败返回nullptr
 */
GameController* GameController::create() {
    GameController* pRet = new(std::nothrow) GameController();
    if (pRet && pRet->init()) {
        pRet->autorelease();  // 加入自动内存管理
        return pRet;
    }
    delete pRet;
    return nullptr;
}

/**
 * 初始化控制器
 * @return 初始化是否成功
 * @note 创建UndoManager实例，使用unique_ptr自动管理内存
 */
bool GameController::init() {
    _undoManager = std::unique_ptr<UndoManager>(new UndoManager());
    return true;
}

/**
 * 开始指定关卡的游戏
 * @param levelId 关卡ID，用于加载对应配置
 * @note 游戏主入口，按顺序执行：数据初始化→视图创建→卡牌布局→状态检查
 */
void GameController::startGame(int levelId) {
    // 1. 初始化数据和视图
    initLevelData(levelId);
    initViewLayers();

    // 2. 创建各个区域
    createTableCards();
    setupInitialStack();
    setupInitialStock();
    createHUDButtons();

    // 3. 初始状态检查
    refreshPlayfieldStatus();
    checkGameState();
}

/**
 * 初始化关卡数据
 * @param levelId 关卡ID
 * @note 通过GameModelFromLevelGenerator服务生成游戏数据模型
 */
void GameController::initLevelData(int levelId) {
    _gameModel = GameModelFromLevelGenerator::generate(levelId);
}

/**
 * 初始化视图层
 * @note 创建GameView并retain，确保在整个控制器生命周期内有效
 */
void GameController::initViewLayers() {
    _gameView = GameView::create();
    _gameView->retain();  // 手动增加引用计数，防止被自动释放
}

/**
 * 创建桌面牌区的所有卡牌
 * @note 遍历GameModel中的桌面牌数据，为每张牌创建视图并设置点击回调
 */
void GameController::createTableCards() {
    for (auto& card : _gameModel->getPlayfieldCards()) {
        auto cardView = CardView::create(card);
        // 绑定点击回调：点击卡牌时触发handleCardClick
        cardView->setClickCallback([this](int id) {
            this->handleCardClick(id);
            });
        // 将卡牌添加到GameView，使用Model中配置的位置和层级
        _gameView->addCardView(cardView, card->getPosition(), card->getZIndex());
    }
}

/**
 * 设置初始底牌堆
 * @note 从Model获取底牌数据，创建视图并放置在固定位置
 */
void GameController::setupInitialStack() {
    auto stackCard = _gameModel->getStackTopCard();
    if (stackCard) {
        auto stackView = CardView::create(stackCard);
        Vec2 pos(GameConsts::kStackPosX, GameConsts::kStackPosY);
        stackView->setPosition(pos);
        stackCard->setPosition(pos); // 同步Model位置，用于撤销时恢复
        _gameView->addCardView(stackView, pos, 100); // 底牌层级设为100（较高）
    }
}

/**
 * 设置初始备用牌堆
 * @note 创建备用堆视图，并绑定点击回调
 */
void GameController::setupInitialStock() {
    auto onStockClick = [this]() { this->handleStockClick(); };
    _gameView->refreshStockPile(_gameModel->getStockCards(), onStockClick);
}

/**
 * 创建HUD按钮（撤销、重启）
 * @note 按钮位置使用常量配置，便于调整
 */
void GameController::createHUDButtons() {
    // 回退按钮 (右下)
    _gameView->createUndoButton(Vec2(850, 200), [this]() {
        this->onUndoClicked();
        });

    // 重启按钮 (左下) - 直接替换当前场景为新GameScene
    _gameView->createRestartButton(Vec2(240, 200), [this]() {
        auto scene = GameScene::createScene();
        Director::getInstance()->replaceScene(scene);
        });
}

// =============================================================
// 翻牌逻辑 (Stock)
// =============================================================

/**
 * 处理备用堆点击事件
 * @note 当备用堆有牌时，弹出顶部牌准备移至底牌堆
 *       使用performFunctionInCocosThread防止在动画回调中直接操作UI导致崩溃
 */
void GameController::handleStockClick() {
    if (!_gameModel->hasStockCards()) {
        checkGameState();  // 无牌时检查游戏状态（可能失败）
        return;
    }

    // 1. 从Model中弹出备用堆顶部牌
    auto newCard = _gameModel->popStockCard();

    // 2. 使用调度器延迟UI操作，确保在主线程安全执行
    Director::getInstance()->getScheduler()->performFunctionInCocosThread([this, newCard]() {
        this->performStockFlip(newCard);
        });
}

/**
 * 执行备用牌到底牌堆的翻牌动画
 * @param newCard 被翻出的新卡牌
 * @note 包含：刷新备用堆视觉、创建飞行卡牌、隐藏旧底牌、更新Model、记录撤销、播放动画
 */
void GameController::performStockFlip(std::shared_ptr<CardModel> newCard) {
    // 1. 刷新备用堆（视觉上少一张）
    _gameView->refreshStockPile(_gameModel->getStockCards(), [this]() {
        this->handleStockClick();  // 重新绑定点击回调
        });

    // 2. 创建飞行的卡牌（从备用堆位置到底牌堆位置）
    auto cardView = CardView::create(newCard);
    Vec2 startPos(GameConsts::kStockPosX, GameConsts::kStockPosY);
    Vec2 endPos(GameConsts::kStackPosX, GameConsts::kStackPosY);

    cardView->setPosition(startPos);
    _gameView->addCardView(cardView, startPos, 200); // 飞行中的卡牌层级更高

    // 3. 隐藏旧底牌（准备被替换）
    auto oldStackTop = _gameModel->getStackTopCard();
    if (oldStackTop) {
        auto oldView = _gameView->getCardViewById(oldStackTop->getId());
        if (oldView) oldView->setVisible(false);
    }

    // 4. 更新Model：设置新底牌
    _gameModel->setStackTopCard(newCard);

    // 5. 记录Undo操作
    UndoStep step;
    step.type = UndoActionType::STOCK_TO_STACK;  // 备用堆→底牌堆
    step.cardMoved = newCard;
    step.oldStackTop = oldStackTop;
    step.originalPos = startPos;  // 记录原始位置用于撤销时飞回
    if (_undoManager) _undoManager->pushStep(step);

    // 6. 播放移动动画，完成后检查游戏状态
    _gameView->playCardMoveAnim(newCard->getId(), endPos, [this]() {
        this->checkGameState();
        });
}

// =============================================================
// 桌面卡牌交互逻辑 (Playfield)
// =============================================================

/**
 * 处理桌面卡牌点击事件
 * @param cardId 被点击的卡牌ID
 * @note 核心匹配逻辑：获取点击的卡牌和当前底牌，尝试匹配，成功则执行
 */
void GameController::handleCardClick(int cardId) {
    auto clickedCard = _gameModel->getCardById(cardId);
    auto stackTop = _gameModel->getStackTopCard();

    if (!clickedCard || !stackTop) return;

    if (tryMatch(clickedCard, stackTop)) {
        executeMatch(clickedCard);
    }
}

/**
 * 判断两张卡牌是否可匹配
 * @param clickCard 点击的桌面牌
 * @param stackCard 当前底牌
 * @return true=可匹配，false=不可匹配
 * @note 匹配规则：点数差1 或 (A和K的循环匹配)
 *       无花色限制，符合需求文档
 */
bool GameController::tryMatch(std::shared_ptr<CardModel> clickCard, std::shared_ptr<CardModel> stackCard) {
    int face1 = (int)clickCard->getFace();
    int face2 = (int)stackCard->getFace();

    // 规则1：点数相差1
    if (abs(face1 - face2) == 1) return true;
    // 规则2：A(1)和K(13)循环匹配
    if ((face1 == 1 && face2 == 13) || (face1 == 13 && face2 == 1)) return true;

    return false;
}

/**
 * 执行匹配操作
 * @param clickCard 被点击的桌面牌（将要移到底牌堆）
 * @note 包含：记录撤销、隐藏旧底牌、更新Model、播放动画、刷新状态
 */
void GameController::executeMatch(std::shared_ptr<CardModel> clickCard) {
    auto oldStackTop = _gameModel->getStackTopCard();

    // 1. 记录Undo
    UndoStep step;
    step.type = UndoActionType::PLAYFIELD_TO_STACK;  // 桌面牌→底牌堆
    step.cardMoved = clickCard;
    step.oldStackTop = oldStackTop;
    step.originalPos = clickCard->getPosition();  // 记录原始桌面位置
    if (_undoManager) _undoManager->pushStep(step);

    // 2. 隐藏旧底牌（视觉上消失）
    if (oldStackTop) {
        auto oldView = _gameView->getCardViewById(oldStackTop->getId());
        if (oldView) {
            oldView->setLocalZOrder(-1);  // 移到底层，避免遮挡
            oldView->setVisible(false);
        }
    }

    // 3. 更新Model：新底牌 = 点击的牌，并从桌面牌区移除
    _gameModel->setStackTopCard(clickCard);
    _gameModel->removePlayfieldCard(clickCard);

    // 4. 播放移动动画（桌面牌飞到底牌堆位置）
    Vec2 stackPos(GameConsts::kStackPosX, GameConsts::kStackPosY);
    _gameView->playCardMoveAnim(clickCard->getId(), stackPos, [this]() {
        this->refreshPlayfieldStatus();  // 刷新桌面牌的可点击状态（可能解封新牌）
        this->checkGameState();
        });
}

// =============================================================
// 回退逻辑 (Undo)
// =============================================================

/**
 * 处理撤销按钮点击
 * @note 从UndoManager弹出最近操作，根据操作类型执行反向动画和Model恢复
 */
void GameController::onUndoClicked() {
    if (!_undoManager || !_undoManager->hasUndo()) return;

    UndoStep step = _undoManager->popStep();

    // 处理桌面牌→底牌堆的撤销
    if (step.type == UndoActionType::PLAYFIELD_TO_STACK) {
        auto currentStack = step.cardMoved;   // 当前底牌（即被移动的那张牌）
        auto prevStack = step.oldStackTop;    // 之前的底牌

        // 恢复Model：底牌换回旧牌，被移动的牌放回桌面
        _gameModel->setStackTopCard(prevStack);
        _gameModel->addPlayfieldCard(currentStack);

        // 显示旧底牌
        if (prevStack) {
            auto oldView = _gameView->getCardViewById(prevStack->getId());
            if (oldView) {
                oldView->setVisible(true);
                oldView->setLocalZOrder(10);  // 恢复到底牌正常层级
            }
        }

        // 将被移动的牌飞回桌面原位
        _gameView->playCardMoveAnim(currentStack->getId(), step.originalPos, [this]() {
            this->refreshPlayfieldStatus();  // 刷新桌面牌的可点击状态
            });
    }
    // 处理备用堆→底牌堆的撤销
    else if (step.type == UndoActionType::STOCK_TO_STACK) {
        auto currentStack = step.cardMoved;   // 当前底牌（从备用堆翻出的牌）
        auto prevStack = step.oldStackTop;    // 之前的底牌

        // 恢复Model：底牌换回旧牌，被移动的牌放回备用堆
        _gameModel->setStackTopCard(prevStack);
        _gameModel->addStockCard(currentStack);

        // 显示旧底牌
        if (prevStack) {
            auto oldView = _gameView->getCardViewById(prevStack->getId());
            if (oldView) oldView->setVisible(true);
        }

        // 将被移动的牌飞回备用堆位置
        _gameView->playCardMoveAnim(currentStack->getId(), step.originalPos, [this, currentStack]() {
            auto view = _gameView->getCardViewById(currentStack->getId());
            if (view) view->removeFromParent();  // 飞回后从场景移除（备用堆不显示具体牌）

            // 刷新备用牌堆显示（显示剩余牌的张数图标）
            auto onStockClick = [this]() { this->handleStockClick(); };
            _gameView->refreshStockPile(_gameModel->getStockCards(), onStockClick);

            this->checkGameState();
            });
    }
}

// =============================================================
// 状态检测逻辑
// =============================================================

/**
 * 刷新桌面牌的被遮挡状态
 * @note 遍历所有桌面牌，根据Y坐标判断是否被下方牌遮挡
 *       被遮挡的牌设置为不可点击（灰色显示）
 */
void GameController::refreshPlayfieldStatus() {
    auto& cards = _gameModel->getPlayfieldCards();

    for (auto& cardA : cards) {
        bool isBlocked = false;
        Rect rectA(cardA->getPosition().x - 50, cardA->getPosition().y - 70, 100, 140);

        // 检查是否有任何其他牌遮挡cardA
        for (auto& cardB : cards) {
            if (cardA == cardB) continue;
            // 判定规则：Y坐标较小(屏幕下方)的牌 挡住 Y坐标较大(屏幕上方)的牌
            if (cardB->getPosition().y < cardA->getPosition().y) {
                Rect rectB(cardB->getPosition().x - 50, cardB->getPosition().y - 70, 100, 140);
                if (rectA.intersectsRect(rectB)) {
                    isBlocked = true;
                    break;
                }
            }
        }

        // 更新Model和View的状态
        cardA->setBlocked(isBlocked);
        auto view = _gameView->getCardViewById(cardA->getId());
        if (view) view->setEnabled(!isBlocked);  // 被遮挡的牌不可点击
    }
}

/**
 * 检查是否存在可执行的移动
 * @return true=至少有一个可匹配的桌面牌，false=无移动可能
 * @note 遍历所有未被遮挡的桌面牌，检查是否与当前底牌匹配
 */
bool GameController::hasAvailableMoves() {
    auto stackTop = _gameModel->getStackTopCard();
    if (!stackTop) return false;

    for (auto& card : _gameModel->getPlayfieldCards()) {
        if (!card->isBlocked()) {  // 只检查未被遮挡的牌
            if (tryMatch(card, stackTop)) return true;
        }
    }
    return false;
}

/**
 * 检查游戏状态（胜利/失败）
 * @note 胜利条件：桌面牌区为空
 *       失败条件：备用堆为空 且 无任何可匹配的桌面牌
 */
void GameController::checkGameState() {
    // 胜利：所有桌面牌被消除
    if (_gameModel->getPlayfieldCards().empty()) {
        cocos2d::log("Level cleared!");
        _gameView->showWinLabel();
        return;
    }

    // 失败条件判断
    bool isStockEmpty = !_gameModel->hasStockCards();
    bool canMove = hasAvailableMoves();

    if (isStockEmpty && !canMove) {
        cocos2d::log("GAME OVER");
        _gameView->showGameOverLabel();
    }
}