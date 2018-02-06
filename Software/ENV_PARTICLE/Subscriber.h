
#ifndef _SUBSCRIBER_H_
#define _SUBSCRIBER_H_

#include "application.h"
#include "Particle.h"

class Subscriber {
    public:
      // Variables
      char device_name[20];
      char publicIP[30];
      // methods
      Subscriber() {
      }
      void startSubscriber() {
        Particle.subscribe("spark/", &Subscriber::handler, this);
        strcpy(device_name,F(""));
        strcpy(publicIP,F(""));
      }
      void handler(const char *eventName, const char *data) {
        if (strcmp(eventName, "spark/device/name") == 0) {
          //strncpy(device_name,data,sizeof(device_name));
          strcpy(device_name,data);

        }else if (strcmp(eventName,"spark/device/ip") == 0) {
          strcpy(publicIP, data);

        } else {

        }
        Serial.println("recieved " + String(eventName) + ": " + String(data));
      }
};

// create object instance
extern Subscriber pSubscriber;

#endif
