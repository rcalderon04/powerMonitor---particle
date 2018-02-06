
#include "API.h"


// make INTEGRAGE WEBHOOK have API_KEY value hardcoded
// let this file send LESS DATA and doesn't tie FIRMWARE to thingspeak channel
//"B47JW5I72JBCRLM5";

State system_state = STATE_START;
State currentState = system_state;
system_modes pMode  = RUNNING;

// watchdog timer,
//ApplicationWatchdog wd(WATCHDOG_TIMEOUT, watchdogCallback);
ApplicationWatchdog wd(10000, System.reset);

// envision module OBJECT
envision env = envision();
SDLOGGER sd = SDLOGGER();
Subscriber pSubscriber = Subscriber();
json_t TSjson;

// timer are setup to JUST trigger a FLAG variable
// this prevents SD data access overlap and CLOUD publish
// overlaps
// thus independent timing used in a sequential program
Timer cloudTimer(CLOUD_SEND_INTERVAL_DEFAULT, cloud_ISR);
Timer sdLogTimer(SD_LOG_INTERVAL_DEFAULT, sdLog_ISR);
Timer syncTimer(SD_CLOUD_SYNC_INTERVAL_DEFAULT, sync_ISR);
Timer sdBkupTimer(SD_BACKUP_INTERVAL_DEFAULT, sdbkup_ISR);
Timer envReadTimer(ENV_READ_INTERVAL_DEFAULT, envRead_ISR);


// heading and data have to be Strings
#define JSON_TOKEN(heading,data)\
    ("\"" + heading + "\": \"" + data + "\"")

// flag variables
volatile bool cloudSendFlag;
volatile bool sdLogFlag;
volatile bool sdbkupFlag;
volatile bool syncFlag;
volatile bool envReadFlag;

uint8_t cloud_connection_handler() {
  #if (PLATFORM_ID == PLAT_ELECTRON)
    // connectionless UDP,
    Particle.process();
    /*
    if (Particle.connected()) {
      return 0;
    } else if(!Cellular.ready()) {
      return 1;
    } else if(!Particle.connected()) {
      return 2;
    }
    */
    return 0;
  #endif

  #if (PLATFORM_ID == PLAT_PHOTON)
    uint8_t timeout = 5;
    Particle.process();
    while(!Particle.connected() && timeout--) {
      Particle.process();
      delay(1);
    }
    return 0;
  #endif
}

void watchdogCallback() {
  Serial.println("WATCHDOG!!!");
  System.reset();
}
void cloud_ISR() {
    cloudSendFlag = true;
}

void sdLog_ISR() {
    sdLogFlag = true;
}

void sdbkup_ISR(){
    sdbkupFlag = true;
}

void sync_ISR() {
    syncFlag = true;
}

void envRead_ISR(){
  envReadFlag = true;
}


void csv2Json(){
  // DEBUGGING
  /*
  for (int i = 0; i < 6; i++) {
   Serial.print(TSjson.msg[i]);
   Serial.print(",");
 }*/
  //Serial.println();
  //Serial.print("freeMemory: ");
  //Serial.println(System.freeMemory());

  TSjson.field1 = String(TSjson.msg[0]);
  TSjson.field2 = String(TSjson.msg[1]);
  TSjson.field3 = String(TSjson.msg[2]);
  TSjson.field4 = String(TSjson.msg[3]);
  TSjson.field5 = String(TSjson.msg[4]);
  TSjson.field6 = String(TSjson.msg[5]);
  TSjson.status = String(F("SD_SYNC"));

  //TSjson.createdAt = String(TSjson.msg[0]);
  TSjson.field7 = String("");
  TSjson.field8 = String("");

  // can only publish every 15 seconds to THINGSPEAK
  Particle.publish(String(pSubscriber.device_name) + "/TS", \
      "{ \"1\":\"" + TSjson.field1 + "\",\
      \"2\":\"" + TSjson.field2 + "\",\
      \"3\":\"" + TSjson.field3 + "\",\
      \"4\":\"" + TSjson.field4 + "\",\
      \"5\":\"" + TSjson.field5 + "\",\
      \"6\":\"" + TSjson.field6 + "\",\
      \"s\":\"" + TSjson.status + "\"}",\
      60,PRIVATE);

  Serial.println("SD Sync Publish");
}

