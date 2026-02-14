/**
 * @file CardModel.h
 * @brief 卡牌数据模型
 */
#pragma once
#include "cocos2d.h"
#include "GameConsts.h"

 /**
  * @class CardModel
  * @brief 卡牌基础数据类，存储卡牌的核心属性和状态
  */
class CardModel {
public:
    /**
     * @brief 构造函数
     * @param id 卡牌唯一ID
     * @param face 点数
     * @param suit 花色
     */
    CardModel(int id, CardFaceType face, CardSuitType suit)
        : _id(id), _face(face), _suit(suit), _isBlocked(false), _zIndex(0) {
    }

    // ===== 基础属性 =====
    /// 获取卡牌唯一ID
    int getId() const { return _id; }
    /// 获取点数
    CardFaceType getFace() const { return _face; }
    /// 获取花色
    CardSuitType getSuit() const { return _suit; }

    // ===== 位置与层级 =====
    /// 获取逻辑坐标
    cocos2d::Vec2 getPosition() const { return _position; }
    /// 设置逻辑坐标
    void setPosition(const cocos2d::Vec2& pos) { _position = pos; }
    /// 获取渲染层级
    int getZIndex() const { return _zIndex; }
    /// 设置渲染层级
    void setZIndex(int z) { _zIndex = z; }

    // ===== 逻辑状态 =====
    /// 判断是否被遮挡（不可点击）
    bool isBlocked() const { return _isBlocked; }
    /// 设置遮挡状态
    void setBlocked(bool val) { _isBlocked = val; }

private:
    int _id;                // 唯一ID
    CardFaceType _face;     // 点数
    CardSuitType _suit;     // 花色
    bool _isBlocked;        // 是否被遮挡（不可点击）
    cocos2d::Vec2 _position;// 逻辑坐标
    int _zIndex;            // 渲染层级
};