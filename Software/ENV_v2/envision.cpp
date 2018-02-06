
#include "envision.h"
#include "application.h"
#include <stdlib.h>

//env_cmd commands;
char serial1buf[64];

envision::envision(){

    commands.version_request.cmd = "gN";//ver;
    commands.version_request.bytes = 4;
    commands.version_request.encoding = "ascii";

    commands.logging.cmd = "g\\";//cStatus;
    commands.logging.bytes = 155;
    commands.logging.encoding = "hex";

    commands.unique_name.cmd = "gP";//name;
    commands.unique_name.bytes = 10;
    commands.unique_name.encoding = "ascii";

    commands.LF.cmd = "g;";//freq;
    commands.LF.bytes = 3;
    commands.LF.encoding = "hex";

    commands.VLN.cmd = "g4";//vln;
    commands.VLN.bytes = 2;
    commands.VLN.encoding = "hex";

    commands.rmsLNG.cmd = "g5";
    commands.rmsLNG.bytes = 3;
    commands.rmsLNG.encoding = "hex";

    commands.rmsAmp.cmd = "g6";
    commands.rmsAmp.bytes = 2;
    commands.rmsAmp.encoding = "hex";

    commands.peakVLN.cmd = "g7";
    commands.peakVLN.bytes = 2;
    commands.peakVLN.encoding = "hex";

    commands.avgPower.cmd = "g8";
    commands.avgPower.bytes = 2;
    commands.avgPower.encoding = "hex";

    commands.PF.cmd = "g:";
    commands.PF.bytes = 2;
    commands.PF.encoding = "hex";

    commands.crestFactor.cmd = "g<";
    commands.crestFactor.bytes = 2;
    commands.crestFactor.encoding = "hex";

    commands.powerOutageCount.cmd = "g>";
    commands.powerOutageCount.bytes = 2;
    commands.powerOutageCount.encoding = "hex";

}

int envision::begin(int baudrate)
{
    Serial1.begin(baudrate);
    baudRate = baudrate;
    return 1;
}

