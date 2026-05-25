//******************************************************************************************
//  File: EX_ElectraAC.h
//
//  Summary:  EX_ElectraAC is a ST_Anything Executor for an Electra-compatible AC controlled
//            by IRremoteESP8266. It keeps the last requested AC mode, setpoint, and fan speed
//            so an "on" command sends the full current configuration instead of a fixed packet.
//
//            Incoming SmartThings/Hubitat strings:
//              ac1 on
//              ac1 off
//              ac1 cool_20_low
//              ac1 heat_22_high
//              ac1 mode cool
//              ac1 temp 21
//              ac1 fan mid
//              ac1 set cool 20 low
//
//******************************************************************************************

#ifndef ST_EX_ELECTRA_AC
#define ST_EX_ELECTRA_AC

#include <Arduino.h>
#include <IRremoteESP8266.h>
#include <IRsend.h>

#include "Executor.h"

namespace st
{
	class EX_ElectraAC: public Executor
	{
		public:
			enum AcMode
			{
				MODE_COOL,
				MODE_HEAT
			};

			enum FanSpeed
			{
				FAN_HIGH,
				FAN_MID,
				FAN_LOW
			};

		private:
			IRsend m_irsend;
			bool m_bCurrentState;
			AcMode m_nMode;
			FanSpeed m_nFan;
			uint8_t m_nTemp;
			uint8_t m_nRepeats;
			uint16_t m_nRepeatDelay;

			void buildAcCommand(uint8_t state[13], AcMode mode, uint8_t temp, FanSpeed fan) const;
			void buildOffCommand(uint8_t state[13]) const;
			void sendState(uint8_t state[13]);
			void sendCurrentConfig();
			void reportState();
			bool applyConfig(AcMode mode, uint8_t temp, FanSpeed fan, bool sendIfOn);
			bool parseConfigToken(const String &command, AcMode &mode, uint8_t &temp, FanSpeed &fan) const;
			bool parseMode(const String &value, AcMode &mode) const;
			bool parseFan(const String &value, FanSpeed &fan) const;
			String modeToString() const;
			String fanToString() const;

		public:
			EX_ElectraAC(const __FlashStringHelper *name, uint16_t irSendPin, AcMode startingMode = MODE_COOL, uint8_t startingTemp = 20, FanSpeed startingFan = FAN_LOW, bool startingState = LOW, uint8_t repeats = 3, uint16_t repeatDelay = 250);
			virtual ~EX_ElectraAC();

			virtual void init();
			virtual void beSmart(const String &str);
			virtual void refresh();
			virtual bool getStatus() const { return m_bCurrentState; }
			virtual uint8_t getTemp() const { return m_nTemp; }
			virtual AcMode getMode() const { return m_nMode; }
			virtual FanSpeed getFan() const { return m_nFan; }
	};
}

#endif
