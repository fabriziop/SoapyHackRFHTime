/*
 * The MIT License (MIT)
 *
 * Copyright (c) 2015 Wei Jiang
 * Copyright (c) 2015-2017 Josh Blum
 * Copyright (c) 2017 Kevin Mehall
 * Copyright (c) 2026 Fabrizio Pollastri
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 */

#pragma once
#include "SoapyHackRF.hpp"

/*!
 * The session object manages hackrf_init/exit for HTime variant
 * with a process-wide reference count.
 * Inherits from base SoapyHackRFSession.
 */
class SoapyHackRFHTimeSession : public SoapyHackRFSession
{
public:
	SoapyHackRFHTimeSession(void);
	~SoapyHackRFHTimeSession(void);
};

class SoapyHackRFHTime : public SoapyHackRF
{
public:
	SoapyHackRFHTime( const SoapySDR::Kwargs & args );

	~SoapyHackRFHTime( void );

	/*******************************************************************
	 * Identification API - Override
	 ******************************************************************/

	std::string getDriverKey( void ) const;

	/*******************************************************************
	 * Settings API - Override base implementation
	 ******************************************************************/

	SoapySDR::ArgInfoList getSettingInfo(void) const;

	/*******************************************************************
	 * Clocking support
	 ******************************************************************/

	std::string getClockSource(void) const;


	void writeSetting(const std::string &key, const std::string &value);


	std::string readSetting(const std::string &key) const;

	/*******************************************************************
	 * Time support - HTime specific
	 ******************************************************************/

	bool hasHardwareTime(const std::string &what = "") const;

	long long getHardwareTime(const std::string &what = "") const;

	void setHardwareTime(const long long timeNs, const std::string &what = "");

	void setCommandTime(const long long timeNs, const std::string &what = "");

	/*******************************************************************
	 * Device recovery support - override base class
	 ******************************************************************/

	void restoreDeviceSettings(void);

private:

	SoapyHackRFHTimeSession _htime_sess;

	SoapySDR::ArgInfoList getHTimeSettingInfo(void) const;
	bool writeHTimeSetting(const std::string &key, const std::string &value);
	std::string readHTimeSetting(const std::string &key) const;
	void verifyHTimeFirmware(void);

	// Track HTime settings for restoration after device reopen
	uint32_t _trig_delay_next_pps;
	uint32_t _divisor_next_pps;
	uint32_t _divisor_one_pps;
	int64_t _seconds_next_pps;
	bool _mcu_clk_sync;
	double _clk_freq;
};
