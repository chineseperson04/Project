/**
 * @file GameModelFromLevelGenerator.h
 * @brief 从JSON文件生成游戏数据模型的服务
 */
#pragma once

#include "GameModel.h"
#include "GameConsts.h"
#include "cocos2d.h"
#include "json/document.h"
#include <vector>
#include <string>

 /**
  * @class GameModelFromLevelGenerator
  * @brief 关卡数据生成器：读取JSON配置文件并构造GameModel对象
  */
class GameModelFromLevelGenerator {
public:
    /**
     * @brief 生成指定关卡的GameModel
     * @param levelId 关卡ID（用于拼装文件名，如 level_1.json）
     * @return 生成的GameModel，失败时返回默认数据
     */
    static std::shared_ptr<GameModel> generate(int levelId) {
        CCLOG("generate(%d) started", levelId);

        // 构建JSON文件路径
        std::string filename = "levels/level_" + std::to_string(levelId) + ".json";
        CCLOG("Filename: %s", filename.c_str());

        // 获取FileUtils实例
        auto fileUtils = cocos2d::FileUtils::getInstance();
        if (!fileUtils) {
            CCLOG("FileUtils is null!");
            return nullptr;
        }
        CCLOG("FileUtils OK");

        // 查找文件完整路径
        std::string fullPath = fileUtils->fullPathForFilename(filename);
        CCLOG("Full path: %s", fullPath.c_str());

        // 如果找不到文件，使用默认数据
        if (fullPath.empty()) {
            CCLOG("File not found: %s", filename.c_str());
            return generateDefaultGameModel();
        }

        // 读取文件内容
        std::string content = fileUtils->getStringFromFile(fullPath);
        if (content.empty()) {
            CCLOG("File is empty: %s", fullPath.c_str());
            return generateDefaultGameModel();
        }
        CCLOG("File content size: %zu bytes", content.size());

        // 解析JSON
        rapidjson::Document doc;
        doc.Parse<0>(content.c_str());
        if (doc.HasParseError()) {
            CCLOG("JSON parse error: %d", doc.GetParseError());
            return generateDefaultGameModel();
        }
        CCLOG("JSON parsed successfully");

        // 创建GameModel对象
        auto gameModel = std::make_shared<GameModel>();
        if (!gameModel) {
            CCLOG("Failed to create GameModel");
            return nullptr;
        }
        CCLOG("GameModel created");

        // 依次解析主牌区、底牌堆、备用牌堆
        if (!parsePlayfield(doc, gameModel)) {
            CCLOG("parsePlayfield failed");
            return generateDefaultGameModel();
        }
        CCLOG("parsePlayfield OK, cards=%zu", gameModel->getPlayfieldCards().size());

        if (!parseStack(doc, gameModel)) {
            CCLOG("parseStack failed");
            return generateDefaultGameModel();
        }
        CCLOG("parseStack OK");

        if (!parseStock(doc, gameModel)) {
            CCLOG("parseStock failed");
            return generateDefaultGameModel();
        }
        CCLOG("parseStock OK, stock count=%d", gameModel->getStockCount());

        CCLOG("Level %d loaded successfully!", levelId);
        return gameModel;
    }

