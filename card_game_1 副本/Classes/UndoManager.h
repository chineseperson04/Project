/**
 * @file UndoManager.h
 * @brief 回退功能管理器
 * @details 维护操作历史栈，实现悔棋功能
 */
#pragma once
#include "CardModel.h"
#include <stack>
#include <memory>

 /**
  * @enum UndoActionType
  * @brief 回退操作类型
  */
enum class UndoActionType {
    PLAYFIELD_TO_STACK, // 桌面牌移到底牌堆（匹配）
    STOCK_TO_STACK      // 备用牌翻到底牌堆
};

/**
 * @struct UndoStep
 * @brief 单步回退数据
 */
struct UndoStep {
    UndoActionType type;                    // 操作类型
    std::shared_ptr<CardModel> cardMoved;   // 被移动的牌
    std::shared_ptr<CardModel> oldStackTop; // 原来的底牌
    cocos2d::Vec2 originalPos;              // 原始位置
};

/**
 * @class UndoManager
 * @brief 回退历史栈管理器
 */
class UndoManager {
public:
    UndoManager() {}

    /**
     * @brief 记录一步操作
     * @param step 回退步骤数据
     */
    void pushStep(const UndoStep& step) {
        _history.push(step);
    }

    /**
     * @brief 是否有可回退的操作
     * @return true=有历史记录，false=无
     */
    bool hasUndo() const { return !_history.empty(); }

    /**
     * @brief 弹出最近一步操作
     * @return UndoStep 最近的操作步骤
     */
    UndoStep popStep() {
        if (_history.empty()) return {};
        UndoStep step = _history.top();
        _history.pop();
        return step;
    }

    /**
     * @brief 清空历史记录
     */
    void clear() {
        while (!_history.empty()) {
            _history.pop();
        }
    }

private:
    std::stack<UndoStep> _history;  // 操作历史栈
};