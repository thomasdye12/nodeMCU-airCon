//******************************************************************************************
//  File: EX_ElectraAC.cpp
//******************************************************************************************

#include "EX_ElectraAC.h"

#include "Constants.h"
#include "Everything.h"

namespace st
{
	EX_ElectraAC::EX_ElectraAC(const __FlashStringHelper *name, uint16_t irSendPin, AcMode startingMode, uint8_t startingTemp, FanSpeed startingFan, bool startingState, uint8_t repeats, uint16_t repeatDelay) :
		Executor(name),
		m_irsend(irSendPin),
		m_bCurrentState(startingState),
		m_nMode(startingMode),
		m_nFan(startingFan),
		m_nTemp(startingTemp),
		m_nRepeats(repeats),
		m_nRepeatDelay(repeatDelay)
	{
		if (m_nTemp < 16) m_nTemp = 16;
		if (m_nTemp > 32) m_nTemp = 32;
		if (m_nRepeats < 1) m_nRepeats = 1;
	}

	EX_ElectraAC::~EX_ElectraAC()
	{
	}

	void EX_ElectraAC::init()
	{
		m_irsend.begin();
		reportState();
	}

	void EX_ElectraAC::beSmart(const String &str)
	{
		String command = str.substring(str.indexOf(' ') + 1);
		command.trim();
		command.toLowerCase();

		if (st::Executor::debug) {
			Serial.print(F("EX_ElectraAC::beSmart command = "));
			Serial.println(command);
		}

		if (command == F("on"))
		{
			m_bCurrentState = HIGH;
			sendCurrentConfig();
			reportState();
			return;
		}

		if (command == F("off"))
		{
			uint8_t state[13];
			m_bCurrentState = LOW;
			buildOffCommand(state);
			sendState(state);
			reportState();
			return;
		}

		AcMode newMode = m_nMode;
		FanSpeed newFan = m_nFan;
		uint8_t newTemp = m_nTemp;

		if (parseConfigToken(command, newMode, newTemp, newFan))
		{
			m_bCurrentState = HIGH;
			applyConfig(newMode, newTemp, newFan, true);
			reportState();
			return;
		}

		if (command.startsWith(F("set ")))
		{
			String args = command.substring(4);
			args.replace(' ', '_');
			if (parseConfigToken(args, newMode, newTemp, newFan))
			{
				m_bCurrentState = HIGH;
				applyConfig(newMode, newTemp, newFan, true);
				reportState();
				return;
			}
		}

		if (command.startsWith(F("mode ")))
		{
			String value = command.substring(5);
			value.trim();
			if (parseMode(value, newMode))
			{
				applyConfig(newMode, m_nTemp, m_nFan, m_bCurrentState == HIGH);
				reportState();
				return;
			}
		}

		if (command.startsWith(F("temp ")))
		{
			newTemp = command.substring(5).toInt();
			if (newTemp >= 16 && newTemp <= 32)
			{
				applyConfig(m_nMode, newTemp, m_nFan, m_bCurrentState == HIGH);
				reportState();
				return;
			}
		}

		if (command.startsWith(F("fan ")))
		{
			String value = command.substring(4);
			value.trim();
			if (parseFan(value, newFan))
			{
				applyConfig(m_nMode, m_nTemp, newFan, m_bCurrentState == HIGH);
				reportState();
				return;
			}
		}

		if (command == F("refresh"))
		{
			reportState();
			return;
		}

		Everything::sendSmartString(getName() + F(" error"));
	}

	void EX_ElectraAC::refresh()
	{
		reportState();
	}

	bool EX_ElectraAC::applyConfig(AcMode mode, uint8_t temp, FanSpeed fan, bool sendIfOn)
	{
		if (temp < 16) temp = 16;
		if (temp > 32) temp = 32;

		m_nMode = mode;
		m_nTemp = temp;
		m_nFan = fan;

		if (sendIfOn)
		{
			sendCurrentConfig();
		}

		return true;
	}

	void EX_ElectraAC::sendCurrentConfig()
	{
		uint8_t state[13];
		buildAcCommand(state, m_nMode, m_nTemp, m_nFan);
		sendState(state);
	}

	void EX_ElectraAC::sendState(uint8_t state[13])
	{
		for (uint8_t i = 0; i < m_nRepeats; i++)
		{
			m_irsend.sendElectraAC(state, 13);
			delay(m_nRepeatDelay);
		}
	}