    /**
     * @brief 生成默认的游戏数据（当JSON文件不存在或解析失败时使用）
     * @return 默认的GameModel对象
     */
    static std::shared_ptr<GameModel> generateDefaultGameModel() {
        CCLOG("Generating default game model with 6 cards");
        auto gameModel = std::make_shared<GameModel>();

        // 主牌区：6张牌（硬编码数据）
        std::vector<std::tuple<int, int, int, float, float, int>> playfieldData = {
            std::make_tuple(1000, 7, 0, 250, 1500, 10),
            std::make_tuple(1001, 4, 0, 850, 1500, 10),
            std::make_tuple(1002, 6, 0, 300, 1380, 10),
            std::make_tuple(1003, 5, 0, 800, 1380, 10),
            std::make_tuple(1004, 4, 1, 350, 1260, 10),
            std::make_tuple(1005, 3, 3, 750, 1260, 10)
        };

        for (size_t i = 0; i < playfieldData.size(); ++i) {
            const auto& tuple = playfieldData[i];
            int id = std::get<0>(tuple);
            int face = std::get<1>(tuple);
            int suit = std::get<2>(tuple);
            float x = std::get<3>(tuple);
            float y = std::get<4>(tuple);
            int z = std::get<5>(tuple);

            auto card = std::make_shared<CardModel>(id, (CardFaceType)face, (CardSuitType)suit);
            card->setPosition(cocos2d::Vec2(x, y));
            card->setZIndex(z);
            card->setBlocked(false);
            gameModel->addPlayfieldCard(card);

            CCLOG("   Default card: id=%d, face=%d, suit=%d, pos=(%.1f,%.1f)",
                id, face, suit, x, y);
        }

        // 底牌堆
        auto stackCard = std::make_shared<CardModel>(
            2001, CardFaceType::CFT_THREE, CardSuitType::CST_DIAMONDS
            );
        stackCard->setPosition(cocos2d::Vec2(780, 450));
        stackCard->setZIndex(100);
        gameModel->setStackTopCard(stackCard);
        CCLOG("   Default stack card: id=2001, face=3, suit=1");

        // 备用牌堆：5张牌
        std::vector<std::tuple<int, int, int>> stockData = {
            std::make_tuple(5000, 5, 2),
            std::make_tuple(5001, 6, 2),
            std::make_tuple(5002, 7, 2),
            std::make_tuple(5003, 8, 2),
            std::make_tuple(5004, 9, 2)
        };

        for (size_t i = 0; i < stockData.size(); ++i) {
            const auto& tuple = stockData[i];
            int id = std::get<0>(tuple);
            int face = std::get<1>(tuple);
            int suit = std::get<2>(tuple);
            auto stockCard = std::make_shared<CardModel>(
                id, (CardFaceType)face, (CardSuitType)suit
                );
            gameModel->addStockCard(stockCard);
            CCLOG("   Default stock card: id=%d, face=%d, suit=%d", id, face, suit);
        }

        CCLOG("Default game model generated: playfield=%zu, stock=%d",
            gameModel->getPlayfieldCards().size(), gameModel->getStockCount());
        return gameModel;
    }

private:
    /**
     * @brief 加载JSON文件并解析到Document
     * @param filename 文件名
     * @param doc 输出解析后的Document
     * @return 是否成功
     */
    static bool loadJsonFile(const std::string& filename, rapidjson::Document& doc) {
        CCLOG("Loading file: %s", filename.c_str());

        auto fileUtils = cocos2d::FileUtils::getInstance();
        if (!fileUtils) {
            CCLOG("FileUtils is null!");
            return false;
        }

        // 获取完整路径
        std::string fullPath = fileUtils->fullPathForFilename(filename);
        if (fullPath.empty()) {
            CCLOG("File not found: %s", filename.c_str());

            // 打印搜索路径用于调试
            std::vector<std::string> searchPaths = fileUtils->getSearchPaths();
            CCLOG("Search paths (%zu):", searchPaths.size());
            for (size_t i = 0; i < searchPaths.size(); ++i)
                CCLOG("[%zu] %s", i, searchPaths[i].c_str());

            // 尝试加上Resources前缀
            std::string tryPath = "Resources/" + filename;
            fullPath = fileUtils->fullPathForFilename(tryPath);
            if (fullPath.empty()) return false;
            CCLOG("Found with 'Resources/' prefix: %s", fullPath.c_str());
        }

        CCLOG("Full path: %s", fullPath.c_str());

        // 读取文件内容
        std::string content = fileUtils->getStringFromFile(fullPath);
        if (content.empty()) {
            CCLOG("File is empty: %s", fullPath.c_str());
            return false;
        }

        // 解析JSON
        doc.Parse<0>(content.c_str());
        if (doc.HasParseError()) {
            CCLOG("JSON parse error");
            return false;
        }
        return true;
    }