void meas2Json() {

}

void parseConfigFile(char *filePath, char *key,char (&buf)[50]){
  if (sd.exists(filePath)) {
    char outbuf[30];
    sd.read(filePath,outbuf,sizeof(outbuf));
    char *pch = strtok(outbuf,"=");
    while (pch != NULL) {
      Serial.print(pch);
      //Serial.print(",");
      //TSjson.msg[i] = (char*)malloc(strlen(pch) + 1);
      //strcpy(outbuf,pch);
      if (strcmp(pch,key) == 0){
        pch = strtok(NULL,"=");
        Serial.print("found: ");
        Serial.println(pch);
        // remove trailing carriage return and line feed
        strncpy(buf,pch,strlen(pch)-2);
        Serial.println(buf);
      }else {
        pch = strtok(NULL,"=");
      }
    }
  }
}

// Publish can only be called every second
// Thus this can only do a line at a time,
// function called on a SECOND timer
void parseCSV() {
  // open file with "_TEMP", if not open
    // if file doesnt exist, STATE = CLOUD_CONNECTED
  // read line
  // convert line to JSON
  // publish
  char buf[200];
  int i;
  int status = sd.tempFileHandler(buf);
  switch(status) {
    case (1):
      Serial.println("moving to CLOUD CONNECTED");
      currentState = CLOUD_CONNECTED;
      break;
    case (2):
      // forces rescan
      break;
    case (0):
      Serial.println("reading Line:");
      Serial.print(buf);
      // still reading file, break apart BUF
      i = 0;
      char *pch;
      //char* strArray[40];
      char strArray[40];
      Serial.println(System.freeMemory());

      pch = strtok(buf,",");
      while (pch != NULL) {
        //Serial.print(pch);
        //Serial.print(",");
        //TSjson.msg[i] = (char*)malloc(strlen(pch) + 1);
        strcpy(TSjson.msg[i],pch);
        //strcpy(strArray, pch);
        //Serial.println(strArray);
        i++;
        pch = strtok(NULL,",");
      }
      Serial.println();

      csv2Json();
      //publishJSON();
      break;
    case (-1):
      // error
      break;
  }
}

void stateHandler() {
  enum State next_state = currentState;
  Particle.process();

  switch (currentState) {
    case STATE_START:
      if (Particle.connected()) {
          Serial.println("MADE IT TO START");
          Serial.println("Moving to SYNC");
          // SYNC will check for LOCAL SD storage, send data,
          // then return to CLOUD_CONNECTED
          //next_state = CLOUD_CONNECTED;
          next_state = SYNC;
      }else {
          Serial.println("Moving to LOG");
          next_state = LOCAL_LOG;
      }
      break;
    case CLOUD_CONNECTED:
      // STATE MACHINE should only reach this STATE from SYNC
      // Cloud disconnected, move state
      if (syncTimer.isActive()) {syncTimer.stop();}
      if (!Particle.connected()) {
        Serial.println("Moving to LOG");
        next_state = LOCAL_LOG;
      }
      break;
    case LOCAL_LOG:
      // stop CLOUD SEND
      if (cloudTimer.isActive()){cloudTimer.stop();}
      // start SD timer
      if (!sdLogTimer.isActive()){sdLogTimer.start();}

      if (Particle.connected()) {
        Serial.println("Moving to SYNC");
        next_state = SYNC;
      } else {
        /*
        if (!Cellular.ready()) {
          Cellular.connect();
        }*/
        //Particle.connect();
      }
      break;
    case SYNC:
      if (sdLogTimer.isActive()){sdLogTimer.stop();}
      if (Particle.connected()) {
        // CLOUD SEND interval running
        if (!cloudTimer.isActive()){cloudTimer.start();}

        // Cloud/SD sync interval running
        if (!syncTimer.isActive()) {syncTimer.start();}

      } else {
        // this is difficult. means system was reading file
        // and sending to CLOUD
        // we need to remember where in the file (last send)
        // and/or delete each data line as it is sent out
        if (syncTimer.isActive()) {syncTimer.stop();}
        Serial.println("Moving to LOG");
        next_state = LOCAL_LOG;
      }
      break;
  }
  // update SYSTEM
  currentState = next_state;
}


