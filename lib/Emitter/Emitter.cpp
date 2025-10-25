#include "Emitter.h"

Emitter::Emitter()
{
}

Emitter::Emitter(WiFiClient &client, const char *server, int port, const char *username, const char *password, String node_name)
{
    this->port = port;

    this->server = server;
    this->username = username;
    this->password = password;
    this->client = &client;

    this->node_name = node_name;

    this->mqtt = PubSubClient(client);
}

void Emitter::operator()(WiFiClient &client, const char *server, int port, const char *username, const char *password, String node_name)
{
    this->port = port;

    this->server = server;
    this->username = username;
    this->password = password;
    this->client = &client;

    this->node_name = node_name;

    this->mqtt = PubSubClient(client);
}

void Emitter::init(std::function<void(String topic, String payload)> callback, std::vector<String> const &subscribes)
{
    this->customCallback = callback;
    this->subscribes = subscribes;

    this->mqtt.setServer(this->server.c_str(), this->port);
    this->mqtt.setCallback([this](char *topic, byte *payload, unsigned int length)
                           { this->defaultCallback(topic, payload, length); });
}

String Emitter::split(String data, char delimiter, int index)
{
    int found = 0;
    int strIndex[] = {0, -1};
    int maxIndex = data.length() - 1;

    for (int i = 0; i <= maxIndex && found <= index; i++)
    {
        if (data.charAt(i) == delimiter || i == maxIndex)
        {
            found++;
            strIndex[0] = strIndex[1] + 1;
            strIndex[1] = (i == maxIndex) ? i + 1 : i;
        }
    }

    return found > index ? data.substring(strIndex[0], strIndex[1]) : "";
}

void Emitter::defaultCallback(char *topic, byte *payload, unsigned int length)
{
    String formatted_payload = "";
    String formatted_topic = this->split(topic, '/', 2);

    for (unsigned int i = 0; i < length; i++)
    {
        formatted_payload += (char)payload[i];
    }

    // Default callback
    if (formatted_topic == "reboot" && formatted_payload == "yes")
    {
        ESP.restart();
    }

    // Run custom callback
    if (this->customCallback)
    {
        this->customCallback(formatted_topic, formatted_payload);
    }
};

void Emitter::loop()
{

    if (!this->mqtt.connected())
    {
        this->reconnect();
    }

    this->mqtt.loop();
}

void Emitter::publish(String topic, String value)
{
    String formatted_topic = "node/" + this->node_name + "/" + topic;
    this->mqtt.publish(formatted_topic.c_str(), value.c_str());
}

void Emitter::reconnect()
{
    if (!this->mqtt.connected())
    {
        if (this->mqtt.connect(node_name.c_str(), this->username.c_str(), this->password.c_str()))
        {
            for (size_t i = 0; i < this->subscribes.size(); i++)
            {
                String topic = "node/" + this->node_name + "/" + this->subscribes[i];
                this->mqtt.subscribe(topic.c_str());
            }

            this->mqtt.subscribe(("node/" + this->node_name + "/reboot").c_str());

            publish("mqtt_status", "ok");
            publish("reboot", "no");
        }
    }
}