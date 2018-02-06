
#ifndef _SDLOGGER_H_
#define _SDLOGGER_H_

#include "application.h"
#include "SdFat.h"

#define TEMP_BUFFER_SIZE  200
#define TEMP_IDX_SIZE     50
//#define error(s) sd.errorHalt(F(s))

class SDLOGGER {
public:

    bool sdCardInitalized;
    uint32_t lastFilePosition = 0;
    File file;
    //File tempFile;
    SdFat sd;
    SDLOGGER();
    int begin(uint8_t cs, uint8_t divisor);
    int open_append(const char* path);
    int open_append(FatFile* dirFile,const char* path);
    int open(const char* path, uint8_t oflag);
    int write(const char* str);
    int write(FatFile* dirFile, const char* str);
    int write_append(const char* path, const char* str);
    int write_append(FatFile* dirFile,const char* path, const char* str);
    int read(const char* path, uint8_t* buf);
    int read(const char* path, char* buf,uint8_t size);
    bool close();

    int findFile(const char* fNameSubString,int &fileCount, uint16_t (&fileIdx)[50]);
    int tempFileHandler(char (&buf)[TEMP_BUFFER_SIZE]);
    float freeSpace();
    int exists(const char* path);

    void cidDmp();

    struct multiLineRead_t {
      File tempFile;
      uint16_t fileIdx[TEMP_IDX_SIZE];
      int fileCount;
      uint32_t lastFilePosition = 0;
      bool scanFileSystem = true;
    };

    multiLineRead_t multiFile;
};

#endif
