/**
 * @file GameModel.h
 * @brief 游戏运行时全局数据
 */
#pragma once
#include "CardModel.h"
#include <vector>
#include <memory>
#include <algorithm>

 /**
  * @class GameModel
  * @brief 游戏数据总模型，持有所有卡牌数据
  */
class GameModel {
public:
    using CardPtr = std::shared_ptr<CardModel>;

    // ===== 主牌区操作 =====
    /// 添加一张牌到桌面
    void addPlayfieldCard(CardPtr card) { _playfieldCards.push_back(card); }
    /// 从桌面移除指定卡牌
    void removePlayfieldCard(CardPtr card) {
        _playfieldCards.erase(
            std::remove(_playfieldCards.begin(), _playfieldCards.end(), card),
            _playfieldCards.end()
        );
    }
    /// 获取所有桌面卡牌
    const std::vector<CardPtr>& getPlayfieldCards() const { return _playfieldCards; }
    /// 根据ID查找卡牌
    CardPtr getCardById(int id) {
        for (auto& card : _playfieldCards) if (card->getId() == id) return card;
        return nullptr;
    }

    // ===== 底牌堆操作 =====
    /// 获取当前底牌
    CardPtr getStackTopCard() const { return _stackTopCard; }
    /// 设置当前底牌
    void setStackTopCard(CardPtr card) { _stackTopCard = card; }

    // ===== 备用牌堆操作 =====
    /// 添加一张牌到备用堆
    void addStockCard(CardPtr card) { _stockCards.push_back(card); }
    /// 从备用堆弹出顶部牌
    CardPtr popStockCard() {
        if (_stockCards.empty()) return nullptr;
        CardPtr card = _stockCards.back();
        _stockCards.pop_back();
        return card;
    }
    /// 获取所有备用牌
    const std::vector<CardPtr>& getStockCards() const { return _stockCards; }
    /// 判断备用堆是否有牌
    bool hasStockCards() const { return !_stockCards.empty(); }
    /// 获取备用牌数量
    int getStockCount() const { return (int)_stockCards.size(); }

private:
    std::vector<CardPtr> _playfieldCards; // 桌面待消除的牌
    std::vector<CardPtr> _stockCards;     // 左下角的备用牌
    CardPtr _stackTopCard;                // 右下角的当前底牌
};