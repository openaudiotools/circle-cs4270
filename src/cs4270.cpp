//
// cs4270.cpp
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
#include <cs4270/cs4270.h>
#include <circle/timer.h>
#include <circle/logger.h>
#include <assert.h>

// Registers (datasheet section "Register Quick Reference")
#define REG_CHIPID		0x01
#define REG_PWRCTL		0x02
#define REG_MODE		0x03
#define REG_FORMAT		0x04
#define REG_TRANS		0x05
#define REG_MUTE		0x06
#define REG_VOLA		0x07
#define REG_VOLB		0x08

#define CHIPID_ID_MASK		0xF0
#define CHIPID_ID		0xC0

#define PWRCTL_FREEZE		0x80
#define PWRCTL_PDN_ADC		0x20
#define PWRCTL_PDN_DAC		0x02
#define PWRCTL_PDN		0x01
#define PWRCTL_PDN_ALL		(PWRCTL_PDN_ADC | PWRCTL_PDN_DAC | PWRCTL_PDN)

#define MODE_SPEED_MASK		0x30
#define MODE_SINGLE_SPEED	0x00	// master, 4-50 kHz
#define MODE_SLAVE		0x30
#define MODE_DIV_MASK		0x0E
#define MODE_DIV1		0x00	// MCLK / LRCK = 256 in single speed
#define MODE_POPGUARD		0x01

#define FORMAT_LOOPBACK		0x20
#define FORMAT_DAC_MASK		0x18
#define FORMAT_DAC_LJ		0x00
#define FORMAT_DAC_I2S		0x08
#define FORMAT_ADC_MASK		0x01
#define FORMAT_ADC_LJ		0x00
#define FORMAT_ADC_I2S		0x01

#define MUTE_DAC_A		0x01
#define MUTE_DAC_B		0x02
#define MUTE_DAC_BOTH		(MUTE_DAC_A | MUTE_DAC_B)

LOGMODULE ("cs4270");

CCS4270::CCS4270 (CI2CMaster *pI2CMaster, u8 ucAddress, unsigned nResetPin)
:	m_pI2CMaster (pI2CMaster),
	m_ucAddress (ucAddress),
	m_nResetPin (nResetPin),
	m_ucChipID (0)
{
	assert (m_pI2CMaster != nullptr);

	if (m_nResetPin != NoResetPin)
	{
		m_ResetPin.AssignPin (m_nResetPin);
		m_ResetPin.SetMode (GPIOModeOutput, FALSE);
		m_ResetPin.Write (LOW);		// hold in reset until Initialize()
	}
}

CCS4270::~CCS4270 (void)
{
	SetPowerDown (TRUE);
}

boolean CCS4270::Initialize (TMode Mode, TFormat Format)
{
	if (m_nResetPin != NoResetPin)
	{
		m_ResetPin.Write (LOW);
		CTimer::SimpleMsDelay (1);
		m_ResetPin.Write (HIGH);
		CTimer::SimpleMsDelay (1);
	}

	if (!ReadRegister (REG_CHIPID, &m_ucChipID))
	{
		LOGERR ("No response at I2C address 0x%02X", m_ucAddress);

		return FALSE;
	}

	if ((m_ucChipID & CHIPID_ID_MASK) != CHIPID_ID)
	{
		LOGERR ("Unexpected chip ID 0x%02X", m_ucChipID);

		return FALSE;
	}

	LOGNOTE ("CS4270 found (revision %u)", m_ucChipID & 0x0F);

	// Keep everything powered down while the clocking is changed
	if (!WriteRegister (REG_PWRCTL, PWRCTL_PDN_ALL))
	{
		return FALSE;
	}

	u8 ucMode = Mode == ModeMaster ? MODE_SINGLE_SPEED | MODE_DIV1 : MODE_SLAVE;
	if (!WriteRegister (REG_MODE, ucMode | MODE_POPGUARD))
	{
		return FALSE;
	}

	u8 ucFormat = Format == FormatI2S ? FORMAT_DAC_I2S | FORMAT_ADC_I2S
					  : FORMAT_DAC_LJ | FORMAT_ADC_LJ;
	if (!WriteRegister (REG_FORMAT, ucFormat))
	{
		return FALSE;
	}

	return SetPowerDown (FALSE);
}

boolean CCS4270::SetAttenuation (u8 nLeftHalfDB, u8 nRightHalfDB)
{
	return    WriteRegister (REG_VOLA, nLeftHalfDB)
	       && WriteRegister (REG_VOLB, nRightHalfDB);
}

boolean CCS4270::SetMute (boolean bMute)
{
	return UpdateRegister (REG_MUTE, MUTE_DAC_BOTH, bMute ? MUTE_DAC_BOTH : 0);
}

boolean CCS4270::SetDigitalLoopback (boolean bEnable)
{
	return UpdateRegister (REG_FORMAT, FORMAT_LOOPBACK, bEnable ? FORMAT_LOOPBACK : 0);
}

boolean CCS4270::SetPowerDown (boolean bPowerDown)
{
	return WriteRegister (REG_PWRCTL, bPowerDown ? PWRCTL_PDN_ALL : 0);
}

boolean CCS4270::WriteRegister (u8 ucReg, u8 ucValue)
{
	assert (m_pI2CMaster != nullptr);

	const u8 Buffer[] = {ucReg, ucValue};

	return m_pI2CMaster->Write (m_ucAddress, Buffer, sizeof Buffer) == (int) sizeof Buffer;
}

boolean CCS4270::ReadRegister (u8 ucReg, u8 *pValue)
{
	assert (m_pI2CMaster != nullptr);
	assert (pValue != nullptr);

	if (m_pI2CMaster->Write (m_ucAddress, &ucReg, 1) != 1)
	{
		return FALSE;
	}

	return m_pI2CMaster->Read (m_ucAddress, pValue, 1) == 1;
}

boolean CCS4270::UpdateRegister (u8 ucReg, u8 ucMask, u8 ucValue)
{
	u8 ucOld;
	if (!ReadRegister (ucReg, &ucOld))
	{
		return FALSE;
	}

	return WriteRegister (ucReg, (ucOld & ~ucMask) | (ucValue & ucMask));
}
