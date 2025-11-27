#include <array>
#include <algorithm>
#include <chrono>
#include <cctype>
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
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

std::string MakeTimestampedFilename(const std::string& prefix, const std::string& extension)
{
    const auto now = std::chrono::system_clock::now();
    const std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tmValue {};
#if defined(_WIN32)
    localtime_s(&tmValue, &t);
#else
    localtime_r(&t, &tmValue);
#endif
    char buffer[64];
    std::snprintf(buffer,
                  sizeof(buffer),
                  "%s_%04d%02d%02d_%02d%02d%02d.%s",
                  prefix.c_str(),
                  tmValue.tm_year + 1900,
                  tmValue.tm_mon + 1,
                  tmValue.tm_mday,
                  tmValue.tm_hour,
                  tmValue.tm_min,
                  tmValue.tm_sec,
                  extension.c_str());
    return buffer;
}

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

std::string Trim(const std::string& text)
{
    const auto first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return std::string();
    }
    const auto last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

bool ParseBool(const std::string& token, bool& value)
{
    const std::string lowered = [&]() {
        std::string copy = token;
        std::transform(copy.begin(), copy.end(), copy.begin(), [](unsigned char ch) {
            return static_cast<char>(std::tolower(ch));
        });
        return copy;
    }();

    if (lowered == "1" || lowered == "true" || lowered == "on" || lowered == "enable") {
        value = true;
        return true;
    }
    if (lowered == "0" || lowered == "false" || lowered == "off" || lowered == "disable") {
        value = false;
        return true;
    }
    return false;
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

bool FetchFeatureNames(GX_DEV_HANDLE device, std::vector<GX_FEATURE_NAME>& featureNames)
{
    uint32_t capacity = kDefaultFeatureCapacity;
    std::vector<GX_FEATURE_NAME> names(capacity);

    while (true) {
        uint32_t request = capacity;
        GX_STATUS status = GXGetFeatureNameList(device, names.data(), &request);
        if (status == GX_STATUS_SUCCESS) {
            names.resize(request);
            break;
        }

        if (status == GX_STATUS_NEED_MORE_BUFFER) {
            capacity = request > capacity ? request : capacity * 2;
            names.resize(capacity);
            continue;
        }

        return CheckStatus("GXGetFeatureNameList", status);
    }

    featureNames = std::move(names);
    return true;
}

bool ListFeatures(GX_DEV_HANDLE device)
{
    std::vector<GX_FEATURE_NAME> featureNames;
    if (!FetchFeatureNames(device, featureNames)) {
        return false;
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

bool TryReadFeatureValue(GX_DEV_HANDLE device,
                         const std::string& name,
                         GX_FEATURE_TYPE type,
                         GX_NODE_ACCESS_MODE access,
                         std::string& value,
                         std::string& details)
{
    details.clear();
    if (access != GX_NODE_ACCESS_MODE_RO && access != GX_NODE_ACCESS_MODE_RW) {
        value = "Not readable";
        return true;
    }

    auto failWithStatus = [&](GX_STATUS status) {
        value = "Read failed: " + GetLastErrorText(status);
        details.clear();
        return false;
    };

    switch (type) {
    case GX_FEATURE_INT: {
        GX_INT_VALUE intValue {};
        GX_STATUS status = GXGetIntValue(device, name.c_str(), &intValue);
        if (status != GX_STATUS_SUCCESS) {
            return failWithStatus(status);
        }
        value = std::to_string(intValue.nCurValue);
        std::ostringstream oss;
        oss << "min=" << intValue.nMin << ", max=" << intValue.nMax << ", inc=" << intValue.nInc;
        details = oss.str();
        return true;
    }
    case GX_FEATURE_FLOAT: {
        GX_FLOAT_VALUE floatValue {};
        GX_STATUS status = GXGetFloatValue(device, name.c_str(), &floatValue);
        if (status != GX_STATUS_SUCCESS) {
            return failWithStatus(status);
        }
        std::ostringstream val;
        val << floatValue.dCurValue;
        value = val.str();
        std::ostringstream oss;
        oss << "min=" << floatValue.dMin << ", max=" << floatValue.dMax
            << ", inc=" << floatValue.dInc;
        if (floatValue.szUnit[0] != '\0') {
            oss << ", unit=" << floatValue.szUnit;
        }
        details = oss.str();
        return true;
    }
    case GX_FEATURE_ENUM: {
        GX_ENUM_VALUE enumValue {};
        GX_STATUS status = GXGetEnumValue(device, name.c_str(), &enumValue);
        if (status != GX_STATUS_SUCCESS) {
            return failWithStatus(status);
        }
        if (enumValue.stCurValue.strCurSymbolic[0] != '\0') {
            value = enumValue.stCurValue.strCurSymbolic;
        } else {
            value = std::to_string(enumValue.stCurValue.nCurValue);
        }
        std::ostringstream oss;
        oss << "value=" << enumValue.stCurValue.nCurValue;
        if (enumValue.nSupportedNum > 0) {
            oss << ", options=[";
            for (uint32_t i = 0; i < enumValue.nSupportedNum; ++i) {
                if (i > 0) {
                    oss << ", ";
                }
                const auto& entry = enumValue.nArrySupportedValue[i];
                if (entry.strCurSymbolic[0] != '\0') {
                    oss << entry.strCurSymbolic;
                } else {
                    oss << entry.nCurValue;
                }
                oss << "=" << entry.nCurValue;
            }
            oss << "]";
        }
        details = oss.str();
        return true;
    }
    case GX_FEATURE_BOOL: {
        bool flag = false;
        GX_STATUS status = GXGetBoolValue(device, name.c_str(), &flag);
        if (status != GX_STATUS_SUCCESS) {
            return failWithStatus(status);
        }
        value = flag ? "true" : "false";
        return true;
    }
    case GX_FEATURE_STRING: {
        GX_STRING_VALUE strValue {};
        GX_STATUS status = GXGetStringValue(device, name.c_str(), &strValue);
        if (status != GX_STATUS_SUCCESS) {
            return failWithStatus(status);
        }
        value = strValue.strCurValue;
        std::ostringstream oss;
        oss << "maxLen=" << strValue.nMaxLength;
        details = oss.str();
        return true;
    }
    case GX_FEATURE_BUFFER:
        value = "Not readable (buffer)";
        return true;
    case GX_FEATURE_COMMAND:
        value = "Not readable (command)";
        return true;
    default:
        value = "Unsupported type";
        return true;
    }
}

struct PtpEntry
{
    std::string name;
    std::string value;
    std::string details;
};

struct FeatureEntry
{
    std::string name;
    std::string type;
    std::string access;
    std::string value;
    std::string details;
};

std::string JsonEscape(const std::string& text)
{
    std::ostringstream oss;
    for (unsigned char ch : text) {
        switch (ch) {
        case '"':
            oss << "\\\"";
            break;
        case '\\':
            oss << "\\\\";
            break;
        case '\b':
            oss << "\\b";
            break;
        case '\f':
            oss << "\\f";
            break;
        case '\n':
            oss << "\\n";
            break;
        case '\r':
            oss << "\\r";
            break;
        case '\t':
            oss << "\\t";
            break;
        default:
            if (ch < 0x20) {
                std::ostringstream hex;
                hex << std::hex << std::uppercase << std::setw(4) << std::setfill('0') << static_cast<int>(ch);
                oss << "\\u" << hex.str();
            } else {
                oss << static_cast<char>(ch);
            }
            break;
        }
    }
    return oss.str();
}

bool GetPtpNodeNames(GX_DEV_HANDLE device, std::vector<std::string>& ptpNodes)
{
    std::vector<GX_FEATURE_NAME> featureNames;
    if (!FetchFeatureNames(device, featureNames)) {
        return false;
    }

    ptpNodes.clear();
    ptpNodes.reserve(featureNames.size());
    for (const auto& node : featureNames) {
        std::string name(node.chFeatureName);
        if (name.empty()) {
            continue;
        }
        std::string lowered = name;
        std::transform(lowered.begin(), lowered.end(), lowered.begin(), [](unsigned char ch) {
            return static_cast<char>(std::tolower(ch));
        });
        if (lowered.rfind("ptp", 0) == 0) {
            ptpNodes.push_back(name);
        }
    }

    if (ptpNodes.empty()) {
        cerr << "No Ptp* features found on this device." << endl;
        return false;
    }
    return true;
}

bool CollectPtpSnapshot(GX_DEV_HANDLE device,
                        const std::vector<std::string>& ptpNodes,
                        std::vector<PtpEntry>& entries)
{
    if (ptpNodes.empty()) {
        cerr << "CollectPtpSnapshot called with no PTP nodes." << endl;
        return false;
    }

    if (!CheckStatus("GXSetCommandValue(PtpDataSetLatch)", GXSetCommandValue(device, "PtpDataSetLatch"))) {
        return false;
    }

    entries.clear();
    entries.reserve(ptpNodes.size());

    for (const auto& name : ptpNodes) {
        GX_FEATURE_TYPE type = GX_FEATURE_INT;
        GX_NODE_ACCESS_MODE access = GX_NODE_ACCESS_MODE_UNDEF;
        GX_STATUS typeStatus = GXGetFeatureType(device, name.c_str(), &type);
        GX_STATUS accessStatus = GXGetNodeAccessMode(device, name.c_str(), &access);
        if (typeStatus != GX_STATUS_SUCCESS || accessStatus != GX_STATUS_SUCCESS) {
            CheckStatus((std::string("GXGetFeatureType/NodeAccess ") + name).c_str(),
                        typeStatus != GX_STATUS_SUCCESS ? typeStatus : accessStatus);
            continue;
        }

        std::string value;
        std::string details;
        TryReadFeatureValue(device, name, type, access, value, details);
        entries.push_back(PtpEntry {name, value, details});
    }

    return true;
}

std::string BuildIsoTimestamp()
{
    const auto now = std::chrono::system_clock::now();
    const std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tmValue {};
#if defined(_WIN32)
    localtime_s(&tmValue, &t);
#else
    localtime_r(&t, &tmValue);
#endif
    char buffer[32];
    std::snprintf(buffer,
                  sizeof(buffer),
                  "%04d-%02d-%02dT%02d:%02d:%02d",
                  tmValue.tm_year + 1900,
                  tmValue.tm_mon + 1,
                  tmValue.tm_mday,
                  tmValue.tm_hour,
                  tmValue.tm_min,
                  tmValue.tm_sec);
    return buffer;
}

bool OutputPtpSnapshotAsJson(GX_DEV_HANDLE device)
{
    std::vector<std::string> ptpNodes;
    if (!GetPtpNodeNames(device, ptpNodes)) {
        return false;
    }

    std::vector<PtpEntry> entries;
    if (!CollectPtpSnapshot(device, ptpNodes, entries)) {
        return false;
    }

    cout << "{\n";
    cout << "  \"timestamp\": \"" << JsonEscape(BuildIsoTimestamp()) << "\",\n";
    cout << "  \"count\": " << entries.size() << ",\n";
    cout << "  \"entries\": [\n";
    for (size_t i = 0; i < entries.size(); ++i) {
        const auto& entry = entries[i];
        cout << "    {\"name\":\"" << JsonEscape(entry.name)
             << "\",\"value\":\"" << JsonEscape(entry.value)
             << "\",\"details\":\"" << JsonEscape(entry.details) << "\"}";
        if (i + 1 < entries.size()) {
            cout << ",";
        }
        cout << "\n";
    }
    cout << "  ]\n";
    cout << "}\n";

    return true;
}

bool DumpFeatures(GX_DEV_HANDLE device, const std::string& path)
{
    std::vector<GX_FEATURE_NAME> featureNames;
    if (!FetchFeatureNames(device, featureNames)) {
        return false;
    }

    std::ofstream ofs(path, std::ios::out | std::ios::trunc);
    if (!ofs) {
        cerr << "Failed to open " << path << " for writing." << endl;
        return false;
    }

    ofs << "# Feature count: " << featureNames.size() << "\n\n";

    for (const auto& node : featureNames) {
        std::string name(node.chFeatureName);
        if (name.empty()) {
            continue;
        }

        GX_FEATURE_TYPE type = GX_FEATURE_INT;
        GX_NODE_ACCESS_MODE access = GX_NODE_ACCESS_MODE_UNDEF;
        GX_STATUS typeStatus = GXGetFeatureType(device, name.c_str(), &type);
        GX_STATUS accessStatus = GXGetNodeAccessMode(device, name.c_str(), &access);

        if (typeStatus != GX_STATUS_SUCCESS) {
            CheckStatus((std::string("GXGetFeatureType ") + name).c_str(), typeStatus);
        }
        if (accessStatus != GX_STATUS_SUCCESS) {
            CheckStatus((std::string("GXGetNodeAccessMode ") + name).c_str(), accessStatus);
        }

        std::string value;
        std::string details;
        TryReadFeatureValue(device, name, type, access, value, details);

        ofs << name << "\n";
        ofs << "  Type: " << DescribeFeatureType(type) << "\n";
        ofs << "  Access: " << DescribeAccessMode(access) << "\n";
        ofs << "  Value: " << value << "\n";
        if (!details.empty()) {
            ofs << "  Details: " << details << "\n";
        }
        ofs << "\n";
    }

    return true;
}

bool OutputFeaturesAsJson(GX_DEV_HANDLE device)
{
    std::vector<GX_FEATURE_NAME> featureNames;
    if (!FetchFeatureNames(device, featureNames)) {
        return false;
    }

    std::vector<FeatureEntry> entries;
    entries.reserve(featureNames.size());

    for (const auto& node : featureNames) {
        std::string name(node.chFeatureName);
        if (name.empty()) {
            continue;
        }

        GX_FEATURE_TYPE type = GX_FEATURE_INT;
        GX_NODE_ACCESS_MODE access = GX_NODE_ACCESS_MODE_UNDEF;
        GX_STATUS typeStatus = GXGetFeatureType(device, name.c_str(), &type);
        GX_STATUS accessStatus = GXGetNodeAccessMode(device, name.c_str(), &access);
        if (typeStatus != GX_STATUS_SUCCESS) {
            CheckStatus((std::string("GXGetFeatureType ") + name).c_str(), typeStatus);
        }
        if (accessStatus != GX_STATUS_SUCCESS) {
            CheckStatus((std::string("GXGetNodeAccessMode ") + name).c_str(), accessStatus);
        }

        std::string value;
        std::string details;
        TryReadFeatureValue(device, name, type, access, value, details);

        entries.push_back(FeatureEntry {name,
                                        DescribeFeatureType(type),
                                        DescribeAccessMode(access),
                                        value,
                                        details});
    }

    cout << "{\n";
    cout << "  \"timestamp\": \"" << JsonEscape(BuildIsoTimestamp()) << "\",\n";
    cout << "  \"count\": " << entries.size() << ",\n";
    cout << "  \"features\": [\n";
    for (size_t i = 0; i < entries.size(); ++i) {
        const auto& entry = entries[i];
        cout << "    {\"name\":\"" << JsonEscape(entry.name)
             << "\",\"type\":\"" << JsonEscape(entry.type)
             << "\",\"access\":\"" << JsonEscape(entry.access)
               << "\",\"value\":\"" << JsonEscape(entry.value)
             << "\",\"details\":\"" << JsonEscape(entry.details) << "\"}";
        if (i + 1 < entries.size()) {
            cout << ",";
        }
        cout << "\n";
    }
    cout << "  ]\n";
    cout << "}\n";

    return true;
}

bool ApplyFeatureAssignment(GX_DEV_HANDLE device, const std::string& assignment)
{
    const auto eqPos = assignment.find('=');
    if (eqPos == std::string::npos) {
        cerr << "Invalid --set-feature argument (expected Name=Value): " << assignment << endl;
        return false;
    }

    std::string name = Trim(assignment.substr(0, eqPos));
    std::string valueToken = Trim(assignment.substr(eqPos + 1));
    if (name.empty()) {
        cerr << "Feature name cannot be empty in --set-feature" << endl;
        return false;
    }

    GX_FEATURE_TYPE type = GX_FEATURE_INT;
    GX_STATUS typeStatus = GXGetFeatureType(device, name.c_str(), &type);
    if (typeStatus != GX_STATUS_SUCCESS) {
        CheckStatus((std::string("GXGetFeatureType ") + name).c_str(), typeStatus);
        return false;
    }

    GX_NODE_ACCESS_MODE access = GX_NODE_ACCESS_MODE_UNDEF;
    GX_STATUS accessStatus = GXGetNodeAccessMode(device, name.c_str(), &access);
    if (accessStatus != GX_STATUS_SUCCESS) {
        CheckStatus((std::string("GXGetNodeAccessMode ") + name).c_str(), accessStatus);
        return false;
    }

    const auto allowsWrite = access == GX_NODE_ACCESS_MODE_WO || access == GX_NODE_ACCESS_MODE_RW;
    if (!allowsWrite && type != GX_FEATURE_COMMAND) {
        cerr << "Feature " << name << " is not writable (access=" << DescribeAccessMode(access) << ")." << endl;
        return false;
    }

    auto failSet = [&](const char* api, GX_STATUS status) {
        CheckStatus(api, status);
        return false;
    };

    switch (type) {
    case GX_FEATURE_BOOL: {
        bool boolValue = false;
        if (!ParseBool(valueToken, boolValue)) {
            cerr << "Invalid boolean token for " << name << ": " << valueToken << endl;
            return false;
        }
        if (!CheckStatus("GXSetBoolValue", GXSetBoolValue(device, name.c_str(), boolValue))) {
            return false;
        }
        return true;
    }
    case GX_FEATURE_INT: {
        char* end = nullptr;
        errno = 0;
        long long parsed = std::strtoll(valueToken.c_str(), &end, 0);
        if (end == nullptr || *end != '\0' || errno != 0) {
            cerr << "Invalid integer token for " << name << ": " << valueToken << endl;
            return false;
        }
        if (!CheckStatus("GXSetIntValue", GXSetIntValue(device, name.c_str(), parsed))) {
            return false;
        }
        return true;
    }
    case GX_FEATURE_FLOAT: {
        char* end = nullptr;
        errno = 0;
        double parsed = std::strtod(valueToken.c_str(), &end);
        if (end == nullptr || *end != '\0' || errno != 0) {
            cerr << "Invalid float token for " << name << ": " << valueToken << endl;
            return false;
        }
        if (!CheckStatus("GXSetFloatValue", GXSetFloatValue(device, name.c_str(), parsed))) {
            return false;
        }
        return true;
    }
    case GX_FEATURE_ENUM: {
        char* end = nullptr;
        errno = 0;
        long parsed = std::strtol(valueToken.c_str(), &end, 0);
        if (end == nullptr || *end != '\0' || errno != 0) {
            cerr << "Invalid enum token for " << name << ": " << valueToken
                 << " (pass the numeric value from the feature list)" << endl;
            return false;
        }
        if (!CheckStatus("GXSetEnumValue", GXSetEnumValue(device, name.c_str(), parsed))) {
            return false;
        }
        return true;
    }
    case GX_FEATURE_STRING: {
        if (!CheckStatus("GXSetStringValue", GXSetStringValue(device, name.c_str(), valueToken.c_str()))) {
            return false;
        }
        return true;
    }
    case GX_FEATURE_COMMAND: {
        if (!CheckStatus("GXSetCommandValue", GXSetCommandValue(device, name.c_str()))) {
            return false;
        }
        return true;
    }
    default:
        cerr << "Setting feature type " << DescribeFeatureType(type) << " is not supported yet." << endl;
        return false;
    }
}

bool ApplyFeatureAssignments(GX_DEV_HANDLE device, const std::vector<std::string>& assignments)
{
    for (const auto& item : assignments) {
        if (!ApplyFeatureAssignment(device, item)) {
            return false;
        }
    }
    return true;
}

bool MonitorPtpFeatures(GX_DEV_HANDLE device, int iterations, std::chrono::milliseconds interval)
{
    std::vector<std::string> ptpNodes;
    if (!GetPtpNodeNames(device, ptpNodes)) {
        return false;
    }

    cout << "Monitoring " << ptpNodes.size() << " Ptp* node(s). Press Ctrl+C to stop." << endl;

    int iteration = 0;
    std::vector<PtpEntry> snapshot;
    while (iterations < 0 || iteration < iterations) {
        cout << "\n--- PTP snapshot #" << (iteration + 1) << " ---" << endl;
        if (!CollectPtpSnapshot(device, ptpNodes, snapshot)) {
            return false;
        }
        for (const auto& entry : snapshot) {
            cout << "  " << entry.name << ": " << entry.value;
            if (!entry.details.empty()) {
                cout << " (" << entry.details << ")";
            }
            cout << endl;
        }

        ++iteration;
        if (iterations >= 0 && iteration >= iterations) {
            break;
        }
        std::this_thread::sleep_for(interval);
    }

    return true;
}

struct Options
{
    uint32_t cameraIndex = 1;
    bool listFeatures = false;
    bool captureFrame = true;
    std::string outputBase = "frame";
    bool dumpFeatures = true;
    bool dumpPathExplicit = false;
    std::string dumpPath;
    bool ptpMonitor = false;
    int ptpMonitorIterations = -1; // negative => run until interrupted
    double ptpMonitorIntervalSec = 2.0;
    bool ptpJson = false;
    bool featuresJson = false;
    bool quiet = false;
    std::vector<std::string> featureAssignments;
};

void PrintUsage(const char* exe)
{
    cerr << "Usage: " << exe << " [--index N] [--list-features] [--no-capture] [--output NAME]\n"
            "             [--dump-features FILE] [--no-dump-features] [--ptp-monitor]\n"
            "             [--ptp-monitor-count N] [--ptp-monitor-interval SEC]\n";
    cerr << "  --index N         Select camera by 1-based index (default 1)\n";
    cerr << "  --list-features   Print all available feature nodes\n";
    cerr << "  --no-capture      Skip image capture (useful when only listing)\n";
    cerr << "  --output NAME     Base filename for saved frame (default 'frame')\n";
    cerr << "  --dump-features FILE  Save full feature details to FILE (default auto features_YYYYMMDD_hhmmss.txt)\n";
    cerr << "  --no-dump-features   Do not write the feature detail file\n";
    cerr << "  --ptp-monitor        Periodically latch and print all Ptp* nodes (default 2 s interval)\n";
    cerr << "  --ptp-monitor-count N  Limit monitor loop to N samples (default unlimited)\n";
    cerr << "  --ptp-monitor-interval SEC  Set monitor period in seconds (default 2.0)\n";
    cerr << "  --ptp-json           Emit a single JSON snapshot of all Ptp* nodes and exit\n";
    cerr << "  --features-json      Emit a single JSON snapshot of every feature node and exit\n";
    cerr << "  --set-feature NAME=VALUE  Apply a writable feature before performing other actions\n";
    cerr << "  --quiet              Suppress informational console output\n";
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
        } else if (arg == "--dump-features") {
            if (i + 1 >= argc) {
                cerr << "--dump-features requires a value" << endl;
                return false;
            }
            options.dumpFeatures = true;
            options.dumpPathExplicit = true;
            options.dumpPath = argv[++i];
        } else if (arg == "--no-dump-features") {
            options.dumpFeatures = false;
        } else if (arg == "--ptp-monitor") {
            options.ptpMonitor = true;
        } else if (arg == "--ptp-monitor-count") {
            if (i + 1 >= argc) {
                cerr << "--ptp-monitor-count requires a value" << endl;
                return false;
            }
            char* end = nullptr;
            long value = std::strtol(argv[++i], &end, 10);
            if (end == nullptr || *end != '\0' || value <= 0) {
                cerr << "Invalid --ptp-monitor-count" << endl;
                return false;
            }
            options.ptpMonitor = true;
            options.ptpMonitorIterations = static_cast<int>(value);
        } else if (arg == "--ptp-monitor-interval") {
            if (i + 1 >= argc) {
                cerr << "--ptp-monitor-interval requires a value" << endl;
                return false;
            }
            char* end = nullptr;
            double value = std::strtod(argv[++i], &end);
            if (end == nullptr || *end != '\0' || value <= 0.0) {
                cerr << "Invalid --ptp-monitor-interval" << endl;
                return false;
            }
            options.ptpMonitor = true;
            options.ptpMonitorIntervalSec = value;
        } else if (arg == "--ptp-json") {
            options.ptpJson = true;
        } else if (arg == "--features-json") {
            options.featuresJson = true;
        } else if (arg == "--set-feature") {
            if (i + 1 >= argc) {
                cerr << "--set-feature requires a value (NAME=VALUE)" << endl;
                return false;
            }
            options.featureAssignments.push_back(argv[++i]);
        } else if (arg == "--quiet") {
            options.quiet = true;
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

    if (options.ptpJson || options.featuresJson) {
        options.quiet = true;
    }

    if (options.dumpFeatures && !options.dumpPathExplicit) {
        options.dumpPath = MakeTimestampedFilename("features", "txt");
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
    if (!options.quiet) {
        PrintDeviceTable(devices);
    }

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

    if (!options.featureAssignments.empty()) {
        if (!ApplyFeatureAssignments(device.handle, options.featureAssignments)) {
            return 1;
        }
    }

    if (options.listFeatures) {
        cout << "Enumerating camera features..." << endl;
        if (!ListFeatures(device.handle)) {
            return 1;
        }
    }

    if (options.dumpFeatures) {
        cout << "Saving feature details to " << options.dumpPath << "..." << endl;
        if (!DumpFeatures(device.handle, options.dumpPath)) {
            return 1;
        }
        cout << "Feature details saved to " << options.dumpPath << endl;
    }

    if (options.featuresJson) {
        if (!OutputFeaturesAsJson(device.handle)) {
            return 1;
        }
        return 0;
    }

    if (options.ptpJson) {
        if (!OutputPtpSnapshotAsJson(device.handle)) {
            return 1;
        }
        return 0;
    }

    if (options.ptpMonitor) {
        const auto interval = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::duration<double>(options.ptpMonitorIntervalSec));
        if (!MonitorPtpFeatures(device.handle, options.ptpMonitorIterations, interval)) {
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
