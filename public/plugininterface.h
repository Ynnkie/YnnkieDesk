#include <QObject>

class PluginInterface : public QObject
{
public:
    PluginInterface() = default;
    virtual ~PluginInterface() = default;
    virtual QString name() = 0;
    virtual QWidget* getWidget() = 0;
};
