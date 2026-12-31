#pragma once

#include <QObject>
#include <QWidget>
#include <QLabel>
#include <QVBoxLayout>
#include <vector>
#include <thread>
#include <atomic>
#include <mutex>
#include <windows.h>
#include <hidsdi.h>
#include <setupapi.h>
#include "OpenRGBPluginInterface.h"

typedef unsigned int RGBColor;
#define ToRGBColor(r, g, b) (((unsigned int)(b) << 16) | ((unsigned int)(g) << 8) | ((unsigned int)(r)))
#define RGBGetRValue(rgb)   ((rgb) & 0xFF)
#define RGBGetGValue(rgb)   (((rgb) >> 8) & 0xFF)
#define RGBGetBValue(rgb)   (((rgb) >> 16) & 0xFF)

class MchoseJet75Controller
{
public:
    MchoseJet75Controller(HANDLE dev_handle, const std::string& path);
    ~MchoseJet75Controller();

    std::string GetLocation();
    void SetLEDs(const std::vector<RGBColor>& colors);

private:
    HANDLE      dev;
    std::string location;
    std::mutex  lock;
};

class MchoseJet75Plugin : public QObject, public OpenRGBPluginInterface
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID OpenRGBPluginInterface_IID)
    Q_INTERFACES(OpenRGBPluginInterface)

public:
    MchoseJet75Plugin();
    ~MchoseJet75Plugin();

    OpenRGBPluginInfo   GetPluginInfo() override;
    unsigned int        GetPluginAPIVersion() override;
    void                Load(ResourceManagerInterface* resource_manager_ptr) override;
    QWidget*            GetWidget() override;
    QMenu*              GetTrayMenu() override;
    void                Unload() override;

private:
    ResourceManagerInterface* rm = nullptr;
};
