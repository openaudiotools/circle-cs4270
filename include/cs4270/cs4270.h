//
// cs4270.h
//
// Cirrus Logic CS4270 stereo audio codec control driver for Circle
// Copyright (C) 2026  Open Audio Tools contributors
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <http://www.gnu.org/licenses/>.
//
#ifndef _cs4270_cs4270_h
#define _cs4270_cs4270_h

#include <circle/i2cmaster.h>
#include <circle/gpiopin.h>
#include <circle/types.h>

/// \brief Control-port (I2C) driver for the CS4270 codec.
///
/// This class only configures the codec. Audio data flows over I2S through
/// Circle's CI2SSoundBaseDevice. Pass no I2C master to that class, because
/// Circle's built-in codec probe does not know the CS4270.
///
/// Typical use with a crystal-clocked CS4270 (for example a 12.288 MHz MCLK
/// at 48 kHz): call Initialize (ModeMaster). The codec then drives BCLK and
/// LRCK, and CI2SSoundBaseDevice runs with bSlave = TRUE.
///
/// \note Register values come from the CS4270 datasheet and the Linux
///	  cs4270 driver. Nothing has been tested on hardware yet.
class CCS4270
{
public:
	static const u8 DefaultAddress = 0x48;	///< Address pins AD0..AD2 low
	static const unsigned NoResetPin = 0xFFFFFFFF;

	enum TMode
	{
		ModeMaster,		///< Codec drives BCLK/LRCK (single speed, MCLK/LRCK = 256)
		ModeSlave		///< Pi drives BCLK/LRCK
	};

	enum TFormat
	{
		FormatI2S,		///< I2S, up to 24 bit
		FormatLeftJustified	///< Left justified, up to 24 bit
	};

public:
	/// \param pI2CMaster I2C master the codec is connected to
	/// \param ucAddress 7-bit I2C address (0x48..0x4F, set by the AD pins)
	/// \param nResetPin GPIO number of the codec's RST line (active low), or NoResetPin
	CCS4270 (CI2CMaster *pI2CMaster, u8 ucAddress = DefaultAddress,
		 unsigned nResetPin = NoResetPin);

	~CCS4270 (void);

	/// \brief Release reset, check chip ID, set mode and format, power up
	/// \return Operation successful?
	boolean Initialize (TMode Mode = ModeMaster, TFormat Format = FormatI2S);

	/// \return Chip ID nibble (0xC for CS4270) and revision, as read in Initialize()
	u8 GetChipID (void) const		{ return m_ucChipID; }

	/// \brief Set DAC attenuation per channel
	/// \param nLeftHalfDB  Attenuation of channel A in 0.5 dB steps (0 = 0 dB, 255 = -127.5 dB)
	/// \param nRightHalfDB Attenuation of channel B in 0.5 dB steps
	boolean SetAttenuation (u8 nLeftHalfDB, u8 nRightHalfDB);

	/// \brief Mute or unmute both DAC channels
	boolean SetMute (boolean bMute);

	/// \brief Route ADC output straight to the DAC inside the codec (digital loopback)
	/// \note Useful for testing the analog path without the Pi in the loop.
	boolean SetDigitalLoopback (boolean bEnable);

	/// \brief Power the whole codec down or up
	boolean SetPowerDown (boolean bPowerDown);

	/// \brief Raw register access (for bring-up and debugging)
	boolean WriteRegister (u8 ucReg, u8 ucValue);
	boolean ReadRegister (u8 ucReg, u8 *pValue);

private:
	boolean UpdateRegister (u8 ucReg, u8 ucMask, u8 ucValue);

private:
	CI2CMaster *m_pI2CMaster;
	u8 m_ucAddress;
	unsigned m_nResetPin;
	CGPIOPin m_ResetPin;
	u8 m_ucChipID;
};

#endif
