
#include "SDLOGGER.h"



SDLOGGER::SDLOGGER(){

}

int SDLOGGER::begin(uint8_t cs, uint8_t div) {
    if (!this->sd.begin(cs,div)) {
      //sd.initErrorHalt("failed to begin");
      this->sdCardInitalized = false;
      return 1;
    }
    this->sdCardInitalized = true;
    return 0;
}

// searches current working directory for the file
int SDLOGGER::exists(const char* path) {
    if (!sdCardInitalized) {
      return 1;
    } else {
      return (int)(this->sd.exists(path));
    }
}

int SDLOGGER::open_append(const char* path) {
    if (!sdCardInitalized) {
      return 1;
    } else {
      if (!this->file.open(path, O_CREAT | O_APPEND | O_RDWR)) {
          return 1;
      }
      return 0;
    }
}

int SDLOGGER::open_append(FatFile* dirFile,const char* path){
  if (!sdCardInitalized) {
    return 1;
  }else {
    if (!dirFile->open(path,O_CREAT | O_APPEND | O_RDWR)) {
      Serial.println("open error");
      return 1;
    }
    return 0;
  }
}

int SDLOGGER::open(const char* path, uint8_t oflag) {
    if (!sdCardInitalized) {
      return 1;
    }else {
      if (!this->file.open(path, oflag)) {
          this->sd.errorHalt(F("open failed"));
          return 1;
      }
      return 0;
    }
}

// opens file and writes
// user must close file afterwards
int SDLOGGER::write_append(const char* path, const char* str) {
    if (!sdCardInitalized) {
      return 1;
    }else {
      if (!this->open_append(path)) {
          if (!this->write(str)){
            return 0;
          }
      }
      return 1;
    }
}

int SDLOGGER::write_append(FatFile* dirFile,const char* path, const char* str){
  if (!sdCardInitalized) {
    return 1;
  }else {
    if (!this->open_append(dirFile,path)) {
        if (!this->write(dirFile,str)){
          // success
          return 0;
        }
    }
    return 1;
  }
}

int SDLOGGER::write(FatFile* dirFile, const char* str){
  if (!sdCardInitalized) {
    return 1;
  }else {
    if (dirFile->isOpen()) {
        if (dirFile->write(str) < 0) {
            Serial.println("file write error");
            return 1;
        }
        return 0;
    }
    return 1;
  }
}

// user must open file first
int SDLOGGER::write(const char* str){
    if (!sdCardInitalized) {
      return 1;
    }else {
      if (this->file.isOpen()) {
          if (this->file.write(str) < 0) {
              return 1;
          }
          return 0;
      }
      return 1;
    }
}

int SDLOGGER::read(const char* path, uint8_t* buf) {
    if (!sdCardInitalized) {
      return 1;
    }else {
      if (!this->file.isOpen()) {
          this->file.open(path, O_READ);
      }
      // start at beginning of file
      //this->file.rewind();
      int32_t nr = file.read(buf, sizeof(buf));
      if (nr != sizeof(buf)) {
        sd.errorPrint("read failed");
        file.close();
        return 1;
      }
      return 0;
    }
}

int SDLOGGER::read(const char* path, char* buf, uint8_t size) {
    if (!sdCardInitalized) {
      return 1;
    }else {
      if (!this->file.isOpen()) {
          this->file.open(path, O_READ);
      }
      // start at beginning of file
      //this->file.rewind();
      int32_t nr = file.read(buf, size);
      if (nr != size) {
        sd.errorPrint("read failed");
        this->file.close();
        return 1;
      }
      this->file.close();
      return 0;
    }
}

// param[in] - fNameSubString
// param[out] - fileCount
// param[out] - fileIdx
// use, to open from INDEX
// File.open(sd.vwd(), fileIndex[i], O_READ)
int SDLOGGER::findFile(const char* fNameSubString,int &fileCount, uint16_t (&fileIndex)[TEMP_IDX_SIZE]) {
  //size_t fileCount = 0;
  //uint16_t fileIndex[50];
  SdFile lFile;
  dir_t dir;
  fileCount = 0;
  char name[50];
  sd.vwd()->rewind();
  while (lFile.openNext(sd.vwd(), O_READ)) {
    lFile.getName(name,50);

    char *pch = strstr(name,fNameSubString);
    if (pch != NULL) {
      Serial.println(name);
      //Serial.println(" MATCH ");
      //fileIndex[fileCount++] = lFile.curPosition()/32;
      fileIndex[fileCount++] = lFile.dirIndex();
      Serial.print("FILE IDX: ");
      Serial.println(fileIndex[fileCount-1]);
    }
    memset(name,0,sizeof(name));

    lFile.close();
  }

  for (size_t j = 0; j < fileCount; j++) {
   if (lFile.open(sd.vwd(), fileIndex[j], O_READ)){// error("open failed");
     lFile.getName(name,50);
     //PgmPrint("Opened: ");
     Serial.print("Opened: ");
     Serial.println(name);
     // process file here
     lFile.close();
   }
 }

/*
  SINGLE_THREADED_BLOCK() {
    sd.vwd()->rewind();
    // find files
     while (sd.vwd()->readDir(&dir) == sizeof(dir)) {
       Serial.println((char*)&dir.name);

       //if (strncmp((char*)&dir.name[8], fNameSubString, sizeof(fNameSubString))) continue;
       if (strncmp((char*)&dir.name, fNameSubString, sizeof(fNameSubString))) continue;
       if (fileCount >= TEMP_IDX_SIZE){}// error("Too many files");
       fileIndex[fileCount++] = sd.vwd()->curPosition()/sizeof(dir) - 1;
     }

     /* // USEFUL for DEBUGGING
     Serial.print("fileCount: ");
     Serial.println(fileCount);
     for (size_t i = 0; i < fileCount; i++) {
      if (!lFile.open(sd.vwd(), fileIndex[i], O_READ)){}// error("open failed");
        lFile.getName(name,13);
        //PgmPrint("Opened: ");
        Serial.println(name);
        // process file here
        lFile.close();
    }
    */
  //}

}

