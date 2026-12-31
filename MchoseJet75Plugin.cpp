#include "MchoseJet75Plugin.h"
#include <cstring>
#include <chrono>
#include <algorithm>
#include <cctype>

#define MCHOSE_VID 0x41E4
#define MCHOSE_JET75_PID 0x211A

static const int vKeys[80] = {
    50, 65, 75, 55, 25, 15, 5, 35, 45, 69, 79, 59, 49, 9,
    40, 30, 51, 41, 31, 52, 72, 32, 53, 73, 33, 3, 54, 44, 19,
    70, 0, 71, 1, 21, 42, 2, 63, 43, 13, 23, 74, 64, 34, 14,
    60, 10, 61, 11, 62, 12, 22, 47, 27, 48, 68, 78, 4, 24,
    66, 20, 16, 6, 36, 26, 67, 57, 17, 7, 58, 28, 18,
    46, 76, 56, 77, 37, 38, 8, 29, 39
};

static const char* vKeyNames[80] = {
    "Key: Escape", "Key: F1", "Key: F2", "Key: F3", "Key: F4", "Key: F5", "Key: F6", "Key: F7", "Key: F8", "Key: F9", "Key: F10", "Key: F11", "Key: F12", "Key: Delete",
    "Key: `", "Key: 1", "Key: 2", "Key: 3", "Key: 4", "Key: 5", "Key: 6", "Key: 7", "Key: 8", "Key: 9", "Key: 0", "Key: -", "Key: =", "Key: Backspace", "Key: Home",
    "Key: Tab", "Key: Q", "Key: W", "Key: E", "Key: R", "Key: T", "Key: Y", "Key: U", "Key: I", "Key: O", "Key: P", "Key: [", "Key: ]", "Key: \\", "Key: Page Up",
    "Key: Caps Lock", "Key: A", "Key: S", "Key: D", "Key: F", "Key: G", "Key: H", "Key: J", "Key: K", "Key: L", "Key: ;", "Key: '", "Key: Enter", "Key: Page Down",
    "Key: Left Shift", "Key: Z", "Key: X", "Key: C", "Key: V", "Key: B", "Key: N", "Key: M", "Key: ,", "Key: .", "Key: /", "Key: Right Shift", "Key: Up Arrow",
    "Key: Left Control", "Key: Left Windows", "Key: Left Alt", "Key: Space", "Key: Function", "Key: Right Control", "Key: Left Arrow", "Key: Down Arrow", "Key: Right Arrow"
};

static const unsigned int matrix_map[6][16] = {
    { 0, 0xFFFFFFFF, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 0xFFFFFFFF, 13 },
    { 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 0xFFFFFFFF, 28 },
    { 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 0xFFFFFFFF, 43 },
    { 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 0xFFFFFFFF, 0xFFFFFFFF, 57 },
    { 58, 0xFFFFFFFF, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 0xFFFFFFFF, 70, 0xFFFFFFFF },
    { 71, 72, 73, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 74, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 75, 76, 0xFFFFFFFF, 77, 78, 79 }
};

struct mode
{
    std::string name;
    int value;
    unsigned int flags;
    unsigned int speed_min;
    unsigned int speed_max;
    unsigned int brightness_min;
    unsigned int brightness_max;
    unsigned int colors_min;
    unsigned int colors_max;
    unsigned int speed;
    unsigned int brightness;
    unsigned int direction;
    unsigned int color_mode;
    std::vector<RGBColor> colors;
};

struct led
{
    std::string name;
    unsigned int value;
};

struct matrix_map_type
{
    unsigned int height;
    unsigned int width;
    unsigned int* map;
};

struct zone
{
    std::string name;
    int type;
    unsigned int leds_min;
    unsigned int leds_max;
    unsigned int leds_count;
    matrix_map_type* matrix_map;
};

