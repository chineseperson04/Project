#include "AppDelegate.h"
#include "GameScene.h"
#include "GameConsts.h"

USING_NS_CC;

AppDelegate::AppDelegate() {}
AppDelegate::~AppDelegate() {}

/**
 * 设置 OpenGL 上下文属性
 * 分别对应：颜色深度（RGBA）、深度缓冲、模板缓冲
 */
void AppDelegate::initGLContextAttrs() {
    GLContextAttrs glContextAttrs = { 8, 8, 8, 8, 24, 8, 0 };
    GLView::setGLContextAttrs(glContextAttrs);
}

/**
 * 应用启动完成后调用
 * 初始化导演、创建窗口、设置设计分辨率并运行游戏场景
 */
bool AppDelegate::applicationDidFinishLaunching() {
    auto director = Director::getInstance();
    auto glview = director->getOpenGLView();

    if (!glview) {
        // 创建调试窗口（大小为设计分辨率的一半）
        glview = GLViewImpl::createWithRect("CardGame",
            Rect(0, 0, GameConsts::kDesignWidth * 0.5f, GameConsts::kDesignHeight * 0.5f));
        director->setOpenGLView(glview);
    }

    // 设置设计分辨率（适配手机）
    glview->setDesignResolutionSize(
        GameConsts::kDesignWidth,
        GameConsts::kDesignHeight,
        ResolutionPolicy::FIXED_WIDTH
    );

    // 显示帧率，设置动画间隔
    director->setDisplayStats(true);
    director->setAnimationInterval(1.0f / 60);

    // 运行游戏主场景
    auto scene = GameScene::createScene();
    director->runWithScene(scene);

    return true;
}

/**
 * 应用进入后台（暂停动画）
 */
void AppDelegate::applicationDidEnterBackground() {
    Director::getInstance()->stopAnimation();
}

/**
 * 应用回到前台（恢复动画）
 */
void AppDelegate::applicationWillEnterForeground() {
    Director::getInstance()->startAnimation();
}