// FINDS, OPENS, READS, file with "_temp" in name
// return 1 when NO MORE TEMP files available
// Return 0 when reading temp file
int SDLOGGER::tempFileHandler(char (&buf)[TEMP_BUFFER_SIZE]) {
  //char buf[200];
  //if (!multiFile.fileCount) {
  if (this->multiFile.scanFileSystem) {
    findFile(F("_temp"),this->multiFile.fileCount,this->multiFile.fileIdx);
    Serial.print("files found: ");
    Serial.println(this->multiFile.fileCount);
    if (!this->multiFile.fileCount) {
      // no file open
      // no new files found
      // change state
      return 1;
    }
  }

  if (!multiFile.tempFile.isOpen()) {
      SINGLE_THREADED_BLOCK() {
        sd.vwd()->rewind();
        Serial.print("attempting to openIDX: ");
        Serial.println(this->multiFile.fileIdx[0]);
      // FILES FOUND, open file
        if (this->multiFile.tempFile.open(sd.vwd(), this->multiFile.fileIdx[0], O_READ)) {
          Serial.println("IDX Opened, reading");
          // new OPEN, extract HEADER
          this->multiFile.tempFile.fgets(buf,TEMP_BUFFER_SIZE);
        } else {
          // error
          return -1;
        }
      }
      // update pointer in file
      this->multiFile.lastFilePosition = multiFile.tempFile.curPosition();
      // just opened a file, turn off FILE SCAN
      this->multiFile.scanFileSystem = false;
  }
  Serial.print("last file Position: ");
  Serial.println(this->multiFile.lastFilePosition);

  // OPEN file Exists, read from last location
  this->multiFile.tempFile.seekSet(multiFile.lastFilePosition);
  if (this->multiFile.tempFile.fgets(buf,TEMP_BUFFER_SIZE)) {
    // update last position
    this->multiFile.lastFilePosition = this->multiFile.tempFile.curPosition();
  } else {
    SINGLE_THREADED_BLOCK() {
      Serial.print("EOF ");
      char name[50];
      this->multiFile.tempFile.getName(name,50);

      // EOF
      //this->multiFile.tempFile.close();
      //this->multiFile.tempFile.sync();
      if (!sd.remove(name)) {
        Serial.println("failed to delete");
      } else {
        this->multiFile.scanFileSystem = true;
        this->multiFile.lastFilePosition = 0;
      }
    }


    return 2;
  }

  return 0;
}


bool SDLOGGER::close() {
    return this->file.close();
}

// returns VOLUME FREE SPACE [MB]
float SDLOGGER::freeSpace() {
  //cout << F("freeClusterCount() call time: ");
  //uint32_t m = micros();
  uint32_t volFree = sd.vol()->freeClusterCount();
  //cout << micros() - m << F(" micros\n");
  //cout << F("freeClusters: ") <<  volFree << setprecision(3) << endl;
  float fs = 0.000512*volFree*sd.vol()->blocksPerCluster();
  return fs;
  //cout << F("freeSpace: ") << fs << F(" MB (MB = 1,000,000 bytes)\n\n");
}

void SDLOGGER::cidDmp() {
  cid_t cid;
  ArduinoOutStream cout(Serial);
  if (!this->sd.card()->readCID(&cid)) {
    this->sd.errorHalt(F("readCID failed"));
    //error("readCID failed");
  }
  cout << F("\nManufacturer ID: ");
  cout << hex << int(cid.mid) << dec << endl;
  cout << F("OEM ID: ") << cid.oid[0] << cid.oid[1] << endl;
  cout << F("Product: ");
  for (uint8_t i = 0; i < 5; i++) {
    cout << cid.pnm[i];
  }
  cout << F("\nVersion: ");
  cout << int(cid.prv_n) << '.' << int(cid.prv_m) << endl;
  cout << F("Serial number: ") << hex << cid.psn << dec << endl;
  cout << F("Manufacturing date: ");
  cout << int(cid.mdt_month) << '/';
  cout << (2000 + cid.mdt_year_low + 10 * cid.mdt_year_high) << endl;
  cout << endl;
}