int envision::currentStatus() {

    // ALL OF THIS CAN BE CLEANED UP
    // for now, it works. This route was taken because INDIVIDUAL QUERIES
    // caused alot of dropped messages. This route QUERIES a single commmand
    // parses the message. Plus, data is aligned in TIME as all readings are
    // returned simulanteously

    String buf;
    char buffer[156];

    static uint8_t retryCount = 0;
    //this->sendCommand(this->commands.logging.cmd);
    Serial1.print(char(103));
    delay(50);
    Serial1.print(char(92));
    delay(2);
    uint8_t timeout = 1500;
    while (Serial1.available() < this->commands.logging.bytes) {
      //Serial.println("waiting");
      delay(1);
      if (timeout-- <= 0){break;}// {return -1;}
    }
    int bytesToRead = Serial1.available();
    Serial.print("bytes: ");
    Serial.println(bytesToRead);
    //if (bytesToRead > 0){
  //  while(Serial1.available()) {
      SINGLE_THREADED_BLOCK(){
        /*
            int b = Serial1.read();
            char bb[3];
            sprintf(bb,"%c",b);
            String loc = String(bb);
            buf.concat(loc);
            Serial.println(buf);
            */
            for (int i = 1; i <= bytesToRead; i++) {
                int b = Serial1.read();
                char bb[3];

                buffer[i-1] = b;
                sprintf(bb,"%c",b);

                // try to remove dynamic allocation
                //String loc = String(bb);
                //buf.concat(loc);
                //Serial.println(buf);
            }
        }

        // check to see if this works
        buf = String(buffer);
        Serial.println("TESTING:");
        Serial.println(buf);

        if (bytesToRead >= 63){
        char holder[5];
        int idx = buf.indexOf("VL");
        Serial.print("IDX: ");
        Serial.println(idx);

        // check data alignment
        Serial.println(buffer[31]);
        if (buffer[31] == 86) {
          isConnected = true;

            //String sub = buf.substring(idx+2,idx+4);
            //sub.toCharArray(holder, sizeof(holder));
            //uint32_t num1 = holder[0] << 8 | holder[1];
          uint32_t num1 = buffer[33] << 8 | buffer[34];
          int s = this->commands.VLN.bytes * 8;
          //float factor = pow(2,s);
          float pre = (float)num1 / (pow(2,s));
          this->meas.rmsLNV = pre * 512;
          Serial.print("rmsLNV:: ");
          Serial.println(meas.rmsLNV);

          num1 = 0;
          memset(holder,0,sizeof(holder));

          idx = buf.indexOf("A");
          if (idx) {
              //Serial.print("IDX: ");
              //Serial.println(idx);
              //sub = buf.substring(idx+1,idx+2);
              //Serial.println(sub);
              //sub.toCharArray(holder, sizeof(holder));
            num1 = buffer[41] << 8 | buffer[42];
            s = this->commands.rmsAmp.bytes * 8;
              //float factor = pow(2,s);
            pre = (float)num1 / (pow(2,s));
            this->meas.rmsAmp = pre * 256;
            Serial.print("rmsAMP:: ");
            Serial.println(meas.rmsAmp);
          }

          num1 = 0;
          memset(holder,0,sizeof(holder));

          idx = buf.indexOf("W");
          if (idx) {
              //Serial.print("IDX: ");
              //Serial.println(idx);
              //sub = buf.substring(idx+1,idx+2);
              //Serial.println(sub);
              //sub.toCharArray(holder, sizeof(holder));
            num1 = buffer[44] << 8 | buffer[45];
            float scaling = 131072;
            if (num1 & 0x8000) {
                  scaling = -scaling;
                  num1 = !num1 + 1;
            }
            // 2 byte 2 Complement binary fraction, MSB is sign bit, 15 bits of data
            s = (this->commands.avgPower.bytes * 8) - 1;
            //float factor = pow(2,s);
            pre = (float)num1 / (pow(2,s));
            this->meas.avgPower =  (pre * scaling);
            Serial.print("avgPWR:: ");
            Serial.println(meas.avgPower);
          }

          num1 = 0;
          memset(holder,0,sizeof(holder));

          idx = buf.indexOf("PF");
          if (idx) {
              //Serial.print("IDX: ");
              //Serial.println(idx);
              //sub = buf.substring(idx+1,idx+2);
              //Serial.println(sub);
              //sub.toCharArray(holder, sizeof(holder));

            num1 = buffer[45] << 8 | buffer[46];
            float scaling = 1;
            uint8_t bFraction = (num1 >> 8);
            if (bFraction & 0x80) {
                  scaling = -scaling;
                  bFraction = !bFraction + 1;
            }
            int dataBits = 7;

              //uint16_t lag = data & 0x000000FF;
            float pre = (float)bFraction / (pow(2,dataBits));
            if ((num1 & 0x000000FF) == 0x4C) {
                // LAGGING
              pre = -pre;
            }
            this->meas.PF = pre*scaling;
            Serial.print("powerFactor:: ");
            Serial.println(meas.PF);
          }

          num1 = 0;
          memset(holder,0,sizeof(holder));

          idx = buf.indexOf("F");
          if (idx) {
              //Serial.print("IDX: ");
              //Serial.println(idx);
              //sub = buf.substring(idx+1,idx+2);
              //Serial.println(sub);
              //sub.toCharArray(holder, sizeof(holder));

            num1 = buffer[51] << 16 | buffer[52] << 8 | buffer[53];
            s = this->commands.LF.bytes * 8;
              //Serial.println(s,DEC);
              //Serial.println(factor,DEC);
            float pre = (float)num1 / (pow(2,s));
            this->meas.lineFrequency =  (pre * 8000);
            Serial.print("lineFrequency:: ");
            Serial.println(meas.lineFrequency);
          }

          num1 = 0;
          memset(holder,0,sizeof(holder));

          idx = buf.indexOf("CF");
          if (idx) {
              //Serial.print("IDX: ");
              //Serial.println(idx);
              //sub = buf.substring(idx+1,idx+2);
              //Serial.println(sub);
              //sub.toCharArray(holder, sizeof(holder));

            num1 = buffer[56] << 8 | buffer[57];

            float lead = (float)(num1 >> 8);
            uint16_t lag = num1 & 0x000000FF;
            int dataBits = 8;
            pre = (float)lag / (pow(2,dataBits));
            this->meas.crestFactor = pre + lead;
            Serial.print("crestFactor:: ");
            Serial.println(meas.crestFactor);

              // update and average
            this->averageMeasurements();
            retryCount = 0;
          }
        } else {
          // data alignment
          isConnected = false;
          retryCount++;
        }
        // no response

        if (retryCount++ >= 5) {
          // assume no response means no power, ie. zeros
          this->meas.rmsLNV = 0;
          this->meas.rmsAmp = 0;
          this->meas.avgPower = 0;
          this->meas.PF = 0;
          this->meas.lineFrequency = 0;
          this->meas.crestFactor = 0;
          this->averageMeasurements();
          isConnected = false;
          retryCount = 0;
        }
      }
  //}
  return 1;
}

