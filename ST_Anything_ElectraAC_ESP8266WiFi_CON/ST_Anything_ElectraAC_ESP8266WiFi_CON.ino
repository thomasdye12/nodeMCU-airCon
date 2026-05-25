//******************************************************************************************
//  File: ST_Anything_ElectraAC_ESP8266WiFi.ino
//
//  Summary:  NodeMCU ESP8266 ST_Anything sketch for controlling an Electra AC unit over IR.
//            The custom EX_ElectraAC executor keeps the last mode/temp/fan configuration and
//            sends that full state whenever the AC is turned back on.
//
//******************************************************************************************

#include <SmartThingsESP8266WiFi.h>

#include <Constants.h>
#include <Device.h>
#include <Sensor.h>
#include <Executor.h>
#include <InterruptSensor.h>
#include <PollingSensor.h>
#include <Everything.h>

#include <EX_ElectraAC.h>

//*************************************************************************************************
// NodeMCU v1.0 ESP8266-12e Pin Definitions
//*************************************************************************************************
//#define D0 16
//#define D1  5
//#define D2  4
//#define D3  0
//#define D4  2
//#define D5 14
//#define D6 12
//#define D7 13
//#define D8 15

//******************************************************************************************
// IR LED output pin
//******************************************************************************************
#define PIN_IR_SEND D2

//******************************************************************************************
// ESP8266 WiFi Information
//******************************************************************************************
String str_ssid = "";                           //  <---You must edit this line!
String str_password = "";                   //  <---You must edit this line!
IPAddress ip(192, 168, 1, 44);       //Device IP Address       //  <---You must edit this line!
IPAddress gateway(192, 168, 1, 1);    //Router gateway          //  <---You must edit this line!
IPAddress subnet(255, 255, 255, 0);   //LAN subnet mask         //  <---You must edit this line!
IPAddress dnsserver(192, 168, 1, 1);  //DNS server              //  <---You must edit this line!
const unsigned int serverPort = 8090; // port to run the http server on

// Smartthings / Hubitat Hub TCP/IP Address
IPAddress hubIp(192, 168, 1, 10);    // smartthings/hubitat hub ip //  <---You must edit this line!

//SmartThings TCP/IP Address: UNCOMMENT line that corresponds to your hub, COMMENT the other
//const unsigned int hubPort = 39500;   // smartthings hub port
const unsigned int hubPort = 39501;   // hubitat hub port

void callback(const String &msg)
{
//  Serial.print(F("ST_Anything Callback: Sniffed data = "));
//  Serial.println(msg);
}

void setup()
{
  // Name must match the parent/child device or driver command target.
  // Defaults below mean that "ac1 on" sends cool_20_low.
  static st::EX_ElectraAC executor1(F("ac1"), PIN_IR_SEND, st::EX_ElectraAC::MODE_COOL, 20, st::EX_ElectraAC::FAN_LOW, LOW);

  st::Everything::debug = true;
  st::Executor::debug = true;
  st::Device::debug = true;
  st::PollingSensor::debug = true;
  st::InterruptSensor::debug = true;

  st::Everything::callOnMsgSend = callback;

  st::Everything::SmartThing = new st::SmartThingsESP8266WiFi(str_ssid, str_password, ip, gateway, subnet, dnsserver, serverPort, hubIp, hubPort, st::receiveSmartString, "ElectraAC");

  st::Everything::init();

  st::Everything::addExecutor(&executor1);

  st::Everything::initDevices();
}

void loop()
{
  st::Everything::run();
}