	void EX_ElectraAC::buildOffCommand(uint8_t state[13]) const
	{
		state[0] = 0xC3;
		state[1] = 0x67;
		state[2] = 0xE0;
		state[3] = 0x00;
		state[4] = 0x20;
		state[5] = 0x00;
		state[6] = 0x80;
		state[7] = 0x00;
		state[8] = 0x00;
		state[9] = 0x00;
		state[10] = 0x00;
		state[11] = 0x05;
		state[12] = 0xAF;
	}

	void EX_ElectraAC::buildAcCommand(uint8_t state[13], AcMode mode, uint8_t temp, FanSpeed fan) const
	{
		if (temp < 16) temp = 16;
		if (temp > 32) temp = 32;

		memset(state, 0, 13);

		state[0] = 0xC3;
		state[1] = 0x40 + ((temp - 16) * 0x08);
		state[2] = 0xE0;

		switch (fan)
		{
			case FAN_HIGH:
				state[4] = 0x20;
				break;
			case FAN_MID:
				state[4] = 0x40;
				break;
			case FAN_LOW:
				state[4] = 0x60;
				break;
		}

		if (mode == MODE_COOL)
		{
			state[6] = 0x20;
			state[9] = 0x20;
			state[11] = 0x04;
		}
		else
		{
			state[6] = 0x80;
			state[9] = 0x30;
			state[11] = 0x04;
		}

		uint8_t sum = 0;
		for (int i = 0; i < 12; i++)
		{
			sum += state[i];
		}
		state[12] = sum;
	}

	bool EX_ElectraAC::parseConfigToken(const String &command, AcMode &mode, uint8_t &temp, FanSpeed &fan) const
	{
		int firstUnderscore = command.indexOf('_');
		int secondUnderscore = command.lastIndexOf('_');

		if (firstUnderscore == -1 || secondUnderscore == -1 || firstUnderscore == secondUnderscore)
		{
			return false;
		}

		String modeStr = command.substring(0, firstUnderscore);
		String tempStr = command.substring(firstUnderscore + 1, secondUnderscore);
		String fanStr = command.substring(secondUnderscore + 1);

		AcMode parsedMode;
		FanSpeed parsedFan;
		int parsedTemp = tempStr.toInt();

		if (!parseMode(modeStr, parsedMode)) return false;
		if (!parseFan(fanStr, parsedFan)) return false;
		if (parsedTemp < 16 || parsedTemp > 32) return false;

		mode = parsedMode;
		temp = parsedTemp;
		fan = parsedFan;
		return true;
	}

	bool EX_ElectraAC::parseMode(const String &value, AcMode &mode) const
	{
		if (value == F("cool"))
		{
			mode = MODE_COOL;
			return true;
		}
		if (value == F("heat"))
		{
			mode = MODE_HEAT;
			return true;
		}
		return false;
	}

	bool EX_ElectraAC::parseFan(const String &value, FanSpeed &fan) const
	{
		if (value == F("high"))
		{
			fan = FAN_HIGH;
			return true;
		}
		if (value == F("mid") || value == F("medium"))
		{
			fan = FAN_MID;
			return true;
		}
		if (value == F("low"))
		{
			fan = FAN_LOW;
			return true;
		}
		return false;
	}

	String EX_ElectraAC::modeToString() const
	{
		return m_nMode == MODE_COOL ? String(F("cool")) : String(F("heat"));
	}

	String EX_ElectraAC::fanToString() const
	{
		switch (m_nFan)
		{
			case FAN_HIGH:
				return String(F("high"));
			case FAN_MID:
				return String(F("mid"));
			case FAN_LOW:
			default:
				return String(F("low"));
		}
	}

	void EX_ElectraAC::reportState()
	{
		String status = m_bCurrentState == HIGH ? String(F("on")) : String(F("off"));
		String config = modeToString() + F("_") + String(m_nTemp) + F("_") + fanToString();

		Everything::sendSmartString(getName() + F(" ") + status);
		Everything::sendSmartString(getName() + F("Config ") + config);
		Everything::sendSmartString(getName() + F("Mode ") + modeToString());
		Everything::sendSmartString(getName() + F("Temp ") + String(m_nTemp));
		Everything::sendSmartString(getName() + F("Fan ") + fanToString());
	}
}
