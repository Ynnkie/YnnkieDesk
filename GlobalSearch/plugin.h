#pragma once

#ifdef LIBRARY
#define LIB_EXPORT Q_DECL_EXPORT
#else
#define LIB_EXPORT Q_DECL_IMPORT
#endif

#include "plugininterface.h"

class LIB_EXPORT Plugin : public PluginInterface
{
    Q_OBJECT
public:
    Plugin();
    QString name();
    QWidget* getWidget();
};

// 显示调用动态库时需要使用使用
extern "C"{
    LIB_EXPORT PluginInterface* getDllObject(); // 获取类Dll的对象
    LIB_EXPORT void releseDllObject(PluginInterface* pdll); // 删除类Dll的对象
}