// param[out] - tstamp
void getTimeStamp(char *tstamp) {
  // ISO 8601
  sprintf(tstamp,"%04d%02d%02dT%02d%02d%02d",\
      Time.year(),Time.month(),Time.day(),Time.hour(),Time.minute(),Time.second());
}

void envRead(){
  //wd.checkin();
  env.currentStatus();
  //env.readMeasurements();
}

void ev_sd_log_backup() {
  char buf[200];
  char tstamp[60];
  char filePath[50];
  SdFile bkupFile;

  // create FILE NAME and path
  //sprintf(filePath, "%s_%d%d%d.csv",pSubscriber.device_name,Time.month(),Time.day(),Time.year());
  sprintf(filePath, "%d%d%d.csv",Time.month(),Time.day(),Time.year());
  Serial.println(filePath);

  // create HEADER section if FILE IS NEW
  if (!sd.exists(filePath)) {
      char head[200];
      sprintf(head,"%s,%s,%s,%s,%s,%s\r\n",F("Timestamp UTC"),env.csv_headers.rmsLNV_h, \
        env.csv_headers.avgPower_h, env.csv_headers.PF_h,\
        env.csv_headers.lineFrequency_h,env.csv_headers.crestFactor_h);
      sd.write_append(&bkupFile, filePath, head);
      bkupFile.close();
      //sd.close();
  }

  // allocate timestamp
  getTimeStamp(tstamp);

  // csv of DATA
  sprintf(buf, "%s,%.2f,%.2f,%.2f,%.2f,%.2f\r\n", \
      tstamp,\
      env.avg_meas.rmsLNV, \
      env.avg_meas.avgPower, \
      env.avg_meas.PF, \
      env.avg_meas.lineFrequency, \
      env.avg_meas.crestFactor);

  if (sd.write_append(&bkupFile,filePath,buf)){
    // error
    Serial.println("BKUP WRITE ERROR!!");
    bkupFile.getWriteError();
  }

  #ifdef API_TESTING
    uint32_t fSize = bkupFile.fileSize();
    Serial.print("file Size[kB]: ");
    Serial.println(fSize*0.001);
    float fSpace = sd.freeSpace();
    Serial.print("free Space[MB]: ");
    Serial.println(fSpace);
  #endif

  bkupFile.close();
  //sd.close();

  Serial.println(buf);
}

void ev_sd_log() {
    char buf[200];
    char tstamp[60];
    char filePath[60];
    SdFile tempFile;
    // ADD RETRIEVE ESP DATA
    /*env.readMeasurements();*/


    // create FILE NAME and path
    //sprintf(filePath, "%s_%d%d%d_temp.csv",pSubscriber.device_name,Time.month(),Time.day(),Time.year());
    sprintf(filePath, "%d%d%d_temp.csv",Time.month(),Time.day(),Time.year());

    Serial.println(filePath);

    // create HEADER section if FILE IS NEW
    if (!sd.exists(filePath)) {
        //Serial.println("printing headers");
        char head[200];
        sprintf(head,"%s,%s,%s,%s,%s,%s\r\n",F("Timestamp UTC"),env.csv_headers.rmsLNV_h, \
    		  env.csv_headers.avgPower_h, env.csv_headers.PF_h,\
    			env.csv_headers.lineFrequency_h,env.csv_headers.crestFactor_h);
        sd.write_append(&tempFile,filePath,head);
        tempFile.close();
    }

    // allocate timestamp
    getTimeStamp(tstamp);

    // csv of DATA
    sprintf(buf, "%s,%.2f,%.2f,%.2f,%.2f,%.2f\r\n", \
        tstamp,\
        env.avg_meas.rmsLNV, \
        env.avg_meas.avgPower, \
        env.avg_meas.PF, \
        env.avg_meas.lineFrequency, \
        env.avg_meas.crestFactor);

    //Serial.println("printing data");
    if (sd.write_append(&tempFile,filePath,buf)){
      // error
      Serial.println("SD TEMP WRITE ERROR!!");
    }

    tempFile.close();

    Serial.println(buf);

/*
    TSjson.field1 = String(143.124621,2);
    TSjson.field2 = String(0);
    TSjson.field3 = String(1);
    TSjson.field4 = String(1);
    TSjson.field5 = String(1);
    TSjson.field6 = String(1);
    TSjson.field7 = String(0);
    TSjson.field8 = String(1);

    String json2Send;
    createTSjson(TSjson,json2Send);
    Particle.publish(String(pSubscriber.device_name) + "/TS", json2Send,60,PRIVATE);
    Serial.println(json2Send);
*/
}

