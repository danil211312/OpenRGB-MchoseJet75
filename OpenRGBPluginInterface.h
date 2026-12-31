#pragma once
#include <QtPlugin>
#include <QWidget>
#include <QString>

#define OPENRGB_PLUGIN_API_VERSION 3

struct OpenRGBPluginInfo
{
    std::string Name;
    std::string Description;
    std::string Version;
    std::string Commit;
    std::string URL;
    int         Location;
    std::string Label;
    std::string TabLabel;
    QIcon       Icon;
};

enum
{
    OPENRGB_PLUGIN_LOCATION_TOP            = 0,
    OPENRGB_PLUGIN_LOCATION_DEVICES        = 1,
    OPENRGB_PLUGIN_LOCATION_INFORMATION    = 2,
    OPENRGB_PLUGIN_LOCATION_SETTINGS       = 3,
    OPENRGB_PLUGIN_LOCATION_SETTINGS_TAB   = 4
};

class ResourceManagerInterface;

class OpenRGBPluginInterface
{
public:
    virtual ~OpenRGBPluginInterface() {}
    virtual OpenRGBPluginInfo   GetPluginInfo() = 0;
    virtual unsigned int        GetPluginAPIVersion() = 0;
    virtual void                Load(ResourceManagerInterface* resource_manager_ptr) = 0;
    virtual QWidget*            GetWidget() = 0;
    virtual QMenu*              GetTrayMenu() = 0;
    virtual void                Unload() = 0;
};

QT_BEGIN_NAMESPACE
#define OpenRGBPluginInterface_IID "org.openrgb.OpenRGBPluginInterface"
Q_DECLARE_INTERFACE(OpenRGBPluginInterface, OpenRGBPluginInterface_IID)
QT_END_NAMESPACE