//if (data >= 2 && data <= 146812)
float envision::readLineFrequency() {
    float scaling = 8000;
    this->sendCommand(this->commands.LF.cmd);
    delay(5);
    //uint32_t data = this->getResponse(this->commands.LF);
    uint32_t data;
    if (this->getResponse(this->commands.LF,&data) < 0) {
      // error
      return -1;
    } else {
    //Serial.print("line Freq: ");
    //Serial.println(data);
      int s = this->commands.LF.bytes * 8;
      //Serial.println(s,DEC);
      float factor = pow(2,s);
      //Serial.println(factor,DEC);
      float pre = (float)data / (pow(2,s));
      return (pre * scaling);
    }

    /*
    uint32_t data = this->getResponse(this->commands.LF);
    Serial.print("line Freq: ");
    Serial.println(data);
    int s = this->commands.LF.bytes * 8;
    //Serial.println(s,DEC);
    float factor = pow(2,s);
    //Serial.println(factor,DEC);
    float pre = (float)data / (pow(2,s));
    return (pre * scaling);
    */
}


//if (data < 65535 && data > 38)
// returns -1 if invalid reading
float envision::readRMSLN() {
    float scaling = 512;
    this->sendCommand(this->commands.VLN.cmd);
    delay(5);
    //uint32_t data = this->getResponse(this->commands.VLN);
    uint32_t data;
    if (this->getResponse(this->commands.VLN, &data) >= 0){
    //Serial.println(data);
      int s = this->commands.VLN.bytes * 8;
      float factor = pow(2,s);
      float pre = (float)data / (pow(2,s));
      //Serial.println(pre);
      return (pre * scaling);
    }else {
      return -1;
    }
}

//if (data >= && data <= 64102)
float envision::readRMSNG() {
    float scaling = 65536;
    this->sendCommand(this->commands.rmsLNG.cmd);
    delay(5);
    //uint32_t data = this->getResponse(this->commands.rmsLNG);
    uint32_t data;
    if (this->getResponse(this->commands.rmsLNG,&data) >= 0) {
      //Serial.print("NG: ");
      //Serial.println(data);
      int s = this->commands.rmsLNG.bytes * 8;
      float factor = pow(2,s);
      float pre = (float)data / (pow(2,s));
      return (pre * scaling);
    }else {
      return -1;
    }
}

float envision::readRMSCurrent() {
    float scaling = 256;
    this->sendCommand(this->commands.rmsAmp.cmd);
    delay(5);
    //uint32_t data = this->getResponse(this->commands.rmsAmp);
    uint32_t data;
    if (this->getResponse(this->commands.rmsAmp,&data) >= 0) {
      //Serial.print("rmsAMP: ");
      //Serial.println(data);
      int s = this->commands.rmsAmp.bytes * 8;
      float factor = pow(2,s);
      float pre = (float)data / (pow(2,s));
      return (pre * scaling);
    } else {
      return -1;
    }
}

float envision::readAVGPower() {
  float scaling = 131072;
  this->sendCommand(this->commands.avgPower.cmd);
  delay(5);
  //uint32_t data = this->getResponse(this->commands.avgPower);
  uint32_t data;
  if (this->getResponse(this->commands.avgPower,&data) >= 0) {
    //Serial.print("avePower: ");
    //Serial.println(data);
    if (data & 0x8000) {
          scaling = -scaling;
          data = !data + 1;
    }
    // 2 byte 2 Complement binary fraction, MSB is sign bit, 15 bits of data
    int s = (this->commands.avgPower.bytes * 8) - 1;
    //float factor = pow(2,s);
    float pre = (float)data / (pow(2,s));
    return (pre * scaling);
  }else {
    return -1;
  }
}