void ev_cloud_send() {
  //char tmp1[7], tmp2[7], tmp3[7], tmp4[7], tmp5[7], tmp6[7], tmp7[7],tmp8[7];
  char tstamp[50];

  //TSjson.api_key = "B47JW5I72JBCRLM5";
  // allocate timestamp
  getTimeStamp(tstamp);

  if (!env.isConnected) {
    Serial.println("no esp");
    TSjson.status = String(F("ESP_NOT_FOUND"));
  } else {
    Serial.println("EV Found");
    TSjson.status = String(F("ESP_FOUND"));
  }

  TSjson.field1 = String(tstamp);
  TSjson.field2 = String(env.avg_meas.rmsLNV,2);
  TSjson.field3 = String(env.avg_meas.avgPower,2);
  TSjson.field4 = String(env.avg_meas.PF,2);
  TSjson.field5 = String(env.avg_meas.lineFrequency,2);
  TSjson.field6 = String(env.avg_meas.crestFactor,2);

  //strcpy(TSjson.msg[0],tstamp);
  //sprintf(TSjson.msg[0],"%s",tstamp);
  sprintf(TSjson.msg[1],"%.2f",env.avg_meas.rmsLNV);
  sprintf(TSjson.msg[2],"%.2f",env.avg_meas.avgPower);
  sprintf(TSjson.msg[3],"%.2f",env.avg_meas.PF);
  sprintf(TSjson.msg[4],"%.2f",env.avg_meas.lineFrequency);
  sprintf(TSjson.msg[5],"%.2f",env.avg_meas.crestFactor);
  strncpy(TSjson.msg[0],tstamp,sizeof(TSjson.msg[0]));
  Serial.println(tstamp);
  Serial.println(TSjson.msg[1]);
  Serial.println(TSjson.msg[2]);
  Serial.println(TSjson.msg[3]);
  Serial.println(TSjson.msg[4]);
  Serial.println(TSjson.msg[5]);

  //TSjson.createdAt = String(tstamp);
  /*
  String refName = "ev";
  String name = env.getName();
  //Serial.println(name);
  int idx = name.indexOf(refName);
  //Serial.println(idx);
  if (idx < 0) {
      Serial.println("no esp");
      //Particle.publish(String(pSubscriber.device_name) + "/status","no ESP found");
      TSjson.status = String(F("ESP_NOT_FOUND"));
      TSjson.field1 = String(tstamp);
      TSjson.field2 = String(0);
      TSjson.field3 = String(0);
      TSjson.field4 = String(0);
      TSjson.field5 = String(0);
      TSjson.field6 = String(0);

  } else {
      Serial.println("EV Found");

      env.readMeasurements();
      TSjson.status = String(F("ESP_FOUND"));
      TSjson.field1 = String(tstamp);
      TSjson.field2 = String(env.meas.rmsLNV,2);
      TSjson.field3 = String(env.meas.avgPower,2);
      TSjson.field4 = String(env.meas.PF,2);
      TSjson.field5 = String(env.meas.lineFrequency,2);
      TSjson.field6 = String(env.meas.crestFactor,2);

    }
*/
    /*
    Particle.publish("thingspeak_ENV_1", \
        "{ \"1\":\"" + String(tmp1) + "\",\
        \"2\":\"" + String(tmp2) + "\",\
        \"3\":\"" + String(tmp3) + "\",\
        \"4\":\"" + String(tmp4) + "\",\
        \"5\":\"" + String(tmp5) + "\",\
        \"6\":\"" + String(tmp6) + "\",\
        \"7\":\"" + String(tmp7) + "\",\
        \"8\":\"" + String(tmp8) + "\",\
        \"k\":\"H6SBZRQMULDQ57E2\" }", \
        60,PRIVATE);
        */
        //publishJSONc();
        publishJSON();
}

