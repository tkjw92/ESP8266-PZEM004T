#include <FileManager.h>

FileManager::FileManager()
{
}

String FileManager::read(String path)
{
    File file = LittleFS.open("/" + path, "r");
    if (!file)
    {
        return "Error reading file...";
    }

    String result;
    while (file.available())
    {
        result += String((char)file.read());
    }

    file.close();
    return result;
}

bool FileManager::write(String path, String value)
{
    File file = LittleFS.open("/" + path, "w");
    if (file.print(value))
    {
        file.close();
        return true;
    }

    return false;
}

bool FileManager::exists(String path)
{
    bool file = LittleFS.exists("/" + path);
    return file;
}

void FileManager::init()
{
    LittleFS.begin();

    bool first_init = LittleFS.exists("/first_init");
    if (!first_init)
    {
        LittleFS.format();
        File file = LittleFS.open("/first_init", "w");
        file.print("ok");
        file.close();

        LittleFS.begin();
    }
}