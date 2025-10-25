#pragma once

#include <FS.h>
#include <LittleFS.h>

class FileManager
{
private:
public:
    FileManager();
    String read(String path);
    bool write(String path, String value);
    void init();
    bool exists(String path);
};