void publishJSONc() {
  static char cJson[70];
  createJsonTS(TSjson,cJson);
  // make sure DEVICE_NAME is filled in,
  int s = strcmp(pSubscriber.device_name,"");
  Serial.print("DEVICE NAME: ");
  Serial.println(String(pSubscriber.device_name));
  if (s == 0){
  //if (strcmp(pSubscriber.device_name,"unknown") == 0) {
    Serial.println("PUBLISHED spark/device/name");
    Particle.process();
    Particle.publish("spark/device/name");
    Particle.process();
    Particle.process();
    Particle.process();
  }

  char b[25];
  strcpy(b,pSubscriber.device_name);
  strcat(b,"/TS");
  Serial.println(b);
  Serial.println(cJson);
  if (!Particle.publish(b,cJson,60,PRIVATE)) {
    Serial.println("failed to publish");
    currentState = LOCAL_LOG;
  }
  memset(cJson,0,sizeof(cJson));
}

void publishJSON() {
  String json2Send;
  createTSjson(TSjson,json2Send);
  Serial.println("SENDING:");
  Serial.println(json2Send);

  // make sure DEVICE_NAME is filled in,
  int s = strcmp(pSubscriber.device_name,"");
  Serial.print("DEVICE NAME: ");
  Serial.println(String(pSubscriber.device_name));
  if (s == 0){
  //if (strcmp(pSubscriber.device_name,"unknown") == 0) {
    Serial.println("PUBLISHED spark/device/name");
    Particle.process();
    Particle.publish("spark/device/name");
    Particle.process();
    Particle.process();
    Particle.process();
  }
  if (!Particle.publish(String(pSubscriber.device_name) + "/TS", json2Send,60,PRIVATE)) {
  //if (!Particle.publish(String(pSubscriber.device_name) + "/TEST", json2Send,60,PRIVATE)) {
    // event did not publish, enable SD logging
    currentState = LOCAL_LOG;
  }
  Serial.println(System.freeMemory());
}

//void updateSystemStatus(system_status_t status) {
    // state machine logic goes here

//}

void createJsonTS(json_t j, char *dest) {
  char holder[20];
  memset(holder,0,sizeof(holder));

  strcpy(dest,"{");
  sprintf(holder,"\"1\":\"%s\"", j.msg[0]);
  strcat(dest,holder);
  memset(holder,0,sizeof(holder));

  sprintf(holder,"\"2\":\"%.2f\"", j.msg[1]);
  strcat(dest,holder);
  memset(holder,0,sizeof(holder));

  sprintf(holder,"\"3\":\"%.2f\"", j.msg[2]);
  strcat(dest,holder);
  memset(holder,0,sizeof(holder));

  sprintf(holder,"\"4\":\"%.2f\"", j.msg[3]);
  strcat(dest,holder);
  memset(holder,0,sizeof(holder));

  sprintf(holder,"\"5\":\"%.2f\"", j.msg[4]);
  strcat(dest,holder);
  memset(holder,0,sizeof(holder));

  sprintf(holder,"\"6\":\"%.2f\"", j.msg[5]);
  strcat(dest,holder);
  memset(holder,0,sizeof(holder));

  strcat(dest,"}");
}

