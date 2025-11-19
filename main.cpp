#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#include "GxIAPI.h"

using std::cerr;
using std::cout;
using std::endl;

namespace
{
constexpr uint32_t kDiscoveryTimeoutMs = 1000;
constexpr uint32_t kGrabTimeoutMs = 5000;
constexpr uint32_t kDefaultFeatureCapacity = 512;

std::string GetLastErrorText(GX_STATUS fallback)
{
    char buffer[1024] = {0};
    size_t textSize = sizeof(buffer);
    GX_STATUS lastCode = fallback;
    if (GXGetLastError(&lastCode, buffer, &textSize) == GX_STATUS_SUCCESS && textSize > 0 && buffer[0] != '\0') {
        return std::string(buffer, buffer + textSize - 1);
    }

    char formatted[64];
    std::snprintf(formatted, sizeof(formatted), "status=0x%08X", static_cast<unsigned>(fallback));
    return formatted;
}

bool CheckStatus(const char* action, GX_STATUS status)
{
    if (status == GX_STATUS_SUCCESS) {
        return true;
    }
    cerr << action << " failed: " << GetLastErrorText(status) << endl;
    return false;
}

void PrintDeviceTable(const std::vector<GX_DEVICE_BASE_INFO>& devices)
{
    cout << "Detected camera(s):" << endl;
    for (size_t idx = 0; idx < devices.size(); ++idx) {
        const auto& info = devices[idx];
        cout << "  [" << (idx + 1) << "] " << info.szDisplayName
             << " | SN=" << info.szSN
             << " | Model=" << info.szModelName
             << " | Access=" << info.accessStatus
             << endl;
    }
}

bool SaveFrame(const GX_FRAME_DATA& frame, const std::string& baseName)
{
    if (frame.pImgBuf == nullptr || frame.nWidth <= 0 || frame.nHeight <= 0 || frame.nImgSize <= 0) {
        cerr << "Frame data is incomplete, nothing to save" << endl;
        return false;
    }

    const uint8_t* img = static_cast<const uint8_t*>(frame.pImgBuf);
    const size_t payload = static_cast<size_t>(frame.nImgSize);
    const size_t monoSize = static_cast<size_t>(frame.nWidth) * static_cast<size_t>(frame.nHeight);
    const bool isMono8 = frame.nPixelFormat == GX_PIXEL_FORMAT_MONO8 ||
                         frame.nPixelFormat == GX_PIXEL_FORMAT_BAYER_BG8 ||
                         frame.nPixelFormat == GX_PIXEL_FORMAT_BAYER_GR8 ||
                         frame.nPixelFormat == GX_PIXEL_FORMAT_BAYER_RG8 ||
                         frame.nPixelFormat == GX_PIXEL_FORMAT_BAYER_GB8;
    const bool isRGB8 = frame.nPixelFormat == GX_PIXEL_FORMAT_RGB8 || frame.nPixelFormat == GX_PIXEL_FORMAT_BGR8;

    const std::string extension = isRGB8 ? ".ppm" : (isMono8 ? ".pgm" : ".raw");
    const std::string fileName = baseName + extension;
    FILE* f = std::fopen(fileName.c_str(), "wb");
    if (!f) {
        perror("fopen");
        return false;
    }

    bool ok = false;
    if (isRGB8) {
        std::fprintf(f, "P6\n%d %d\n255\n", frame.nWidth, frame.nHeight);
        ok = std::fwrite(img, 1, monoSize * 3, f) == monoSize * 3;
    } else if (isMono8) {
        std::fprintf(f, "P5\n%d %d\n255\n", frame.nWidth, frame.nHeight);
        ok = std::fwrite(img, 1, monoSize, f) == monoSize;
    } else {
        ok = std::fwrite(img, 1, payload, f) == payload;
    }

    std::fclose(f);

    if (ok) {
        cout << "Saved " << fileName << " (" << frame.nWidth << "x" << frame.nHeight << ", pixel format=0x"
             << std::hex << frame.nPixelFormat << std::dec << ")" << endl;
    } else {
        cerr << "Failed to finish writing " << fileName << endl;
    }
    return ok;
}

const char* DescribeFeatureType(GX_FEATURE_TYPE type)
{
    switch (type) {
    case GX_FEATURE_INT:
        return "Int";
    case GX_FEATURE_FLOAT:
        return "Float";
    case GX_FEATURE_ENUM:
        return "Enum";
    case GX_FEATURE_BOOL:
        return "Bool";
    case GX_FEATURE_STRING:
        return "String";
    case GX_FEATURE_BUFFER:
        return "Buffer";
    case GX_FEATURE_COMMAND:
        return "Command";
    default:
        return "Unknown";
    }
}

const char* DescribeAccessMode(GX_NODE_ACCESS_MODE mode)
{
    switch (mode) {
    case GX_NODE_ACCESS_MODE_NI:
        return "NotImpl";
    case GX_NODE_ACCESS_MODE_NA:
        return "NoAccess";
    case GX_NODE_ACCESS_MODE_WO:
        return "WriteOnly";
    case GX_NODE_ACCESS_MODE_RO:
        return "ReadOnly";
    case GX_NODE_ACCESS_MODE_RW:
        return "ReadWrite";
    default:
        return "Undefined";
    }
}

bool ListFeatures(GX_DEV_HANDLE device)
{
    uint32_t capacity = kDefaultFeatureCapacity;
    std::vector<GX_FEATURE_NAME> featureNames(capacity);

    while (true) {
        uint32_t request = capacity;
        GX_STATUS status = GXGetFeatureNameList(device, featureNames.data(), &request);
        if (status == GX_STATUS_SUCCESS) {
            featureNames.resize(request);
            break;
        }

        if (status == GX_STATUS_NEED_MORE_BUFFER) {
            capacity = request > capacity ? request : capacity * 2;
            featureNames.resize(capacity);
            continue;
        }

        return CheckStatus("GXGetFeatureNameList", status);
    }

    cout << "Feature count: " << featureNames.size() << endl;
    for (size_t idx = 0; idx < featureNames.size(); ++idx) {
        const GX_FEATURE_NAME& node = featureNames[idx];
        std::string name(node.chFeatureName);
        if (name.empty()) {
            continue;
        }

        GX_FEATURE_TYPE type = GX_FEATURE_INT;
        GX_STATUS typeStatus = GXGetFeatureType(device, name.c_str(), &type);
        if (typeStatus != GX_STATUS_SUCCESS) {
            CheckStatus((std::string("GXGetFeatureType ") + name).c_str(), typeStatus);
        }

        GX_NODE_ACCESS_MODE access = GX_NODE_ACCESS_MODE_UNDEF;
        GX_STATUS accessStatus = GXGetNodeAccessMode(device, name.c_str(), &access);
        if (accessStatus != GX_STATUS_SUCCESS) {
            CheckStatus((std::string("GXGetNodeAccessMode ") + name).c_str(), accessStatus);
        }

        cout << "  [" << std::setw(3) << idx + 1 << "] " << name
             << " | Type=" << DescribeFeatureType(type)
             << " | Access=" << DescribeAccessMode(access)
             << endl;
    }

    return true;
}

struct Options
{
    uint32_t cameraIndex = 1;
    bool listFeatures = false;
    bool captureFrame = true;
    std::string outputBase = "frame";
};

void PrintUsage(const char* exe)
{
    cerr << "Usage: " << exe << " [--index N] [--list-features] [--no-capture] [--output NAME]\n";
    cerr << "  --index N         Select camera by 1-based index (default 1)\n";
    cerr << "  --list-features   Print all available feature nodes\n";
    cerr << "  --no-capture      Skip image capture (useful when only listing)\n";
    cerr << "  --output NAME     Base filename for saved frame (default 'frame')\n";
}

bool ParseOptions(int argc, char** argv, Options& options)
{
    for (int i = 1; i < argc; ++i) {
        const std::string arg(argv[i]);
        if (arg == "--index") {
            if (i + 1 >= argc) {
                cerr << "--index requires a value" << endl;
                return false;
            }
            char* end = nullptr;
            unsigned long value = std::strtoul(argv[++i], &end, 10);
            if (end == nullptr || *end != '\0' || value == 0) {
                cerr << "Invalid camera index" << endl;
                return false;
            }
            options.cameraIndex = static_cast<uint32_t>(value);
        } else if (arg == "--list-features") {
            options.listFeatures = true;
        } else if (arg == "--no-capture") {
            options.captureFrame = false;
        } else if (arg == "--output") {
            if (i + 1 >= argc) {
                cerr << "--output requires a value" << endl;
                return false;
            }
            options.outputBase = argv[++i];
        } else if (arg == "--help" || arg == "-h") {
            PrintUsage(argv[0]);
            return false;
        } else {
            cerr << "Unknown option: " << arg << endl;
            PrintUsage(argv[0]);
            return false;
        }
    }
    return true;
}

struct DeviceGuard
{
    GX_DEV_HANDLE handle {nullptr};
    ~DeviceGuard()
    {
        if (handle != nullptr) {
            GXCloseDevice(handle);
        }
    }
};

struct StreamGuard
{
    GX_DEV_HANDLE handle {nullptr};
    bool streaming {false};
    ~StreamGuard()
    {
        if (streaming && handle != nullptr) {
            GXStreamOff(handle);
        }
    }
};

} // namespace