float envision::readPeakLNV() {
    float scaling = 512;
    this->sendCommand(this->commands.peakVLN.cmd);
    delay(5);
    //uint32_t data = this->getResponse(this->commands.peakVLN);
    uint32_t data;
    if (this->getResponse(this->commands.peakVLN,&data) >= 0) {
      if (data & 0x8000) {
            scaling = -scaling;
            data = !data + 1;
      }
      // 2 byte 2 Complement binary fraction, MSB is sign bit, 15 bits of data
      int s = (this->commands.avgPower.bytes * 8) - 1;
      //float factor = pow(2,s);
      float pre = (float)data / (pow(2,s));
      return (pre * scaling);
    }else {
      return -1;
    }
}

float envision::readCrestFactor() {
    this->sendCommand(this->commands.crestFactor.cmd);
    delay(5);
    //uint32_t data = this->getResponse(this->commands.crestFactor);
    uint32_t data;
    if (this->getResponse(this->commands.crestFactor,&data) >= 0) {
      float lead = (float)(data >> 8);
      uint16_t lag = data & 0x000000FF;
      int dataBits = 8;
      float pre = (float)lag / (pow(2,dataBits));
      return (pre + lead);
    } else {
      return -1;
    }
}

float envision::readPowerFactor() {
  float scaling = 1;
  this->sendCommand(this->commands.PF.cmd);
  delay(5);
  //uint32_t data = this->getResponse(this->commands.PF);
  uint32_t data;
  if (this->getResponse(this->commands.PF,&data) >= 67) { // 67 is 0x43
    Serial.print("pF: ");
    Serial.println(data);
    uint8_t bFraction = (data >> 8);
    if (bFraction & 0x80) {
          scaling = -scaling;
          bFraction = !bFraction + 1;
    }
    int dataBits = 7;

    //uint16_t lag = data & 0x000000FF;
    float pre = (float)bFraction / (pow(2,dataBits));
    if ((data & 0x000000FF) == 0x4C) {
      // LAGGING
      pre = -pre;
    }
    return (pre * scaling);
  } else {
    return -1;
  }
}

uint16_t envision::readPowerOutageCount() {
  this->sendCommand(this->commands.powerOutageCount.cmd);
  delay(5);
  //uint32_t data = this->getResponse(this->commands.powerOutageCount);
  uint32_t data;
  if (this->getResponse(this->commands.powerOutageCount) >= 0) {
    return (uint16_t)data;
  }else {
    return -1;
  }

}