    // ---------- 主牌区解析 ----------
    static bool parsePlayfield(const rapidjson::Document& doc, std::shared_ptr<GameModel> model) {
        if (!doc.HasMember("playfield") || !doc["playfield"].IsArray()) {
            CCLOG("Missing 'playfield' array in JSON");
            return false;
        }

        const auto& playfieldArray = doc["playfield"].GetArray();
        for (rapidjson::SizeType i = 0; i < playfieldArray.Size(); ++i) {
            const auto& item = playfieldArray[i];
            int id = item.HasMember("id") ? item["id"].GetInt() : 1000 + i;
            int face = item.HasMember("face") ? item["face"].GetInt() : 0;
            int suit = item.HasMember("suit") ? item["suit"].GetInt() : 0;
            float x = item.HasMember("x") ? item["x"].GetFloat() : 0.0f;
            float y = item.HasMember("y") ? item["y"].GetFloat() : 0.0f;
            int z = item.HasMember("z") ? item["z"].GetInt() : 10;

            auto card = std::make_shared<CardModel>(id, (CardFaceType)face, (CardSuitType)suit);
            card->setPosition(cocos2d::Vec2(x, y));
            card->setZIndex(z);
            card->setBlocked(false);
            model->addPlayfieldCard(card);

            CCLOG("   Loaded playfield card: id=%d, face=%d, suit=%d, pos=(%.1f,%.1f), z=%d",
                id, face, suit, x, y, z);
        }
        return true;
    }

    // ---------- 底牌堆解析 ----------
    static bool parseStack(const rapidjson::Document& doc, std::shared_ptr<GameModel> model) {
        if (!doc.HasMember("stack") || !doc["stack"].IsObject()) {
            CCLOG("Missing 'stack' object in JSON");
            return false;
        }

        const auto& stack = doc["stack"];
        int id = stack.HasMember("id") ? stack["id"].GetInt() : 2001;
        int face = stack.HasMember("face") ? stack["face"].GetInt() : 1;
        int suit = stack.HasMember("suit") ? stack["suit"].GetInt() : 0;
        float x = stack.HasMember("x") ? stack["x"].GetFloat() : 0.0f;
        float y = stack.HasMember("y") ? stack["y"].GetFloat() : 0.0f;

        auto stackCard = std::make_shared<CardModel>(id, (CardFaceType)face, (CardSuitType)suit);
        stackCard->setPosition(cocos2d::Vec2(x, y));
        stackCard->setZIndex(100);  // 底牌显示在最上层
        model->setStackTopCard(stackCard);

        CCLOG("   Loaded stack card: id=%d, face=%d, suit=%d, pos=(%.1f,%.1f)",
            id, face, suit, x, y);
        return true;
    }

    // ---------- 备用牌堆解析 ----------
    static bool parseStock(const rapidjson::Document& doc, std::shared_ptr<GameModel> model) {
        if (!doc.HasMember("stock")) {
            CCLOG("Missing 'stock' in JSON");
            return false;
        }

        const auto& stock = doc["stock"];
        if (stock.IsObject())
            return parseStockObject(stock, model);
        else if (stock.IsArray())
            return parseStockArray(stock, model);
        else {
            CCLOG("Invalid 'stock' format in JSON");
            return false;
        }
    }

    // 解析对象格式的备用堆（批量生成连续点数）
    static bool parseStockObject(const rapidjson::Value& stock, std::shared_ptr<GameModel> model) {
        int count = stock.HasMember("count") ? stock["count"].GetInt() : 5;
        int startFace = stock.HasMember("startFace") ? stock["startFace"].GetInt() : 6;
        int suit = stock.HasMember("suit") ? stock["suit"].GetInt() : 2;

        for (int i = 0; i < count; ++i) {
            auto card = std::make_shared<CardModel>(
                5000 + i,
                (CardFaceType)(startFace + i),
                (CardSuitType)suit
                );
            model->addStockCard(card);
            CCLOG("   Loaded stock card %d: face=%d, suit=%d", i, startFace + i, suit);
        }
        return true;
    }

    // 解析数组格式的备用堆（每张牌单独指定）
    static bool parseStockArray(const rapidjson::Value& stockArray, std::shared_ptr<GameModel> model) {
        for (rapidjson::SizeType i = 0; i < stockArray.Size(); ++i) {
            const auto& item = stockArray[i];
            int id = item.HasMember("id") ? item["id"].GetInt() : 5000 + i;
            int face = item.HasMember("face") ? item["face"].GetInt() : 6 + i;
            int suit = item.HasMember("suit") ? item["suit"].GetInt() : 2;

            auto card = std::make_shared<CardModel>(id, (CardFaceType)face, (CardSuitType)suit);
            model->addStockCard(card);
            CCLOG("   Loaded stock card: id=%d, face=%d, suit=%d", id, face, suit);
        }
        return true;
    }
};