class RGBController
{
public:
    virtual ~RGBController() {}
    std::string name;
    std::string vendor;
    std::string description;
    std::string version;
    std::string serial;
    std::string location;
    std::vector<led> leds;
    std::vector<zone> zones;
    std::vector<mode> modes;
    std::vector<RGBColor> colors;
    int type = 0;
    int active_mode = 0;

    virtual void SetupZones() = 0;
    virtual void ResizeZone(int zone, int new_size) = 0;
    virtual void DeviceUpdateLEDs() = 0;
    virtual void UpdateZoneLEDs(int zone) = 0;
    virtual void UpdateSingleLED(int led) = 0;
    virtual void DeviceUpdateMode() = 0;
};

class ResourceManagerInterface
{
public:
    virtual std::vector<RGBController*>& GetRGBControllers() = 0;
    virtual void RegisterRGBController(RGBController* controller) = 0;
    virtual void UnregisterRGBController(RGBController* controller) = 0;
};

class RGBController_MchoseJet75 : public RGBController
{
public:
    RGBController_MchoseJet75(MchoseJet75Controller* ctrl) : controller(ctrl)
    {
        name        = "MCHOSE Jet 75";
        vendor      = "MCHOSE";
        type        = 5;
        description = "MCHOSE Jet 75 Magnetic Keyboard";
        location    = controller->GetLocation();

        mode Direct;
        Direct.name       = "Direct";
        Direct.value      = 0;
        Direct.flags      = 0x01;
        Direct.color_mode = 1;
        modes.push_back(Direct);

        SetupZones();
    }

    ~RGBController_MchoseJet75()
    {
        delete controller;
    }

    void SetupZones() override
    {
        zone kb_zone;
        kb_zone.name       = "Keyboard";
        kb_zone.type       = 2;
        kb_zone.leds_min   = 80;
        kb_zone.leds_max   = 80;
        kb_zone.leds_count = 80;

        kb_zone.matrix_map         = new matrix_map_type;
        kb_zone.matrix_map->height = 6;
        kb_zone.matrix_map->width  = 16;
        kb_zone.matrix_map->map    = (unsigned int*)&matrix_map[0][0];
        zones.push_back(kb_zone);

        for (unsigned int i = 0; i < 80; i++)
        {
            led new_led;
            new_led.name  = vKeyNames[i];
            new_led.value = i;
            leds.push_back(new_led);
        }

        colors.resize(80, 0);
    }

    void ResizeZone(int, int) override {}
    void DeviceUpdateLEDs() override { controller->SetLEDs(colors); }
    void UpdateZoneLEDs(int) override { DeviceUpdateLEDs(); }
    void UpdateSingleLED(int) override { DeviceUpdateLEDs(); }
    void DeviceUpdateMode() override {}

private:
    MchoseJet75Controller* controller;
};

MchoseJet75Controller::MchoseJet75Controller(HANDLE dev_handle, const std::string& path)
    : dev(dev_handle), location(path) {}

MchoseJet75Controller::~MchoseJet75Controller()
{
    if (dev != INVALID_HANDLE_VALUE) CloseHandle(dev);
}

std::string MchoseJet75Controller::GetLocation()
{
    return "HID: " + location;
}

