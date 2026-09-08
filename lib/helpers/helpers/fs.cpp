#include "fs.h"

bool readTextFile(const String& path, String& data) {
    char mode[] = {'r', '\0'};
    File file = LittleFS.open(path, mode);
    if (file.isFile()) {
        data = file.readString();
        file.close();
        return true;
    }
    return false;
}

bool writeTextFile(const String& path, const String& data, bool append) {
    char mode[] = {append ? 'a' : 'w', '\0'};
    File file = LittleFS.open(path, mode);
    if (file) {
        file.print(data);
        file.close();
        return true;
    }
    return false;
}