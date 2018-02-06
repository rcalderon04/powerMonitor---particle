



#define PLAT_ELECTRON   10
#define PLAT_PHOTON     6

#include "envision.h"
#include "ThingSpeak.h"
#include "Subscriber.h"
#include "config.h"
#include "application.h"
#include "Particle.h"
#include "API.h"
//#include "cellularLocate.h"

// ALL_LEVEL, TRACE_LEVEL, DEBUG_LEVEL, INFO_LEVEL, WARN_LEVEL, ERROR_LEVEL, PANIC_LEVEL, NO_LOG_LEVEL
//SerialDebugOutout debugOutput(15200, ALL_LEVEL);

PRODUCT_ID(1653);
PRODUCT_VERSION(6);

char tstamp[60];

#define USE_THREAD

#define ONE_DAY_MILLIS 					(24 * 60 * 60 * 1000)
#define CLOUD_CONNECT_TIMEOUT		20000
#define AUTORESET_TIMEOUT				(60 * 60 * 1000)

//envision env = envision();
extern envision env;
extern SDLOGGER sd;
extern Subscriber pSubscriber;

extern State currentState;

extern Timer cloudTimer;
extern Timer sdLogTimer;
extern Timer syncTimer;
extern Timer sdBkupTimer;
extern Timer envReadTimer;

unsigned long CLOUD_SEND_INTERVAL 				= CLOUD_SEND_INTERVAL_DEFAULT;
unsigned long SD_LOG_INTERVAL 						= SD_LOG_INTERVAL_DEFAULT;

unsigned long weatherStationChannelNumber = 12397;
unsigned long lastSendTime;
unsigned long lastSync = millis();

// in BETA, used to have APPLICATION and CLOUD be on sepeate threads
SYSTEM_THREAD(ENABLED);

// User must handle cloud connection
//SYSTEM_MODE(SEMI_AUTOMATIC);
#ifndef USE_THREAD
//SYSTEM_MODE(MANUAL);
#endif
SYSTEM_MODE(MANUAL);
#ifdef USE_THREAD

#endif

String n;
char bbb[64];
ArduinoOutStream cout(Serial);

// USEFUL for debugging, and streaming

//#if (PLATFORM_ID == PLAT_PHOTON)
	void serialEvent1() {
		while(Serial1.available() > 0) {
			int c = Serial1.read();
			env.serialHandler(c);
		}
	}