int main(int argc, char** argv)
{
    Options options;
    if (!ParseOptions(argc, argv, options)) {
        return 1;
    }

    if (!CheckStatus("GXInitLib", GXInitLib())) {
        return 1;
    }
    struct LibGuard
    {
        ~LibGuard()
        {
            GXCloseLib();
        }
    } libGuard;

    uint32_t devNum = 0;
    if (!CheckStatus("GXUpdateAllDeviceList", GXUpdateAllDeviceList(&devNum, kDiscoveryTimeoutMs))) {
        return 1;
    }

    if (devNum == 0) {
        cerr << "No cameras detected. Make sure the device is powered and connected." << endl;
        return 1;
    }

    if (options.cameraIndex > devNum) {
        cerr << "Requested camera index " << options.cameraIndex << " but only " << devNum << " device(s) detected." << endl;
        return 1;
    }

    std::vector<GX_DEVICE_BASE_INFO> devices(devNum);
    size_t bufferSize = devices.size() * sizeof(GX_DEVICE_BASE_INFO);
    GX_STATUS infoStatus = GXGetAllDeviceBaseInfo(devices.data(), &bufferSize);
    if (infoStatus == GX_STATUS_NEED_MORE_BUFFER) {
        const size_t entries = bufferSize / sizeof(GX_DEVICE_BASE_INFO);
        devices.resize(entries);
        bufferSize = devices.size() * sizeof(GX_DEVICE_BASE_INFO);
        infoStatus = GXGetAllDeviceBaseInfo(devices.data(), &bufferSize);
    }
    if (!CheckStatus("GXGetAllDeviceBaseInfo", infoStatus)) {
        return 1;
    }
    PrintDeviceTable(devices);

    // Open the requested camera via index (1-based per SDK docs).
    std::array<char, 16> indexStr {};
    std::snprintf(indexStr.data(), indexStr.size(), "%u", options.cameraIndex);
    GX_OPEN_PARAM openParam {};
    openParam.pszContent = indexStr.data();
    openParam.openMode = GX_OPEN_INDEX;
    openParam.accessMode = GX_ACCESS_EXCLUSIVE;

    DeviceGuard device;
    if (!CheckStatus("GXOpenDevice", GXOpenDevice(&openParam, &device.handle))) {
        return 1;
    }

    if (options.listFeatures) {
        cout << "Enumerating camera features..." << endl;
        if (!ListFeatures(device.handle)) {
            return 1;
        }
    }

    if (!options.captureFrame) {
        cout << "Capture skipped (--no-capture)." << endl;
        return 0;
    }

    StreamGuard stream {device.handle, false};
    if (!CheckStatus("GXStreamOn", GXStreamOn(device.handle))) {
        return 1;
    }
    stream.streaming = true;

    int64_t payloadSize = 0;
    if (!CheckStatus("GXGetInt(GX_INT_PAYLOAD_SIZE)", GXGetInt(device.handle, GX_INT_PAYLOAD_SIZE, &payloadSize))) {
        return 1;
    }
    if (payloadSize <= 0) {
        cerr << "Camera reported non-positive payload size" << endl;
        return 1;
    }

    std::vector<uint8_t> buffer(static_cast<size_t>(payloadSize));
    GX_FRAME_DATA frame {};
    auto prepareFrameBuffer = [&]() {
        frame.pImgBuf = buffer.data();
        frame.nImgSize = static_cast<int32_t>(buffer.size());
    };

    // Grab a few frames to allow auto exposure/gain to settle.
    const int warmupFrames = 2;
    for (int i = 0; i < warmupFrames; ++i) {
        prepareFrameBuffer();
        GX_STATUS grabStatus = GXGetImage(device.handle, &frame, kGrabTimeoutMs);
        if (!CheckStatus("GXGetImage (warmup)", grabStatus)) {
            return 1;
        }
    }

    prepareFrameBuffer();
    if (!CheckStatus("GXGetImage", GXGetImage(device.handle, &frame, kGrabTimeoutMs))) {
        return 1;
    }

    if (frame.nStatus != GX_FRAME_STATUS_SUCCESS) {
        cerr << "Camera returned frame status " << frame.nStatus << endl;
        return 1;
    }

    if (!SaveFrame(frame, options.outputBase)) {
        return 1;
    }

    cout << "Camera test complete." << endl;
    return 0;
}
