/*
 * The MIT License (MIT)
 *
 * Copyright (c) 2026 Fabrizio Pollastri
 *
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

// .+
// .context    : soapy hackrf-htime driver
// .title      : HackRF HTime Settings and Configuration
// .kind       : C++ source file
// .author     : Fabrizio Pollastri <mxgbot@gmail.com>
// .site       : Revello - Italy
// .copyright  : (c) 2026 Fabrizio Pollastri
// .license    : MIT (see LICENSE file)
// .description
// Implements HTime-specific settings and configuration parameters. Provides
// read/write access to HTime API settings including time synchronization,
// clock frequency, and timed command execution for HackRF devices.
// .-

#include "SoapyHackRFHTime.hpp"
#include <SoapySDR/Logger.hpp>
#include <cstdint>
#include <string>

namespace {

const long long kHtimeNsPerSec = 1000000000LL;
const uint32_t kHtimeTicksPerSec = 200000000U;
const long long kHtimeNsPerTick = kHtimeNsPerSec / kHtimeTicksPerSec;

void splitTimeNs(const long long timeNs, int64_t &seconds, uint32_t &ticks)
{
	seconds = timeNs / kHtimeNsPerSec;
	long long remainder = timeNs % kHtimeNsPerSec;
	if (remainder < 0)
	{
		seconds -= 1;
		remainder += kHtimeNsPerSec;
	}
	ticks = static_cast<uint32_t>(remainder / kHtimeNsPerTick);
}

bool parseUInt32(const std::string &value, uint32_t &out)
{
	try
	{
		size_t idx = 0;
		const unsigned long long parsed = std::stoull(value, &idx, 0);
		if (idx != value.size()) return false;
		if (parsed > UINT32_MAX) return false;
		out = static_cast<uint32_t>(parsed);
		return true;
	}
	catch (...)
	{
		return false;
	}
}

bool parseInt64(const std::string &value, int64_t &out)
{
	try
	{
		size_t idx = 0;
		const long long parsed = std::stoll(value, &idx, 0);
		if (idx != value.size()) return false;
		out = static_cast<int64_t>(parsed);
		return true;
	}
	catch (...)
	{
		return false;
	}
}

bool parseDouble(const std::string &value, double &out)
{
	try
	{
		size_t idx = 0;
		const double parsed = std::stod(value, &idx);
		if (idx != value.size()) return false;
		out = parsed;
		return true;
	}
	catch (...)
	{
		return false;
	}
}

bool parseBool(const std::string &value, uint8_t &out)
{
	if (value == "1" || value == "true" || value == "True" || value == "TRUE")
	{
		out = 1;
		return true;
	}
	if (value == "0" || value == "false" || value == "False" || value == "FALSE")
	{
		out = 0;
		return true;
	}
	return false;
}

}

// Base class implementation needed for HTime build
void SoapyHackRF::restoreDeviceSettings(void)
{
	// Base implementation - restore clkout_enable and hw_sync_mode
	// HTime subclass overrides this to add HTime-specific settings
	
	if (_clkout_enable) {
		SoapySDR_logf(SOAPY_SDR_DEBUG, "Restoring clkout_enable: ON");
		hackrf_set_clkout_enable(_dev, 1);
	}
	
	if (_hw_sync_mode) {
		SoapySDR_logf(SOAPY_SDR_DEBUG, "Restoring hw_sync_mode: ON");
		hackrf_set_hw_sync_mode(_dev, 1);
	}
}

SoapyHackRFHTime::SoapyHackRFHTime( const SoapySDR::Kwargs & args )
	: SoapyHackRF(args)
{
	// Initialize HTime-specific settings
	_clkout_enable = false;
	_hw_sync_mode = false;
	_trig_delay_next_pps = 0;
	_divisor_next_pps = 0;
	_divisor_one_pps = 0;
	_seconds_next_pps = 0;
	_mcu_clk_sync = false;
	_clk_freq = 0.0;
	
	// Verify HTime firmware extension is available
	verifyHTimeFirmware();
}

SoapyHackRFHTime::~SoapyHackRFHTime( void )
{
	// HTime-specific cleanup if needed
}

std::string SoapyHackRFHTime::getDriverKey( void ) const
{
	return("hackrf-htime");
}

SoapySDR::ArgInfoList SoapyHackRFHTime::getSettingInfo(void) const
{
	// Get base class settings
	SoapySDR::ArgInfoList setArgs = SoapyHackRF::getSettingInfo();

	// Add clkout_enable setting
	SoapySDR::ArgInfo clkoutArg;
	clkoutArg.key = "clkout_enable";
	clkoutArg.value = "false";
	clkoutArg.name = "Clock Output Enable";
	clkoutArg.description = "Get/set clock output enable on CLK OUT pin.";
	clkoutArg.type = SoapySDR::ArgInfo::BOOL;
	setArgs.push_back(clkoutArg);

	// Add hw_sync_mode setting
	SoapySDR::ArgInfo hwsyncArg;
	hwsyncArg.key = "hw_sync_mode";
	hwsyncArg.value = "false";
	hwsyncArg.name = "Hardware Sync Mode";
	hwsyncArg.description = "Get/set enable of hardware sync mode.";
	hwsyncArg.type = SoapySDR::ArgInfo::BOOL;
	setArgs.push_back(hwsyncArg);

	// Add HTime specific settings
	const SoapySDR::ArgInfoList htimeArgs = getHTimeSettingInfo();
	setArgs.insert(setArgs.end(), htimeArgs.begin(), htimeArgs.end());

	return setArgs;
}

SoapySDR::ArgInfoList SoapyHackRFHTime::getHTimeSettingInfo(void) const
{
	SoapySDR::ArgInfoList setArgs;

	SoapySDR::ArgInfo divisorNextArg;
	divisorNextArg.key = "htime.divisor_next_pps";
	divisorNextArg.name = "HTime Divisor Next PPS";
	divisorNextArg.description = "Get/set ticks divisor at next PPS (uint32).";
	divisorNextArg.type = SoapySDR::ArgInfo::INT;
	setArgs.push_back(divisorNextArg);

	SoapySDR::ArgInfo divisorOnceArg;
	divisorOnceArg.key = "htime.divisor_one_pps";
	divisorOnceArg.name = "HTime Divisor One PPS";
	divisorOnceArg.description = "Get/set ticks divisor for one PPS cycle (uint32).";
	divisorOnceArg.type = SoapySDR::ArgInfo::INT;
	setArgs.push_back(divisorOnceArg);

	SoapySDR::ArgInfo trigDelayArg;
	trigDelayArg.key = "htime.trig_delay_next_pps";
	trigDelayArg.name = "HTime Trigger Delay";
	trigDelayArg.description = "Get/Set trigger delay at next PPS in ticks (uint32).";
	trigDelayArg.type = SoapySDR::ArgInfo::INT;
	setArgs.push_back(trigDelayArg);

	SoapySDR::ArgInfo secondsNowArg;
	secondsNowArg.key = "htime.seconds_now";
	secondsNowArg.name = "HTime Seconds Now";
	secondsNowArg.description = "Get/set current seconds counter (int64).";
	secondsNowArg.type = SoapySDR::ArgInfo::INT;
	setArgs.push_back(secondsNowArg);

	SoapySDR::ArgInfo secondsNextArg;
	secondsNextArg.key = "htime.seconds_next_pps";
	secondsNextArg.name = "HTime Seconds Next PPS";
	secondsNextArg.description = "Get/set seconds counter at next PPS (int64).";
	secondsNextArg.type = SoapySDR::ArgInfo::INT;
	setArgs.push_back(secondsNextArg);

	SoapySDR::ArgInfo ticksNowArg;
	ticksNowArg.key = "htime.ticks_now";
	ticksNowArg.name = "HTime Ticks Now";
	ticksNowArg.description = "Get/set current tick counter (uint32).";
	ticksNowArg.type = SoapySDR::ArgInfo::INT;
	setArgs.push_back(ticksNowArg);

	SoapySDR::ArgInfo clkFreqArg;
	clkFreqArg.key = "htime.clk_freq";
	clkFreqArg.name = "HTime Clock Frequency";
	clkFreqArg.description = "Get/set MCU synchronized clock frequency (Hz).";
	clkFreqArg.type = SoapySDR::ArgInfo::FLOAT;
	setArgs.push_back(clkFreqArg);

	SoapySDR::ArgInfo mcuSyncArg;
	mcuSyncArg.key = "htime.mcu_clk_sync";
	mcuSyncArg.name = "HTime MCU Clock Sync";
	mcuSyncArg.description = "Get/set enable MCU synchronized clock mode (bool).";
	mcuSyncArg.type = SoapySDR::ArgInfo::BOOL;
	setArgs.push_back(mcuSyncArg);

	return setArgs;
}

void SoapyHackRFHTime::writeSetting(const std::string &key, const std::string &value)
{
	if (key == "clkout_enable") {
		std::lock_guard<std::mutex> lock(_device_mutex);
		const bool enable = (value == "true" || value == "1");
		_clkout_enable = enable;
		const int ret = hackrf_set_clkout_enable(_dev, enable ? 1 : 0);
		if (ret != HACKRF_SUCCESS) {
			SoapySDR_logf(SOAPY_SDR_INFO, "Failed to set clkout_enable");
		}
		return;
	}

	if (key == "hw_sync_mode") {
		std::lock_guard<std::mutex> lock(_device_mutex);
		const bool enable = (value == "true" || value == "1");
		_hw_sync_mode = enable;
		const int ret = hackrf_set_hw_sync_mode(_dev, enable ? 1 : 0);
		if (ret != HACKRF_SUCCESS) {
			SoapySDR_logf(SOAPY_SDR_INFO, "Failed to set hw_sync_mode");
		}
		return;
	}

	if (writeHTimeSetting(key, value)) return;

	// Delegate to base class for other settings (e.g., bias_tx)
	SoapyHackRF::writeSetting(key, value);
}

bool SoapyHackRFHTime::writeHTimeSetting(const std::string &key, const std::string &value)
{
	int ret = HACKRF_SUCCESS;
	std::lock_guard<std::mutex> lock(_device_mutex);

	if (key == "htime.divisor_next_pps")
	{
		uint32_t divisor = 0;
		if (!parseUInt32(value, divisor)) return false;
		_divisor_next_pps = divisor;
		ret = hackrf_time_set_divisor_next_pps(_dev, divisor);
	}
	else if (key == "htime.divisor_one_pps")
	{
		uint32_t divisor = 0;
		if (!parseUInt32(value, divisor)) return false;
		_divisor_one_pps = divisor;
		ret = hackrf_time_set_divisor_one_pps(_dev, divisor);
	}
	else if (key == "htime.trig_delay_next_pps")
	{
		uint32_t delay = 0;
		if (!parseUInt32(value, delay)) return false;
		_trig_delay_next_pps = delay;
		ret = hackrf_time_set_trig_delay_next_pps(_dev, delay);
	}
	else if (key == "htime.seconds_now")
	{
		int64_t seconds = 0;
		if (!parseInt64(value, seconds)) return false;
		ret = hackrf_time_set_seconds_now(_dev, seconds);
	}
	else if (key == "htime.seconds_next_pps")
	{
		int64_t seconds = 0;
		if (!parseInt64(value, seconds)) return false;
		_seconds_next_pps = seconds;
		ret = hackrf_time_set_seconds_next_pps(_dev, seconds);
	}
	else if (key == "htime.ticks_now")
	{
		uint32_t ticks = 0;
		if (!parseUInt32(value, ticks)) return false;
		ret = hackrf_time_set_ticks_now(_dev, ticks);
	}
	else if (key == "htime.clk_freq")
	{
		double freq = 0.0;
		if (!parseDouble(value, freq)) return false;
		_clk_freq = freq;
		ret = hackrf_time_set_clk_freq(_dev, freq);
	}
	else if (key == "htime.mcu_clk_sync")
	{
		uint8_t enable = 0;
		if (!parseBool(value, enable)) return false;
		_mcu_clk_sync = (enable != 0);
		ret = hackrf_time_set_mcu_clk_sync(_dev, enable);
	}

	if (ret != HACKRF_SUCCESS)
	{
		SoapySDR_logf(SOAPY_SDR_ERROR, "HTime writeSetting %s failed: %s", key.c_str(), hackrf_error_name(hackrf_error(ret)));
	}

	return true;
}

std::string SoapyHackRFHTime::readSetting(const std::string &key) const
{
	if (key == "clkout_enable") {
		return _clkout_enable ? "true" : "false";
	}
	if (key == "hw_sync_mode") {
		return _hw_sync_mode ? "true" : "false";
	}

	std::string htimeResult = readHTimeSetting(key);
	if (!htimeResult.empty()) {
		return htimeResult;
	}

	// Delegate to base class for other settings
	return SoapyHackRF::readSetting(key);
}

std::string SoapyHackRFHTime::readHTimeSetting(const std::string &key) const
{
	std::lock_guard<std::mutex> lock(_device_mutex);

	if (key == "htime.seconds_now")
	{
		int64_t seconds = 0;
		const int ret = hackrf_time_get_seconds_now(_dev, &seconds);
		if (ret != HACKRF_SUCCESS)
		{
			SoapySDR_logf(SOAPY_SDR_ERROR, "HTime readSetting %s failed: %s", key.c_str(), hackrf_error_name(hackrf_error(ret)));
			return "";
		}
		return std::to_string(seconds);
	}

	if (key == "htime.ticks_now")
	{
		uint32_t ticks = 0;
		const int ret = hackrf_time_get_ticks_now(_dev, &ticks);
		if (ret != HACKRF_SUCCESS)
		{
			SoapySDR_logf(SOAPY_SDR_ERROR, "HTime readSetting %s failed: %s", key.c_str(), hackrf_error_name(hackrf_error(ret)));
			return "";
		}
		return std::to_string(ticks);
	}

	// Return locally stored values for settings without hardware read operations
	if (key == "htime.divisor_next_pps")
	{
		return std::to_string(_divisor_next_pps);
	}

	if (key == "htime.divisor_one_pps")
	{
		return std::to_string(_divisor_one_pps);
	}

	if (key == "htime.trig_delay_next_pps")
	{
		return std::to_string(_trig_delay_next_pps);
	}

	if (key == "htime.seconds_next_pps")
	{
		return std::to_string(_seconds_next_pps);
	}

	if (key == "htime.clk_freq")
	{
		return std::to_string(_clk_freq);
	}

	if (key == "htime.mcu_clk_sync")
	{
		return _mcu_clk_sync ? "true" : "false";
	}

	return false;
}

std::string SoapyHackRFHTime::getClockSource(void) const
{
	std::lock_guard<std::mutex> lock(_device_mutex);
	uint8_t clock_source = 0;
	const int ret = hackrf_get_clkin_status(_dev, &clock_source);
	if (ret != HACKRF_SUCCESS)
	{
		SoapySDR_logf(SOAPY_SDR_ERROR, "HTime getClockSource failed: %s", hackrf_error_name(hackrf_error(ret)));
		return "unknown";
	}

	return (clock_source) ? "external" : "internal";
}

bool SoapyHackRFHTime::hasHardwareTime(const std::string &what) const
{
	return (what.empty() || what == "NOW" || what == "NEXT_PPS");
}

long long SoapyHackRFHTime::getHardwareTime(const std::string &what) const
{
	if (!hasHardwareTime(what)) return 0;

	std::lock_guard<std::mutex> lock(_device_mutex);
	int64_t seconds = 0;
	uint32_t ticks = 0;

	int ret = hackrf_time_get_seconds_now(_dev, &seconds);
	if (ret != HACKRF_SUCCESS)
	{
		SoapySDR_logf(SOAPY_SDR_ERROR, "HTime getHardwareTime seconds failed: %s", hackrf_error_name(hackrf_error(ret)));
		return 0;
	}

	ret = hackrf_time_get_ticks_now(_dev, &ticks);
	if (ret != HACKRF_SUCCESS)
	{
		SoapySDR_logf(SOAPY_SDR_ERROR, "HTime getHardwareTime ticks failed: %s", hackrf_error_name(hackrf_error(ret)));
		return 0;
	}

	return (seconds * kHtimeNsPerSec) + (static_cast<long long>(ticks) * kHtimeNsPerTick);
}

void SoapyHackRFHTime::setHardwareTime(const long long timeNs, const std::string &what)
{
	int64_t seconds = 0;
	uint32_t ticks = 0;
	splitTimeNs(timeNs, seconds, ticks);

	std::lock_guard<std::mutex> lock(_device_mutex);
	int ret = HACKRF_SUCCESS;

	if (what.empty() || what == "NOW")
	{
		ret = hackrf_time_set_seconds_now(_dev, seconds);
	}
	else if (what == "NEXT_PPS")
	{
		ret = hackrf_time_set_seconds_next_pps(_dev, seconds);
	}
	else
	{
		SoapySDR_logf(SOAPY_SDR_ERROR, "HTime setHardwareTime unknown 'what' argument: %s", what.c_str());
		return;
	}
	if (ret == HACKRF_SUCCESS)
		ret = hackrf_time_set_ticks_now(_dev, ticks);

	if (ret != HACKRF_SUCCESS)
	{
		SoapySDR_logf(SOAPY_SDR_ERROR, "HTime setHardwareTime failed: %s", hackrf_error_name(hackrf_error(ret)));
	}
}

void SoapyHackRFHTime::setCommandTime(const long long timeNs, const std::string &what)
{
	// For HackRF HTime, command time setting is not specifically implemented. RX/TX
	// operations are timed by the tigger delay.	
}

void SoapyHackRFHTime::restoreDeviceSettings(void)
{
	// Restore all settings after device reopen (called from activateStream error recovery)
	
	// Restore base class settings
	if (_clkout_enable) {
		SoapySDR_logf(SOAPY_SDR_DEBUG, "Restoring clkout_enable: ON");
		hackrf_set_clkout_enable(_dev, 1);
	}
	
	if (_hw_sync_mode) {
		SoapySDR_logf(SOAPY_SDR_DEBUG, "Restoring hw_sync_mode: ON");
		hackrf_set_hw_sync_mode(_dev, 1);
	}
	
	// Restore HTime-specific settings
	SoapySDR_logf(SOAPY_SDR_DEBUG, "Restoring HTime device settings");
	
	if (_divisor_next_pps != 0) {
		hackrf_time_set_divisor_next_pps(_dev, _divisor_next_pps);
	}
	
	if (_divisor_one_pps != 0) {
		hackrf_time_set_divisor_one_pps(_dev, _divisor_one_pps);
	}
	
	if (_seconds_next_pps != 0) {
		hackrf_time_set_seconds_next_pps(_dev, _seconds_next_pps);
	}
	
	if (_trig_delay_next_pps != 0) {
		hackrf_time_set_trig_delay_next_pps(_dev, _trig_delay_next_pps);
	}
	
	if (_clk_freq != 0.0) {
		hackrf_time_set_clk_freq(_dev, _clk_freq);
	}
	
	if (_mcu_clk_sync) {
		hackrf_time_set_mcu_clk_sync(_dev, 1);
	}
}

void SoapyHackRFHTime::verifyHTimeFirmware(void)
{
	// Query HTime firmware capability through API call
	int64_t seconds = 0;
	int ret = hackrf_time_get_seconds_now(_dev, &seconds);
	
	if (ret != HACKRF_SUCCESS)
	{
		SoapySDR_logf(SOAPY_SDR_ERROR, 
			"HTime firmware extension not detected on device - "
			"hackrf_time_get_seconds() failed: %s. "
			"Ensure device is running HTime-capable firmware.",
			hackrf_error_name(hackrf_error(ret)));
		throw std::runtime_error(
			"HTime firmware extension not available on device. "
			"Please flash HTime firmware to use hackrf-htime driver.");
	}
	
	SoapySDR_logf(SOAPY_SDR_INFO, "HTime firmware extension verified on device");
}