//#endif
/*
void serialEvent1()
{
		while(Serial1.available() > 0 ) {
			int c = Serial1.read();
			sprintf(bbb,"%X",c);
			Serial.println();
			Serial.println(bbb);

			String b = String(bbb);
			n.concat(b);
			Serial.println(n);
		}
		//Serial.println(c,HEX);
		//String b = String(c);
		//Serial.println(b.toInt(),HEX);
		//n.concat(b);
		//Serial.println();
		//Serial.print(n);
		//Serial.println();
		//Serial.println(n.toInt());
}
*/
void serialEvent()
{
	float ans;
	//char name[10];
	String name;
	uint32_t t;
	uint8_t s[2];
	int bytesSent;
	char buf[200];
	int fileCount;
	uint16_t fileIdx[50];

	String emptyS = String();
	n = emptyS;
	char c = Serial.read();
	Serial.println(c);
	//Serial1.print(c);
	//int b = 103;
	//char d = b;
	//c = 'g';
	//Serial.println(d);
	//Serial1.print(d);
	//b = 52;
	//d = b;
	//c = '4';
	//Serial.println(d);
	//Serial1.print(d);

	//char ch[] = {'g','4'};
	//char seg[] = "g\\";
	//Serial.println(seg);
	//Serial1.print(seg);



	//t = env.getResponse(env.commands.version_request);

	String n;
	switch (c)
	{
		case 49:
			Serial.println("Switching to CLOUD CONNECTED");
			Particle.connect();
			currentState = CLOUD_CONNECTED;
			break;
		case 50:
			Serial.println("Switching to LOCAL LOG");
			// artifical disconnect
			Particle.disconnect();
			currentState = LOCAL_LOG;
			break;
		case 51:
			Serial.println("Switching to SYNC");
			Particle.connect();
			currentState = SYNC;
			break;
		case 52: //4
			#if (PLATFORM_ID == PLAT_ELECTRON)
				Cellular.disconnect();
			#endif
			break;
		case 53: //5
			#if (PLATFORM_ID == PLAT_ELECTRON)
				Cellular.connect();
			#endif
			break;
		case 99://c
			Serial.println(env.currentStatus());

			break;
		case 110:	// unique_name - n
			n = env.getName();
			Serial.println(n.c_str());

			break;
		case 108:	// LOGGING - l


			Serial.println();
			env.readMeasurements();

			Serial.print("RMS_LNV: ");
			Serial.println(env.meas.rmsLNV);
			Serial.print("RMS_LNG: ");
			Serial.println(env.meas.rmsLNG);
			Serial.print("RMS_A: ");
			Serial.println(env.meas.rmsAmp);
			Serial.print("PEAK_LNV: ");
			Serial.println(env.meas.peakVLN);
			Serial.print("AVG_P: ");
			Serial.println(env.meas.avgPower);
			Serial.print("PF: ");
			Serial.println(env.meas.PF);
			Serial.print("LF: ");
			Serial.println(env.meas.lineFrequency);
			Serial.print("CF: ");
			Serial.println(env.meas.crestFactor);
			Serial.print("PowerOutageCount: ");
			Serial.println(env.meas.powerOutageCount);

			  Particle.publish("ENV-MEASUREMeNT ", \
						String(env.meas.rmsLNV) + " RMS_LNV, " + \
				 		String(env.meas.rmsLNG) + " RMS_LNG, " + \
						String(env.meas.rmsAmp) + " RMS_AMP, " + \
						String(env.meas.peakVLN) + " peak_LNV, " + \
						String(env.meas.avgPower) + " avg_power, " + \
						String(env.meas.PF) + " powerFactor, " + \
						String(env.meas.lineFrequency) + " lineFrequency, " + \
						String(env.meas.crestFactor) + " crestFactor, " + \
						String(env.meas.powerOutageCount) + " powerOutageCount", \
						60,PRIVATE);
			break;
		case 102:	// LF - f
			Serial.println();
			Serial.println(env.readLineFrequency());

			break;
		case 114:
			sd.sd.ls();
			sd.findFile("CONFIG",fileCount,fileIdx);
			/*
			if (fileCount){
				sd.file.open(sd.sd.vwd(),fileIdx[0],O_RDWR);
				Serial.print("removing: ");
				sd.file.getName(buf,50);
				Serial.println(buf);
				sd.file.close();
				sd.file.remove();
			}
			*/
/*
			//Serial.println("printing file");
			if (!sd.file.isOpen()){
				sd.open("pedox_photon_5202016.csv",O_RDWR);
			}

			Serial.println(sd.lastFilePosition);
			sd.file.seekSet(sd.lastFilePosition);
			sd.file.fgets(buf,200);
			sd.lastFilePosition = sd.file.curPosition();

			Serial.println(String(buf));
			sd.close();
			*/
			break;
		case 115://s
			env.readMeasurements();
			cout << "--instantaneous--\n" << \
			"rmsLNV: " << env.meas.rmsLNV << endl << \
			"rmsLNG: " << env.meas.rmsLNG << endl << \
			"rmsAmp: " << env.meas.rmsAmp << endl << \
			"peakVLN: " << env.meas.peakVLN << endl << \
			"avgPower: " << env.meas.avgPower << endl << \
			"PF: " << env.meas.PF << endl << \
			"lineFrequency: " << env.meas.lineFrequency << endl <<\
			"crestFactor: "<< env.meas.crestFactor << endl << \
			"powerOutageCount: " << env.meas.powerOutageCount << endl;

			cout << "--AVERAGE--\n" << \
			"rmsLNV: " << env.avg_meas.rmsLNV << endl << \
			"rmsLNG: " << env.avg_meas.rmsLNG << endl << \
			"rmsAmp: " << env.avg_meas.rmsAmp << endl << \
			"peakVLN: " << env.avg_meas.peakVLN << endl << \
			"avgPower: " << env.avg_meas.avgPower << endl << \
			"PF: " << env.avg_meas.PF << endl << \
			"lineFrequency: " << env.avg_meas.lineFrequency << endl <<\
			"crestFactor: "<< env.avg_meas.crestFactor << endl << endl;



			break;
			case 118: // VLN - v

				//env.testHandler();
				//env.sendCommand(env.commands.VLN.cmd);

				//delay(5);
				//env.getResponse(env.commands.VLN);
				Serial.println();
				Serial.println(env.readRMSLN());

				break;
			case 101: //e
				cout << "--instantaneous--\n" << \
				"rmsLNV: " << env.meas.rmsLNV << endl << \
				"rmsLNG: " << env.meas.rmsLNG << endl << \
				"rmsAmp: " << env.meas.rmsAmp << endl << \
				"peakVLN: " << env.meas.peakVLN << endl << \
				"avgPower: " << env.meas.avgPower << endl << \
				"PF: " << env.meas.PF << endl << \
				"lineFrequency: " << env.meas.lineFrequency << endl <<\
				"crestFactor: "<< env.meas.crestFactor << endl << \
				"powerOutageCount: " << env.meas.powerOutageCount << endl;

				cout << "--AVERAGE--\n" << \
				"rmsLNV: " << env.avg_meas.rmsLNV << endl << \
				"rmsLNG: " << env.avg_meas.rmsLNG << endl << \
				"rmsAmp: " << env.avg_meas.rmsAmp << endl << \
				"peakVLN: " << env.avg_meas.peakVLN << endl << \
				"avgPower: " << env.avg_meas.avgPower << endl << \
				"PF: " << env.avg_meas.PF << endl << \
				"lineFrequency: " << env.avg_meas.lineFrequency << endl <<\
				"crestFactor: "<< env.avg_meas.crestFactor << endl << endl;

				printCellularStats();
				printAuxStats();
				break;
			default:
				Serial1.print(c);
	}

}