// Function to build the 'json' to trigger the Webhook.  To save characters the string only includes parameters that are not null.

void createTSjson(json_t j, String &dest)
{
  // dest = "{ \"k\":\"" + api_key + "\", \"1\":\""+ field1 +"\", \"2\":\""+ field2 +"\",\"3\":\""+ field3 +"\",\"4\":\""+ field4 +"\",\"5\":\""+ field5 +"\",\"6\":\""+ field6 +"\",\"7\":\""+ field7 +"\",\"8\":\""+ field8 +"\",\"a\":\""+ lat +"\",\"o\":\""+ lon +"\",\"e\":\""+ el +"\", \"s\":\""+ status +"\"}";

    dest = "{";

    if(j.field1.length()>0){
        dest = dest + "\"1\":\""+ j.field1 +"\"";
    }

    if(j.field2.length()>0){
        dest = dest + ",";
        dest = dest + "\"2\":\""+ j.field2 +"\"";
    }

    if(j.field3.length()>0){
        dest = dest + ",";
        dest = dest + "\"3\":\""+ j.field3 +"\"";
    }

    if(j.field4.length()>0){
        dest = dest + ",";
        dest = dest + "\"4\":\""+ j.field4 +"\"";
    }

    if(j.field5.length()>0){
        dest = dest + ",";
        dest = dest + "\"5\":\""+ j.field5 +"\"";
    }

    if(j.field6.length()>0){
        dest = dest + ",";
        dest = dest + "\"6\":\""+ j.field6 +"\"";
    }

    if(j.field7.length()>0){
        dest = dest + ",";
        dest = dest + "\"7\":\""+ j.field7 +"\"";
    }

    if(j.field8.length()>0){
        dest = dest + ",";
        dest = dest + "\"8\":\""+ j.field8 +"\"";
    }

    if(j.lat.length()>0){
        dest = dest + ",";
        dest = dest + "\"a\":\""+ j.lat +"\"";
    }

    if(j.lon.length()>0){
        dest = dest + ",";
        dest = dest + "\"o\":\""+ j.lon +"\"";
    }

    if(j.el.length()>0){
        dest = dest + ",";
        dest = dest + "\"e\":\""+ j.el +"\"";
    }

    if(j.status.length()>0){
        //dest = dest + "\"s\":\""+ j.status +"\",";
        dest = dest + ",";
        dest = dest + "\"s\":\""+ j.status +"\"";
    }

    if(j.api_key.length()>0){
      dest = dest + ",";
      dest = dest + "\"k\":\"" + j.api_key + "\"";
    }

    if (j.createdAt.length()>0) {
      dest = dest + ",";
      dest = dest + "\"created_at\":\"" + j.createdAt + "\"";
    }
    dest = dest + "}";

    //dest = dest + "\"k\":\"" + j.api_key + "\"}";
}

void printCellularStats(){

  #if (PLATFORM_ID == PLAT_ELECTRON)
  ArduinoOutStream cout(Serial);
  CellularSignal sig = Cellular.RSSI();
  // SYNTAX
  CellularBand band_avail;
  Cellular.getBandAvailable(band_avail);

  if (Cellular.getBandSelect(band_avail)) {
      cout << "Available Bands: ";
      for (int x=0; x<band_avail.count; x++) {
          Serial.printf("%d", band_avail.band[x]);
          if (x+1 < band_avail.count) Serial.printf(",");
      }
      Serial.println();
  }else {
      Serial.printlnf("Bands available not retrieved from the modem!");
  }

    cout << "RSSI: " << sig.rssi << endl;
    cout << "QUAL: " << sig.qual << endl;
    #endif
}

void printAuxStats() {
  #if (PLATFORM_ID == PLAT_ELECTRON)
  FuelGauge fuel;
  Serial.print("SoC: ");
  Serial.println( fuel.getSoC() );
  Serial.print("BattVOLTAGE: ");
  Serial.println( fuel.getVCell() );
  #endif
}
