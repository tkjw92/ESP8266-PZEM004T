#pragma once

#include <PubSubClient.h>
#include <WiFiClient.h>
#include <functional>
#include <string>

class Emitter
{
private:
    String server;
    int port;
    String username;
    String password;
    WiFiClient *client;
    PubSubClient mqtt;
    String node_name;
    void reconnect();
    String split(String data, char delimiter, int index);
    std::vector<String> subscribes;

    std::function<void(String topic, String payload)> customCallback;
    void defaultCallback(char *topic, byte *payload, unsigned int length);

public:
    Emitter();
    Emitter(WiFiClient &client, const char *server, int port, const char *username, const char *password, String node_name);
    void operator()(WiFiClient &client, const char *server, int port, const char *username, const char *password, String node_name);

    void init(std::function<void(String topic, String payload)> callback, std::vector<String> const &subscribes);
    void publish(String topic, String value);
    void loop();
};