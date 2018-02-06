
#ifndef _API_H
#define _API_H

#include "application.h"
#include "envision.h"
#include "SDLOGGER.h"
#include "Subscriber.h"
#include "systemStates.h"
#include "string.h"

#define API_TESTING

#define CLOUD_SEND_INTERVAL_DEFAULT     60000
#define SD_LOG_INTERVAL_DEFAULT         60000
#define SD_CLOUD_SYNC_INTERVAL_DEFAULT  15000
#define SD_BACKUP_INTERVAL_DEFAULT      10000
#define ENV_READ_INTERVAL_DEFAULT       1000

#define WATCHDOG_TIMEOUT                100000

extern Timer cloudTimer;
extern Timer sdLogTimer;
extern Timer syncTimer;
extern Timer sdBkupTimer;
extern Timer envReadTimer;

extern ApplicationWatchdog wd;

extern envision env;
extern SDLOGGER sd;
extern Subscriber pSubscriber;

extern State system_state;
extern State currentState;
extern system_modes pMode;

extern volatile bool cloudSendFlag;
extern volatile bool sdLogFlag;
extern volatile bool sdbkupFlag;
extern volatile bool syncFlag;
extern volatile bool envReadFlag;

// structure has placeholder for API_KEY for testing
// new implimentation puts WRITE_API_KEY directly into WEBHOOK integration
// this way PARICLE sends less data to cloud and we don't have to manage API_KEY
// directly in this firmware
struct json_t {
  String api_key = ""; // Replace this string with a valid ThingSpeak Write API Key.
  String field1 = "";
  String field2 = "";
  String field3 = "";
  String field4 = "";
  String field5 = "";
  String field6 = "";
  String field7 = "";
  String field8 = "";
  String lat = "";
  String lon = "";
  String el = "";
  String status = "";
  String createdAt = "";
  char msg[8][50];
};

#define requiresSync 1
#define cloudConnected 2

struct system_status_t {
  int status;
};

//TSjson.api_key = "blah";//"H6SBZRQMULDQ57E2";

void stateHandler();
uint8_t cloud_connection_handler();
void sync_ISR();
void cloud_ISR();
void sdLog_ISR();
void sdbkup_ISR();
void envRead_ISR();

void envRead();
void ev_cloud_send();
void ev_sd_log();
void ev_sd_log_backup();

void parseConfigFile(char *filePath, char *key,char (&buf)[50]);

void parseCSV();
void createJsonTS(json_t j, char *dest);
void createTSjson(json_t j, String &dest);
void publishJSONc();

void publishJSON();
void getTimeStamp(char *tstamp);
void csv2Json();
void csv2Jsonc();
void meas2Json();

void printCellularStats();
void printAuxStats();

void watchdogCallback();

#endif