int envision::readMeasurements(){

    //String refName = "ev";
    //String name = this->getName();
    //Serial.print("EV NAME: ");
    //Serial.println(name);
    //int idx = name.indexOf(refName);
/*
    this->meas.rmsLNV           = this->readRMSLN();
    serialBuffer = String("");
    Serial.println(this->meas.rmsLNV);
    // make sure we can communicate
    if (this->meas.rmsLNV < 0) {
      meas.rmsLNV           = 0;
      serialBuffer = String("");
      meas.rmsLNG           = 0;
      serialBuffer = String("");
      meas.peakVLN          = 0;
      serialBuffer = String("");
      meas.rmsAmp           = 0;
      serialBuffer = String("");
      meas.PF               = 0;
      serialBuffer = String("");
      meas.avgPower         = 0;
      serialBuffer = String("");
      meas.lineFrequency    = 0;
      serialBuffer = String("");
      meas.crestFactor      = 0;
      serialBuffer = String("");
      isConnected = false;

//      if (errorCount++ >= MAX_ERROR) {
//        Serial1.end();
//        Serial1.begin(baudRate);
//        errorCount = 0;
//        Serial.println("SERIAL1 RESET");
//      }
      // average measurements
      this->averageMeasurements();
    } else {
    */
      uint8_t errorCount = 0;

      float data;
      data = this->readRMSLN();
      if (data >= 0) {
        this->meas.rmsLNV = data;
        //avg_meas.rmsLNV = exponentialMovingAverage(avg_meas.rmsLNV,meas.rmsLNV,window_avg);
      }else {
        Serial.println("LNrms read error");
        errorCount++;
      }

      data = this->readRMSNG();
      if (data >= 0) {
        this->meas.rmsLNG  = data;
        //avg_meas.rmsLNG = exponentialMovingAverage(avg_meas.rmsLNG,meas.rmsLNG,window_avg);
      }else {
        Serial.println("NGrms read error");
        errorCount++;
      }

      data = this->readPeakLNV();
      if (data >= 0) {
        this->meas.peakVLN  = data;
        //avg_meas.peakVLN = exponentialMovingAverage(avg_meas.peakVLN,meas.peakVLN,window_avg);
      }else {
        Serial.println("LNVpeak read error");
        errorCount++;
      }

      data = this->readRMSCurrent();
      if (data >= 0) {
        this->meas.rmsAmp  = data;
        //avg_meas.rmsAmp = exponentialMovingAverage(avg_meas.rmsAmp,meas.rmsAmp,window_avg);
      }else {
        Serial.println("current read error");
        errorCount++;
      }

      data = this->readPowerFactor();
      //Serial.println("powerFactor: ");
      //Serial.println(data);
      if (data >= 0) {
        this->meas.PF  = data;
        //avg_meas.PF = exponentialMovingAverage(avg_meas.PF,meas.PF,window_avg);
      }else {
        Serial.println("power factor read error");
        errorCount++;
      }

      // NEED TO TRY USING serialEvent1 again
      // that worked at some point
      data = this->readLineFrequency();
      if (data >= 0) {
        this->meas.lineFrequency = data;
        //avg_meas.lineFrequency = exponentialMovingAverage(avg_meas.lineFrequency,meas.lineFrequency,window_avg);
      }else {
        Serial.println("line frequency read error");
        errorCount++;
      }

      data = this->readAVGPower();
      if (data >= 0) {
        this->meas.avgPower = data;
        //avg_meas.avgPower = exponentialMovingAverage(avg_meas.avgPower,meas.avgPower,window_avg);
      }else {
        Serial.println("avgPWR read error");
        errorCount++;
      }

      data = this->readCrestFactor();
      //Serial.println("crestFactor: ");
    //  Serial.println(data);
      if (data >= 0) {
        this->meas.crestFactor = data;
        //avg_meas.crestFactor = exponentialMovingAverage(avg_meas.crestFactor,meas.crestFactor,window_avg);
      }else {
        Serial.println("crest read error");
        errorCount++;
      }

      /*
      this->meas.rmsLNG           = this->readRMSNG();
      this->meas.peakVLN          = this->readPeakLNV();
      this->meas.rmsAmp           = this->readRMSCurrent();
      this->meas.PF               = this->readPowerFactor();
      this->meas.lineFrequency    = this->readLineFrequency();
      this->meas.avgPower         = this->readAVGPower();
      this->meas.crestFactor      = this->readCrestFactor();
      */
      this->meas.powerOutageCount = this->readPowerOutageCount();

      if (errorCount) {
        isConnected = false;
        errorCount = 0;
      }else {
        // only average if ALL measurements were returned
        // this is to ensure timeseries stays accurate
        isConnected = true;
        this->averageMeasurements();
      }
  //  }
}

int envision::averageMeasurements() {

  // don't include error measurement
  if (meas.rmsLNV >= 0) {
    // perform EXPONENTIAL AVERAGE
    avg_meas.rmsLNV = exponentialMovingAverage(avg_meas.rmsLNV,meas.rmsLNV,window_avg);
    avg_meas.rmsLNG = exponentialMovingAverage(avg_meas.rmsLNG,meas.rmsLNG,window_avg);
    avg_meas.peakVLN = exponentialMovingAverage(avg_meas.peakVLN,meas.peakVLN,window_avg);
    avg_meas.rmsAmp = exponentialMovingAverage(avg_meas.rmsAmp,meas.rmsAmp,window_avg);
    avg_meas.PF = exponentialMovingAverage(avg_meas.PF,meas.PF,window_avg);
    avg_meas.avgPower = exponentialMovingAverage(avg_meas.avgPower,meas.avgPower,window_avg);
    avg_meas.lineFrequency = exponentialMovingAverage(avg_meas.lineFrequency,meas.lineFrequency,window_avg);
    avg_meas.crestFactor = exponentialMovingAverage(avg_meas.crestFactor,meas.crestFactor,window_avg);

    // just a count, dont' average
    avg_meas.powerOutageCount = meas.powerOutageCount;
  }

  return 0;
}