void MchoseJet75Controller::SetLEDs(const std::vector<RGBColor>& colors)
{
    std::lock_guard<std::mutex> guard(lock);
    if (dev == INVALID_HANDLE_VALUE) return;

    unsigned char colorBuffer[392];
    std::memset(colorBuffer, 0, sizeof(colorBuffer));

    for (size_t i = 0; i < 80 && i < colors.size(); i++)
    {
        int hwLedId = vKeys[i];
        int idx     = hwLedId * 3;
        if (idx + 2 < 392)
        {
            colorBuffer[idx]     = RGBGetRValue(colors[i]);
            colorBuffer[idx + 1] = RGBGetGValue(colors[i]);
            colorBuffer[idx + 2] = RGBGetBValue(colors[i]);
        }
    }

    for (int i = 0; i < 7; i++)
    {
        int offset = i * 56;
        unsigned char packet[65];
        std::memset(packet, 0, sizeof(packet));

        packet[0] = 0x00;
        packet[1] = 0x55;
        packet[2] = 0xDD;
        packet[3] = 0x00;
        packet[5] = 56;
        packet[6] = offset & 0xFF;
        packet[7] = (offset >> 8) & 0xFF;
        packet[8] = 0x00;

        std::memcpy(&packet[9], &colorBuffer[offset], 56);

        unsigned int checksum = 0;
        for (int c = 5; c < 65; c++)
        {
            checksum += packet[c];
        }
        packet[4] = checksum & 0xFF;

        DWORD written = 0;
        WriteFile(dev, packet, 65, &written, nullptr);
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
}

MchoseJet75Plugin::MchoseJet75Plugin() {}
MchoseJet75Plugin::~MchoseJet75Plugin() {}

OpenRGBPluginInfo MchoseJet75Plugin::GetPluginInfo()
{
    OpenRGBPluginInfo info;
    info.Name        = "MCHOSE Jet 75 Wired Plugin";
    info.Description = "Native driver plugin for MCHOSE Jet 75 (VID 0x41E4, PID 0x211A)";
    info.Version     = "1.0.0";
    info.Commit      = "1.0.0";
    info.URL         = "https://github.com";
    info.Location    = OPENRGB_PLUGIN_LOCATION_SETTINGS_TAB;
    info.Label       = "MCHOSE Jet 75";
    info.TabLabel    = "MCHOSE Jet 75";
    return info;
}

unsigned int MchoseJet75Plugin::GetPluginAPIVersion()
{
    return OPENRGB_PLUGIN_API_VERSION;
}

void MchoseJet75Plugin::Load(ResourceManagerInterface* resource_manager_ptr)
{
    rm = resource_manager_ptr;

    GUID hidGuid;
    HidD_GetHidGuid(&hidGuid);

    HDEVINFO devInfoSet = SetupDiGetClassDevsA(&hidGuid, nullptr, nullptr, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
    if (devInfoSet == INVALID_HANDLE_VALUE) return;

    SP_DEVICE_INTERFACE_DATA devInterfaceData;
    devInterfaceData.cbSize = sizeof(SP_DEVICE_INTERFACE_DATA);

    for (DWORD i = 0; SetupDiEnumDeviceInterfaces(devInfoSet, nullptr, &hidGuid, i, &devInterfaceData); i++)
    {
        DWORD requiredSize = 0;
        SetupDiGetDeviceInterfaceDetailA(devInfoSet, &devInterfaceData, nullptr, 0, &requiredSize, nullptr);
        if (requiredSize == 0) continue;

        std::vector<char> detailBuffer(requiredSize);
        auto* detailData = reinterpret_cast<PSP_DEVICE_INTERFACE_DETAIL_DATA_A>(detailBuffer.data());
        detailData->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_A);

        if (SetupDiGetDeviceInterfaceDetailA(devInfoSet, &devInterfaceData, detailData, requiredSize, nullptr, nullptr))
        {
            std::string path = detailData->DevicePath;
            std::string lowerPath = path;
            std::transform(lowerPath.begin(), lowerPath.end(), lowerPath.begin(), ::tolower);

            if (lowerPath.find("vid_41e4") != std::string::npos &&
                lowerPath.find("pid_211a") != std::string::npos &&
                lowerPath.find("mi_01") != std::string::npos)
            {
                HANDLE handle = CreateFileA(
                    path.c_str(),
                    GENERIC_READ | GENERIC_WRITE,
                    FILE_SHARE_READ | FILE_SHARE_WRITE,
                    nullptr,
                    OPEN_EXISTING,
                    0,
                    nullptr
                );

                if (handle != INVALID_HANDLE_VALUE)
                {
                    PHIDP_PREPARSED_DATA preparsedData = nullptr;
                    if (HidD_GetPreparsedData(handle, &preparsedData))
                    {