void setup_env_io() {
		// define IO setup here
		// called very early on-sytem reset
		Serial.begin(115200);
		env.begin(115200);
		sd.begin(chipSelect, SPI_FULL_SPEED);
//		sd.cidDmp();

//		Serial.printlnf("System version: %s", System.version().c_str());
		cloudSendFlag = false;
		sdLogFlag = false;
		sdbkupFlag = false;
		syncFlag = false;
		envReadFlag = false;
}

STARTUP(setup_env_io());

int systemCtrlHandler(String msg) {
  int cmdIdx = msg.indexOf(",");

  Serial.println("recieved: ");
  Serial.println(msg.substring(0));

  String cmd = msg.substring(0,cmdIdx);

  // system calls end before function RETURNS
  // leaving the calling CLIENT hanging
  if (cmd.compareTo("dfu") == 0){
    Particle.publish(String(pSubscriber.device_name) + "/DFU");
    pMode = TO_DFU;
    //System.dfu();
  }else if (cmd.compareTo("safe") == 0){
    Particle.publish(String(pSubscriber.device_name) + "/SAFEMODE");
    pMode = TO_SAFEMODE;
    //System.enterSafeMode();
  }else if (cmd.compareTo("reset") == 0){
    Particle.publish(String(pSubscriber.device_name) + "/RESET");
    pMode = TO_RESET;
    //System.reset();
  } else if (cmd.compareTo("ping") == 0) {

    Particle.publish(String(pSubscriber.device_name) + "/PONG","IP: " + String(pSubscriber.publicIP));
  } else if (cmd.compareTo("meta") == 0 ) {
    //updateDeviceName();
  }

  //System.dfu();
  //System.enterSafeMode();
  //System.reset();

  return 0;
}


void setup() {

		// define wireless setup here
		//lastSendTime = millis();
/*
		#ifndef USE_THREAD
		Particle.connect();
		#endif
		if (waitFor(Particle.connected, CLOUD_CONNECT_TIMEOUT)){

			Serial.println("Cloud connected");
		//String myID = System.deviceID();
		//Serial.println(myID);

			pSubscriber.startSubscriber();
			if (strlen(pSubscriber.device_name) == 0) {
  			Particle.publish("spark/device/name");
				Particle.process();
				Particle.process();
			}
			//sdLogTimer.start();
		//cloudTimer.start();
		}

		Particle.variable("SND_INTV", CLOUD_SEND_INTERVAL);
		Particle.variable("SD_INTV", SD_LOG_INTERVAL);
		*/

		// READ CONFIG file

		// store DEVICE NAME, used for cloud commands
		char buf[50];
		parseConfigFile("CONFIG.txt","device_name",buf);
		strncpy(pSubscriber.device_name,buf,strlen(buf));

	  pSubscriber.startSubscriber();
    Particle.publish("spark/device/name");
		Particle.publish("spark/device/ip");

		// Setup remote functions
		Particle.function("SYSTEM_CTRL",systemCtrlHandler);

		// Setup remote variables

		getTimeStamp(tstamp);
		Particle.variable("last_reset",String(tstamp));

		Particle.connect();

		// start backup logging
		sdBkupTimer.start();
		envReadTimer.start();
}

void loop() {
		#ifdef testing
				#ifndef USE_THREAD
				cloud_connection_handler();
				#endif
				switch (pMode) {
						case (RUNNING):

					stateHandler();

					// check if system stalled
					wd.checkin();

					if (cloudSendFlag) {
							sdBkupTimer.stop();
							envReadTimer.stop();
							ev_cloud_send();
							cloudSendFlag = false;
							sdBkupTimer.start();
							envReadTimer.start();
					}

					if (sdLogFlag) {
							ev_sd_log();
							sdLogFlag = false;
					}

					if (sdbkupFlag) {
							ev_sd_log_backup();
							sdbkupFlag = false;
					}

					if (syncFlag) {
							parseCSV();
							syncFlag = false;
					}

					if (envReadFlag) {
							envRead();
							envReadFlag = false;
					}

					// simple sync time,
					if (millis() - lastSync > ONE_DAY_MILLIS) {
							Particle.syncTime();
							lastSync = millis();
					}

					/*
					if (millis() - lastSync > AUTORESET_TIMEOUT) {
						Particle.publish(String(pSubscriber.device_name) + "/AUTORESET", "",60,PRIVATE);
						System.reset();
						break;
					}
					*/
					break;

				case (TO_RESET):
					System.reset();
					break;
				case (TO_DFU):
					System.dfu();
					break;
				case (TO_SAFEMODE):
					System.enterSafeMode();
					break;

				}
		#endif
}