float envision::exponentialMovingAverage(float avg, float input, float windowSize) {
  avg -= avg/windowSize;
  avg += input/windowSize;
  return avg;
}


int envision::sendCommand(String cmdName) {
    //String cmdString = commands.(cmdName).string;

    // Use single Thread block, atomic block will not work
      for (int i = 0; i < 2; i++) {
        char c = cmdName.charAt(i);
        //Serial.println(c);
        Serial1.print(c);
        delay(10);
        //Serial1.write(cmdName);
        //Serial1.flush();
    }
    return 1;

}


uint32_t envision::getResponse(command_subset cmdName) {
    //int bytesAvailable = Serial1.available();

    char buf[cmdName.bytes];
    uint32_t buffer = 0;
    uint8_t timeout = 5;
    while (Serial1.available() == 0 && timeout) {
        delay(1);
        timeout--;
        //Serial.println("timout:");
    }

    if (Serial1.available() > 0){
      SINGLE_THREADED_BLOCK(){
            for (int i = 1; i <= cmdName.bytes; i++) {
                int b = Serial1.read();
                //uint8_t b = (uint8_t)Serial1.read();
                buffer |= b << (cmdName.bytes * 8 - (8*i));
                //Serial.print(buffer,HEX);
            }
      }
    }
    this->flushSerial();
    return buffer;
}

int envision::getResponse(command_subset cmdName, uint32_t *buffer) {
    //int bytesAvailable = Serial1.available();

    //char buf[cmdName.bytes];
    uint32_t buf = 0;
    //uint32_t buffer = 0;
    uint8_t timeout = 500;
    while (Serial1.available() < cmdName.bytes) {
      //Serial.println("waiting");
      delay(1);
      if (timeout-- <= 0) {return -1;}
    }
    /*
    while (Serial1.available() == 0 && timeout) {
        delay(1);
        timeout--;
      //  Serial.println("timout:");
    }
*/
    //Serial.print("bytes available: ");
    //Serial.println(Serial1.available());
    if (Serial1.available() > 0){
      SINGLE_THREADED_BLOCK(){
            for (int i = 1; i <= cmdName.bytes; i++) {
                int b = Serial1.read();
                //Serial.print(b);
                //Serial.print(' ');
                //uint8_t b = (uint8_t)Serial1.read();
                buf |= b << (cmdName.bytes * 8 - (8*i));
                //Serial.print(buf,HEX);
                //Serial.print(' ');
            }
      }
      *buffer = buf;
      this->flushSerial();
    } else {
      // no bytes to read
      //Serial.println("no bytes read");
      return -1;
    }
    return 0;
}

void envision::serialHandler(const char* c){

}

void envision::serialHandler(int c){
/*
  char buf[5];
  sprintf(buf,"%c",c);
  Serial.println();
  Serial.println(buf);

  String b = String(buf);
  serialBuffer.concat(b);
  Serial.println(serialBuffer);
*/
}

void envision::testHandler(){
  this->sendCommand(this->commands.VLN.cmd);
  delay(10);
  Serial.println(serialBuffer.c_str());
  serialBuffer = "";
}

String envision::getName() {
    //char buf[12];
    String buf;
    Serial1.print("g\\");
    //Serial1.print(F("gP"));
    //this->sendCommand(this->commands.unique_name.cmd);
    delay(5);
    uint8_t timeout = 5;
    while (Serial1.available() < this->commands.unique_name.bytes) {
        delay(1);
        if (timeout-- <= 0) {return String(-1);}
        //Serial.println("timout:");
    }
    /*
    int bytesToRead = Serial1.available();
    if (bytesToRead > 0){
      SINGLE_THREADED_BLOCK(){
            for (int i = 1; i <= bytesToRead; i++) {
                int b = Serial1.read();
                char bb[3];
                sprintf(bb,"%c",b);
                String loc = String(bb);
                buf.concat(loc);

            }
        }
        this->unique_name = buf;
    }
    */
    SINGLE_THREADED_BLOCK() {
      while(Serial1.available() > 0) {
        int b = Serial1.read();
        char bb[3];
        sprintf(bb,"%c",b);
        String loc = String(bb);
        buf.concat(loc);
      }
    }
    this->unique_name = buf;

    this->flushSerial();
    return buf;
}

void envision::flushSerial() {
  while ((Serial1.read() >= 0)){}
}
